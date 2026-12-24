// SPDX-License-Identifier: GPL-3.0-or-later
// Punch Envelope for the Analog Rytm MKII, OS 1.74: a switch a sound that makes the AMP envelope's and
// the FILTER envelope's fall start with a short exponential burst and settle into the DEC tail, the
// shape an EXP one-shot LFO on a level gives, without using the LFO.
//
//   level(t) = tail(t) x (K + (1 - K) x exp(-t / 8 ms)),   K = 1/2, 1/4, 1/8 for PUNCH 1, 2, 3
//
// The envelopes run in the voice hardware: each audio block the OS sends a record a voice (a target
// and a rate) and the hardware runs one segment, a ramp or a one-pole. So the burst is made in the
// records, a block at a time, for the 64 ms it lasts:
//   AMP, while stock holds the top (HLD, a held note, DEC at INF): a one-pole toward K.
//   AMP and FILTER in their decay: the burst's share of the slope added to the decay's rate
//   (tools/punch_table.py). After 96 blocks stock's records pass untouched.
// With PUNCH off on every track the audio block pays two instructions a voice in each envelope's
// routine; a track with it off pays a byte test more.
//
// Two rows in SOUND SETTINGS (FUNC + FLTR), right after stock's ENV RESET: AMP PUNCH and FILTER
// PUNCH, OFF, 1, 2 or 3 for the selected track's sound. The setting is the sound's, saved with it.
#include "ar2-1.74.h"
#include "punch-table.h"
#include <analog-rytm-mk2/store.h>

typedef unsigned word_t;
typedef word_t (*fn0_t)(void);
typedef word_t (*fn1_t)(word_t);
typedef word_t (*fn2_t)(word_t, word_t);
typedef void (*text_draw_t)(void *bmp, word_t font, int x, int y, int align, int a5, const char *width, const char *fmt, ...);

extern void core_additem(void *menu, const void *row);
extern void punch_env_amp_label(void);      // rows.s
extern void punch_env_flt_label(void);

#define TRACKS 12
#define VOICES 8
#define DONE 0x7fff

// Read by the audio interrupt, written by the UI: a byte a track (the FX track's stays 0).
unsigned char punch_env_amp_on[TRACKS + 1];
unsigned char punch_env_flt_on[TRACKS + 1];
unsigned char punch_env_amp_any;            // some track's is on: the entries' first test
unsigned char punch_env_flt_any;
short punch_env_amp_clk[VOICES];            // blocks since the top: below 0 the attack, DONE no burst
unsigned char punch_env_flt_clk[VOICES];    // blocks the filter's decay has run, up to PUNCH_BLOCKS

// ---------------------------------------------------------------- the records (audio interrupt)

// A rate word's 20-bit coefficient as the step a tick, stock's 32768 included (0x4011e7d6).
static inline unsigned coef_step(unsigned c)
{
    return (0x7fffffffu - ((c & 0xffff) << 14)) >> ((c >> 16) & 15);
}

static inline unsigned step_coef(unsigned s)
{
    unsigned n = 0;
    if (s > 0x7fffffffu)
        s = 0x7fffffffu;
    while (!(s & 0x40000000u)) {            // at most 15 turns: a step is 32768 or more
        s <<= 1;
        n++;
    }
    return (n << 16) | ((0x7fffffffu - s) >> 14);
}

