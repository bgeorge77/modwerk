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
// Hold AMP or FLTR and press any knob: PUNCH steps OFF, 1, 2, 3 for that envelope of the selected
// track's sound. The setting is the sound's (mod storage), saved with it.
#include "ar2-1.74.h"
#include "punch-table.h"
#include <analog-rytm-mk2/store.h>

typedef unsigned word_t;
typedef word_t (*fn0_t)(void);
typedef word_t (*fn1_t)(word_t);
typedef word_t (*fn2_t)(word_t, word_t);
typedef void (*fillrect_t)(void *bmp, int x0, int y0, int x1, int y1, int colour);
typedef void (*text_draw_t)(void *bmp, word_t font, int x, int y, int centred, int a5, const char *width, const char *fmt, ...);

STORE_FIELD(punch_env_amp_set);
STORE_FIELD(punch_env_flt_set);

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

static unsigned char dirty, swallow;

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

static int held(int key)
{
    return (int)(((fn1_t)IS_KEY_HELD_AT)((word_t)key) & 0xff);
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

// ev_key. With AMP or FLTR held, a knob's press steps that envelope's PUNCH.
int punch_env_key(void *brain, char *ev)
{
    int key = *(int *)(ev + EV_KEY), down = *(int *)(ev + EV_FLAGS) & FLAG_DOWN;
    (void)brain;
    if (key == KEY_AMP || key == KEY_FLTR) {
        dirty = 1;                          // the readout comes and goes with the key
        return 0;
    }
    if (key < KEY_PUSH_A || key > KEY_PUSH_H)
        return 0;
    if (!down) {
        int mine = swallow & (1 << (key - KEY_PUSH_A));
        swallow &= (unsigned char)~mine;
        return mine != 0;
    }
    {
        int amp = held(KEY_AMP), flt = !amp && held(KEY_FLTR), track;
        unsigned char *on;
        word_t acc, sound;
        unsigned v;
        if (!amp && !flt)
            return 0;
        swallow |= (unsigned char)(1 << (key - KEY_PUSH_A));
        track = selected();
        if ((unsigned)track >= TRACKS)
            return 1;
        on = (amp ? punch_env_amp_on : punch_env_flt_on) + track;
        v = (*on + 1u) & 3;
        acc = accessor(track);
        sound = live_sound(acc);
        if (sound) {                        // none: no kit is loaded, the setting lasts until one is
            unsigned char *b = PUNCH_BYTE(sound);
            *b = (unsigned char)(amp ? (*b & ~0x0cu) | (v << 2) : (*b & ~0x03u) | v);
            // A set of no bits: the base copies the sound's storage bytes to the stored copy
            // (store.c write_through), so the setting lasts a power cycle as a declared field's.
            core_store_set((unsigned)STORE_SOUND << 28, (void *)sound, 0, 0);
            notify(acc);
        }
        *on = (unsigned char)v;
        any();
        dirty = 1;
        return 1;
    }
}

void punch_env_tick(char *ctrl)
{
    if (dirty) {
        dirty = 0;
        ctrl[0x20] = 1;
    }
}

// ev_draw: while AMP or FLTR is held, the selected track's PUNCH in the middle of the header.
void punch_env_draw(void *bmp, void *ctrl)
{
    static const char names[4][10] = { "PUNCH OFF", "PUNCH 1", "PUNCH 2", "PUNCH 3" };
    int amp = held(KEY_AMP), flt = !amp && held(KEY_FLTR), track;
    word_t font;
    const char *t;
    (void)ctrl;
    if (!amp && !flt)
        return;
    track = selected();
    if ((unsigned)track >= TRACKS)
        return;
    t = names[(amp ? punch_env_amp_on : punch_env_flt_on)[track] & 3];
    ((fillrect_t)FILLRECT_AT)(bmp, 38, 54, 89, 63, 0);
    font = ((fn1_t)TEXT_FONT_AT)(TEXT_CTX_AT);
    ((text_draw_t)TEXT_DRAW_AT)(bmp, font, 64, 56, 1, 0, t, "%s", t);
}