// The amp record of voice `v`, whose sound has PUNCH `p` (1..3). Called from amp.s for a voice that
// has a burst running, or a trig. r[0] the rate word, r[1] the level word, in and out.
void punch_env_amp_voice(unsigned *r, int v, int p, const int *state, const signed char *slice)
{
    unsigned rate = r[0], level = r[1];
    int c = punch_env_amp_clk[v];

    if (level == AMP_TRIG) {                // the attack: the burst waits for the top
        unsigned ramp = coef_step(rate) - 32768;
        unsigned blocks = ramp ? (0x7f800000u / ramp) >> 4 : DONE;      // 255 levels x 2^23 / step ticks
        punch_env_amp_clk[v] = blocks < 30000 ? -(int)blocks : -30000;
        return;
    }
    if (level == AMP_CHOKE) {
        punch_env_amp_clk[v] = DONE;
        return;
    }
    if (c < 0) {
        punch_env_amp_clk[v] = c + 1;
        return;
    }
    if (level == AMP_HELD || (level == 0 && rate == 0 && *state == 3 && slice[SLICE_DEC] == 127)) {
        // Stock holds the top: fall toward the knee and stay there.
        if (c >= PUNCH_BLOCKS && level == 0) {      // at the knee, and stock leaves the level alone
            punch_env_amp_clk[v] = DONE;
            return;
        }
        r[0] = RATE_DECAY | PUNCH_HOLD_COEF;
        r[1] = (unsigned char)punch_knee[p - 1];
        if (c < PUNCH_BLOCKS)
            punch_env_amp_clk[v] = c + 1;
        return;
    }
    if (level == AMP_DECAY && (rate & 0xfff00000u) == RATE_DECAY) {
        if (c >= PUNCH_BLOCKS) {
            punch_env_amp_clk[v] = DONE;
            return;
        }
        r[0] = RATE_DECAY | step_coef(coef_step(rate) + punch_extra[p - 1][c]);
        punch_env_amp_clk[v] = c + 1;
        return;
    }
    if (level == 0 && rate == 0)            // an idle voice
        punch_env_amp_clk[v] = DONE;
}

// The filter envelope's record in its decay (flt.s): `c` blocks in, c < PUNCH_BLOCKS.
void punch_env_flt_voice(unsigned *rec, int p, int c)
{
    unsigned w = rec[1];
    rec[1] = (w & 0xfff00000u) | step_coef(coef_step(w) + punch_extra[p - 1][c]);
}

// ---------------------------------------------------------------- the setting

// Where it is kept: the last four bits of the base's sound storage (the low byte of the sound's
// fourth velocity-route amount word, live sound + 0x7a; core-ar2/store.c saves and loads the
// seven bytes whole). Bits 3:2 AMP, 1:0 FILTER. Not declared as storage fields on purpose: a
// declared field gives the set a new layout ID, and the builds on the older layout then read
// every stored module field of a sound or kit saved here as zero. The base hands sound bits out
// from the other end, so a later field reaches these four last.
#define PUNCH_BYTE(sound) ((unsigned char *)(sound) + 0x7a)
#define AMP_SHIFT 2
#define FLT_SHIFT 0

static word_t accessor(int track)
{
    word_t kit = ((fn0_t)PROJECT_SINGLETON_AT)() + PROJECT_KIT;
    return ((fn2_t)KIT_TRACK_SOUND_AT)(kit, (word_t)track);
}

static word_t live_sound(word_t acc)
{
    return acc ? ((fn1_t)(*(word_t *)(*(word_t *)acc + ACC_LIVE_SOUND)))(acc) : 0;
}

// The notice stock's sound setters send: without it a sound field outside the 42 parameters is
// lost at a reboot unless the kit is saved (as the base's SEND and stock's ENV RESET setter).
static void notify(word_t acc)
{
    struct { word_t vtable; unsigned char kind; } info = { SOUND_CONFIG_CHANGED_VT, 1 };
    ((void (*)(word_t, void *))(*(word_t *)(*(word_t *)acc + ACC_CONFIG_CHANGED)))(acc, &info);
}

static int selected(void)
{
    return (int)((fn1_t)SELECTED_TRACK_AT)(((fn1_t)PROJECT_SEQ_AT)(((fn0_t)PROJECT_SINGLETON_AT)()));
}

static void any(void)
{
    int t, a = 0, f = 0;
    for (t = 0; t < TRACKS; t++) {
        a |= punch_env_amp_on[t];
        f |= punch_env_flt_on[t];
    }
    punch_env_amp_any = (unsigned char)a;
    punch_env_flt_any = (unsigned char)f;
}

// ev_sound_applied: stock put a sound on a track (a kit or sound load, a trig's sound lock).
void punch_env_sound(void *sound, int track)
{
    if ((unsigned)track >= TRACKS || (word_t)sound < 0x10000)      // no kit yet: stock passes a null kit's sound
        return;
    punch_env_amp_on[track] = (unsigned char)((*PUNCH_BYTE(sound) >> 2) & 3);
    punch_env_flt_on[track] = (unsigned char)(*PUNCH_BYTE(sound) & 3);
    any();
}

// No ev_project handler: asking for the project there, at boot, left the unit without a kit
// (rytm-emu). A kit load applies every track's sound, so punch_env_sound hears of each.

// ---------------------------------------------------------------- the rows in SOUND SETTINGS

// core_additem builds a row from four callbacks (label, select, draw, change), each called as its
// std::function's invoker: the first argument is the function's payload, which holds the menu for
// select and change. The labels are in rows.s. The rows read the live sound each time, as ENV
// RESET's does, so they follow the track.

static void row_draw(void *bmp, int x, int y, int shift)
{
    static const char names[4][4] = { "OFF", "1", "2", "3" };
    int track = selected();
    word_t sound;
    const char *t;
    if ((unsigned)track >= TRACKS || !(sound = live_sound(accessor(track))))
        return;
    t = names[(*PUNCH_BYTE(sound) >> shift) & 3];
    ((text_draw_t)TEXT_DRAW_AT)(bmp, MENU_FONT, x + 19, y + 2, ALIGN_RIGHT, 0, 0, t);
}

// `by` steps up or down, stopping at either end as ENV RESET does.
static void row_change(void **payload, int by, int shift)
{
    int track = selected(), old, v;
    word_t acc, sound;
    unsigned char *b;
    if ((unsigned)track >= TRACKS)
        return;
    acc = accessor(track);
    if (!(sound = live_sound(acc)))
        return;
    b = PUNCH_BYTE(sound);
    old = (*b >> shift) & 3;
    v = old + by;
    v = v < 0 ? 0 : v > 3 ? 3 : v;
    if (v == old)
        return;
    *b = (unsigned char)((*b & ~(3u << shift)) | ((unsigned)v << shift));
    // A set of no bits: the base copies the sound's storage bytes to the stored copy
    // (store.c write_through), so the setting lasts a power cycle as a declared field's.
    core_store_set((unsigned)STORE_SOUND << 28, (void *)sound, 0, 0);
    notify(acc);
    (shift ? punch_env_amp_on : punch_env_flt_on)[track] = (unsigned char)v;
    any();
    ((fn1_t)VIEW_INVALIDATE_AT)((word_t)*payload + 56);     // redraw the menu, as stock's rows do
}

static void no_select(void **payload, void *item)           // YES does nothing, as on ENV RESET
{
    (void)payload;
    (void)item;
}

static void amp_draw(void **payload, void *item, void *bmp, int x, int y)
{
    (void)payload;
    (void)item;
    row_draw(bmp, x, y, AMP_SHIFT);
}

static void flt_draw(void **payload, void *item, void *bmp, int x, int y)
{
    (void)payload;
    (void)item;
    row_draw(bmp, x, y, FLT_SHIFT);
}

static void amp_change(void **payload, void *item, int by)
{
    (void)item;
    row_change(payload, by, AMP_SHIFT);
}

static void flt_change(void **payload, void *item, int by)
{
    (void)item;
    row_change(payload, by, FLT_SHIFT);
}

static const void *const amp_row[4] = {
    (const void *)punch_env_amp_label, (const void *)no_select, (const void *)amp_draw, (const void *)amp_change,
};
static const void *const flt_row[4] = {
    (const void *)punch_env_flt_label, (const void *)no_select, (const void *)flt_draw, (const void *)flt_change,
};

// rows.s, in SOUND SETTINGS' constructor once ENV RESET's row is in: our two come next.
void punch_env_rows(void *menu)
{
    core_additem(menu, amp_row);
    core_additem(menu, flt_row);
}
