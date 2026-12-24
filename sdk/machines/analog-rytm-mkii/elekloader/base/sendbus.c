// SPDX-License-Identifier: GPL-2.0-or-later
// Modwerk's Analog Rytm MKII base: the send bus and its effects' list, from Send FX (the same author's module,
// whose effects now come one per module).
//
// Each sound track has a send (knob F, SND, of the LEVELS page behind AMP: levels.c), kept in the sound. Every audio block the eight
// voices, as the codec brings them back (the signal the delay and reverb sends take), are summed by their
// tracks' sends; the effect the kit names (an mw_fx record, modwerk/fx.h) turns that mono signal into a stereo
// return, which LEV scales and adds to the PRE FX return: it reaches the analog mixer with the delay and the
// reverb, before the distortion and the compressor (sendbus.s).
//
// The FX page (FX track, DELAY pressed again) shows the effect between stock's header and footer, drawn with
// stock's own dial, fader, filter box and font: FUNC + A chooses it among the build's records, FUNC + E sets LEV
// (shown as VOL while FUNC is held), A-H its eight controls. The effect and its controls are kept in the kit, LEV in the project.
// SRC (the DELAY page key) held + YES sets A-H at random, + NO brings back the values before, once.
// The pages sit in the page keys' lists core-ar2 keeps. A-H take parameter locks as stock's own do (a step held
// in grid recording, or live recording), in stock's lock table on the FX track, which the base saves (locks.c).
//
// With every send at 0 (the default) nothing is added: the unit sounds stock. Firmware routines and data are
// reached at fixed addresses given for each OS release by base.json's cflags.

#include "analog-rytm-mk2/store.h"
#include "fx-tables.h"
#include "modwerk/fx.h"

STORE_FIELD(mw_send_send);            // sound, 7 bits: the track's send
STORE_FIELD(mw_send_a);               // kit, 27 bits: the effect's id << 21 | A-C
STORE_FIELD(mw_send_b);               // kit, 28 bits: D-G
STORE_FIELD(mw_send_c);               // kit, 7 bits: H
STORE_FIELD(mw_send_lev);             // project, 7 bits: LEV

typedef unsigned long word_t;
typedef unsigned (*is_key_held_t)(int key);
typedef word_t (*project_singleton_t)(void);
typedef int (*track_index_of_t)(void *selection);
typedef word_t (*kit_track_sound_t)(void *kit, int track);
typedef void (*fillrect_t)(void *bmp, int x0, int y0, int x1, int y1, int colour);
typedef void (*text_draw_t)(void *bmp, void *font, int x, int y, int centred, int a5, const char *width, const char *fmt, ...);
typedef word_t (*text_font_t)(void *ctx);

#define IS_KEY_HELD ((is_key_held_t)IS_KEY_HELD_AT)
#define PROJECT_SINGLETON ((project_singleton_t)PROJECT_SINGLETON_AT)
#define TRACK_INDEX_OF ((track_index_of_t)TRACK_INDEX_OF_AT)
#define KIT_TRACK_SOUND ((kit_track_sound_t)KIT_TRACK_SOUND_AT)
#define FILLRECT ((fillrect_t)FILLRECT_AT)
#define TEXT_DRAW ((text_draw_t)TEXT_DRAW_AT)
#define TEXT_FONT ((text_font_t)TEXT_FONT_AT)
#define TEXT_CTX ((void *)TEXT_CTX_AT)
// The codec's input for this block: 32 frames of 12 words (MAIN L/R, the
// eight voices, AUDIO IN L/R), each voice negated as stock reads it.
#define RX(frame, word) (((volatile int *)RX_BUFFER_AT)[(frame) * 12 + (word)])
// The voice -> receive word table (eight longwords, 0..7, add 2) and the
// voice -> playing track table (eight bytes) stock's FX sends use.
#define VOICE_WORD(v) (((volatile int *)VOICE_WORD_AT)[v])
#define VOICE_TRACK(v) (((volatile unsigned char *)VOICE_TRACK_AT)[v])
// The PRE return words of output slot s: 32 frames, 16 words a frame, the
// left and right words first; 24-bit values in the low bits.
#define PRE(s, frame) ((volatile int *)(TX_RING_AT + 0x30 + ((s) & 3) * 2048 + (frame) * 64))
// Stock's tempo, in 1/120 BPM (as Loop Sync reads it).
#define TEMPO_WORD (*(volatile int *)TEMPO_WORD_AT)
// The FX track's words as stock's last trig left them, value << 16: its
// smoother state, set at each FX trig (locks, or the kit's words) and never
// touched by the LFO, scenes or performances (they write the effective array).
#define SMOOTH_FX(w) (((volatile unsigned *)SMOOTH_FX_AT)[w] >> 16)

// The firmware returns a pointer in d0, where this compiler reads a0: its
// routines are declared to return a word, and the result cast.
typedef word_t (*singleton_t)(void);
typedef int (*is_live_rec_t)(void *rec);
typedef int (*playing_step_t)(void *seq, int track);
typedef word_t (*pattern_of_t)(void *project);
typedef word_t (*track_pattern_t)(void *pattern, int track);
typedef int (*set_lock_t)(void *tp, int step, int word, int value, int fine);
typedef int (*step_test_t)(void *tp, int step);
typedef void (*add_lock_trig_t)(void *tp, int step, int on);
#define REC_STATE ((singleton_t)REC_STATE_AT)            // the recorder: held trigs, live recording
#define SEQ_STATE ((singleton_t)SEQ_STATE_AT)            // the sequencer: each track's step
#define IS_LIVE_REC ((is_live_rec_t)IS_LIVE_REC_AT)
#define PLAYING_STEP ((playing_step_t)PLAYING_STEP_AT)
#define PATTERN_OF ((pattern_of_t)PATTERN_OF_AT)
#define TRACK_PATTERN ((track_pattern_t)TRACK_PATTERN_AT)
#define SET_LOCK ((set_lock_t)SET_LOCK_AT)               // TrackPattern setLock: checks the step, saves
#define HAS_TRIG ((step_test_t)HAS_TRIG_AT)
#define HAS_TRIG2 ((step_test_t)HAS_TRIG2_AT)
#define ADD_LOCK_TRIG ((add_lock_trig_t)ADD_LOCK_TRIG_AT)
#define REC_HELD_HI 0x158          // the recorder: steps 32-63 held (grid recording only)
#define REC_HELD_LO 0x15c          // steps 0-31
#define TP_LOCKS 44                // a track pattern's lock object
#define VT_LOCK_TABLE 0x28         // the lock object's vtable: the live lock table
#define LOCK_TRACK_BYTES 5674      // the live lock table: a track's 64 steps, then its fine flags
#define LOCK_STEP_BYTES 88         // a step: 42 words, then its lock count
// A-H's locks are words of stock's lock table that no stock parameter uses on
// the FX track: 38-41 hold A-B, C-D, E-F and G-H, a byte each, and word 0
// marks which of the eight a step locks. Stock counts a word under 0x8000 as
// a lock, and saves word 0 (fine, so all its bits) as its own; core-ar2 0.7
// saves words 38-41.
#define LOCK_WORD_MASK 0           // LOCK_MARK | the controls locked << 1
#define LOCK_WORD_FIRST 38
#define LOCK_MARK 0x4000
#define NO_LOCK 0xffff

#define KEY_FUNC 0x80
#define KEY_TRK 0x86
#define KEY_TRIG_LAST 0x0f
#define KEY_PAD_FIRST 0x90
#define KEY_PAD_LAST 0x9b
#define KEY_RECORD 0x50
#define KEY_STOP 0x52
#define KEY_PUSH_FIRST 0x70        // the encoders A-H pressed
#define KEY_PUSH_LAST 0x77
#define KEY_PRESSED 1              // ev_key flags: 1 pressed
#define KEY_YES 0x44
#define KEY_NO 0x45
#define KEY_SRC 0x31               // the FX track's DELAY page key
#define FX_TRACK 12
#define SOUND_TRACKS 12
#define PROJECT_KIT 352            // project + 352: the active kit
#define PROJECT_TRACKSEL 48        // project + 48: the track selection
#define ACC_LIVE_SOUND 0x28        // sound accessor vtable: the live sound
#define ACC_CONFIG_CHANGED 0x10    // sound accessor vtable: the change notice
#define COUNTS 2                   // encoder counts per step
#define TYPE_COUNTS 8              // encoder counts per effect step
#define SYNC_COUNTS 4              // encoder counts per note division
#define SHOW_TICKS 42              // about 2.1 s of the ~20 Hz tick: as long as stock shows a turned knob's value
#define SHOWN_LEV 8                // shown_knob: LEV
#define PAGE_SHOWN_FX 1            // page: the FX page
#define PAGE_SHOWN_SEND 2          // LEVELS (levels.c), whose knob F is the send
#define KNOB_SND 5                 // that knob

#define MODS_END 0x47f00000        // the end of the mods' RAM for base 0.7.1 on (the Rytm's coreDdr, src/engine/elektron/devices.ts), where the work area ends
#define CLEAR_STEP 1024            // work area words cleared a block, the effect silent until it is clean
#define UNITS_PER_BPM 120          // the tempo word's unit
#define DIVS 12                    // note divisions (div_q1000)
#define VOICES 8
#define IDLE_BLOCKS 3000           // 2 s with no send before the effect is left silent
#define LEV_DEFAULT 71             // as loud as 100 was before LEV went up to 2x
#define N24 16                     // samples a block at 24 kHz

// ---------------------------------------------------------------- the FX list

// The effects this build holds: each effect module contributes one record to mw_fx (modwerk/fx.h), a table of
// pointers ending in 0, as core-ar2's machines are. fx_type is a record's place in the list built from it; a kit
// names its effect by the record's id, so a kit whose effect the build does not hold keeps its values and plays
// no return (MISSING).
extern const struct mw_fx *const mw_fx[];
// The work area the effect that runs uses (its delay lines, its tables): the mods' RAM the build leaves free, from
// the end of every mod's .bss (__bss_end, the linker's) to MODS_END. It is sized by the set, so it takes no RAM a mod
// needs, and a set whose modules leave less than an effect asks for does not list that effect.
extern int __bss_end[];
#define ROOM 16                    // the records the chooser lists
#define MISSING 0xff
static const struct mw_fx *list[ROOM];
static int n_fx = -1;              // -1 until the first project: nothing runs
static const struct mw_fx missing = { MW_FX_ABI, 0, 0, 0, 256, 0, "MISSING", { { "", 0, 0, 0 } }, 0, 0, 0 };

static int *work;                  // the work area (below)
static unsigned room;              // its words

// The records a module may hold: this ABI, the one send, a known id once, the work area it fits in.
static void build_list(void)
{
    int i, j, n = 0;
    work = (int *)(((unsigned)__bss_end + 15) & ~15u);
    room = (MODS_END - (unsigned)work) / 4;
    for (i = 0; mw_fx[i] && n < ROOM; i++) {
        const struct mw_fx *fx = mw_fx[i];
        int dup = 0;
        for (j = 0; j < n; j++) dup |= list[j]->id == fx->id;
        if (fx->abi == MW_FX_ABI && fx->slot == 0 && fx->id >= 1 && fx->id <= 63 && !dup
            && fx->work <= MW_FX_WORK && fx->work <= room && fx->render && fx->reset)
            list[n++] = fx;
    }
    n_fx = n;
}

static int index_of(unsigned id)
{
    int i;
    for (i = 0; i < n_fx; i++)
        if (list[i]->id == id) return i;
    return MISSING;
}

static int top_of(const struct mw_fx *fx, int k)
{
    int icon = fx->c[k].icon;
    return icon == MW_IC_SYNC ? DIVS - 1 : icon == MW_IC_SWITCH ? 1 : 127;
}

static int bipolar(const struct mw_fx *fx, int k) { return fx->c[k].flags & MW_FX_BIPOLAR; }

// Written by the idle tick and the handlers, read by the audio block: the
// effect, A-H as their knobs set them (the kit's values), LEV. The effects
// read par, A-H as the audio block plays them (play_values: a lock, else the
// knob).
static unsigned char fx_type = MISSING, knob[8], par[8], lev = LEV_DEFAULT;
static unsigned fx_id;             // the kit's effect, by id
static const struct mw_fx *cur(void) { return fx_type < n_fx ? list[fx_type] : &missing; }

static unsigned char send[SOUND_TRACKS];
static int ready;

// The audio block's state. The words of the work area the effect that runs uses, cleared a step a block when it
// starts.
static unsigned clear_at, clear_end;
static int g_voice[VOICES];
// Light blocks (gate.s): every other block only keeps its input (xb) and
// gives back the return the block before worked out for it (ob); the block
// after runs the effect on both inputs, the second time with the effect's
// code and data still in the caches. What a light block touches is kept
// together, on as few cache lines as it can: gate.s works the light blocks
// out and reads it at these offsets.
struct {
    int ob[2][32];         //   0: the return worked out for the next block, a side (24 kHz: the sample before, then 16)
    int xb[32];            // 256: the light block's input, kept for the full block after
    int vl[VOICES][2];     // 384: the voices that send: their word's byte offset in a frame, their gain (Q15)
    int nv;                // 448: how many
    int mode;              // 452: 1 a 24 kHz effect, 3 one whose input is lifted (lift)
    int last;              // 456: the 24 kHz input's last sample (the lift)
    int pv[2];             // 460: a 24 kHz return's last sample given back, a side
    int glev;              // 468: LEV's gain as the block before left it
    int state;             // 472: the next block: 0 full, 1 light (ob holds its return), 2 full with xb kept
    int rtype;             // 476: the effect the full blocks run (run_type)
    int ltrim;             // 480: its trim (Q8)
    const unsigned char *pfx, *plev;   // 484, 488: fx_type and lev
    int pre0, rx0;         // 492, 496: frame 0 of the PRE words (slot 0) and of the receive buffer
    unsigned used;         // 500: the CPU meter: the blocks' time (DMA timer 0)
    int blocks;            // 504: and how many
    int lockw;             // 508: the FX track's word 0 par was worked out with (play_values), ~0 for again
} __attribute__((aligned(16))) mw_send_blk;
#define blk mw_send_blk
_Static_assert(__builtin_offsetof(__typeof__(blk), nv) == 448 && __builtin_offsetof(__typeof__(blk), blocks) == 504, "gate.s");
_Static_assert(sizeof blk == 512, "lockw shares the meter's cache line");
static int run_type = -1, idle;

// levels.c, in every variant of the base: the LEVELS page behind AMP.
extern int (*mw_levels_send)(void);    // the id of its knob F, or 0 for none: set here (mw_send_project)
extern char *mw_levels_view;           // the view that last stepped onto it
int mw_levels_up(void);                // whether that view still has it selected
void mw_levels_text(void *bmp, int cx, int y, const char *text);   // a text centred on cx, as stock's labels

// UI state.
static int page;                   // the page up, as the last frame drawn told: 0 none, or PAGE_SHOWN_*
static volatile int drawn;         // the pages whose ids stock asked since the last frame, 1 << PAGE_SHOWN_*
static int acc_enc = -1, acc_cnt, acc_func;
static int shown_knob = -1, show_ticks;
static int random_ticks, undo_type = -1;   // SRC + YES's notice; the effect SRC + NO can bring back
static unsigned char undo_knob[8];
static unsigned urnd;
static char *g_ctrl;               // the view controller ev_tick last had: +0x20 asks for a redraw

// The send runs on 16-bit signals (about +-2^15, held within +-2^16): the
// build links no 64-bit arithmetic, and the audio block has little time left.
#define SIG_MAX 65535

static int clamp(int v, int lim) { return v > lim ? lim : v < -lim ? -lim : v; }

// A clean state for the effect that starts: the work area is cleared a step a block (mw_send_block), the
// effect's own state at once.
static void reset_state(const struct mw_fx *fx)
{
    clear_at = 0;
    clear_end = fx->work;
    fx->reset(work);
    blk.last = blk.pv[0] = blk.pv[1] = blk.state = 0;
    blk.lockw = ~0;
    blk.pfx = &fx_type;
    blk.plev = &lev;
    blk.pre0 = (int)PRE(0, 0);
    blk.rx0 = (int)&RX(0, 0);
}

// The tempo, 1/120 BPM; 120 BPM if stock's word holds no plausible value.
int mw_fx_tempo(void)
{
    int t = TEMPO_WORD;
    return t < 30 * UNITS_PER_BPM || t > 300 * UNITS_PER_BPM ? 120 * UNITS_PER_BPM : t;
}

// gate.s: the input's eight voices and the return, through the EMAC; a
// light block's input (the voices in blk.vl, then the lift) and the return
// worked out for a block (blk.ob, LEV's gain stepped from blk.glev to tlev);
// gate.s calls mw_send_block for a full block.
void mw_send_in8(const volatile int *rx, const int *gain, int *x, int pairs);
void mw_send_out(int *pre, const int *l, const int *r, int g, int step, int half);
void mw_send_inl(void *b, const volatile int *rx);
void mw_send_ret(void *b, volatile int *pre, int tlev);

static void run_fx(int type, const int *x, int *L, int *R) { list[type]->render(x, L, R, par, work); }

// The sequencer's time for the effects (clock.c): worked out each block, then dated for each render.
void mw_clock_block(void);
void mw_clock_date(int back);

// The CPU meter: DMA timer 0's counter, which core-ar2 starts free running
// at the bus clock (its core.s) and stock reads as a time base. gate.s times
// each block (blk.used, blk.blocks); every 1500 blocks, about a second, this
// shows their time over the time they span, in tenths of a percent, with
// FUNC held on the FX page. The mean, not the busiest block: it is the mean
// that leaves the UI its time, and full and light blocks alternate.
#define DTCN0 (*(volatile unsigned *)0xFC07000C)
static unsigned cpu_w0;
static int cpu_shown;

// The rare paths sit out of the usual block's way (cold: placed after the
// rest of the code), so that a block touches fewer cache lines.
#define COLD __attribute__((noinline, cold))

void COLD mw_send_meter(void)
{
    unsigned w = (DTCN0 - cpu_w0) / 1000;
    cpu_shown = cpu_w0 && w ? (int)(blk.used / w) : 0;
    cpu_w0 = DTCN0;
    blk.used = blk.blocks = 0;
}

// The pairs' mean and the step back up dull the top of a 24 kHz effect's
// return (-2 dB at 6 kHz, -6 dB at 10 kHz): x + (x - the sample before) / 4
// lifts it back (+2 dB at 6 kHz, +3.4 dB at 10 kHz). The delays keep their sound.
static void lift(int *x)
{
    int f, p = blk.last;
    for (f = 0; f < N24; f++) {
        int s = x[f];
        x[f] = clamp(s + ((s - p) >> 2), SIG_MAX);
        p = s;
    }
    blk.last = p;
}

// A voice's send, Q15, squared as stock's sends.
static int target(int v)
{
    int t = VOICE_TRACK(v), s = t < SOUND_TRACKS ? send[t] : 0;
    return s * s * 2;
}

// Each voice's gain set to its send, and the light block's list of the
// voices that send.
static void COLD set_gains(void)
{
    int v, nv = 0;
    for (v = 0; v < VOICES; v++) {
        int tgt = target(v);
        g_voice[v] = tgt;
        if (tgt) {
            blk.vl[nv][0] = 4 * (2 + (VOICE_WORD(v) & 7));
            blk.vl[nv][1] = tgt;
            nv++;
        }
    }
    blk.nv = nv;
}

// The voices that send or still fade out.
static int COLD active(void)
{
    int v, n = 0;
    for (v = 0; v < VOICES; v++) n += (target(v) | g_voice[v]) != 0;
    return n;
}

// A new effect starts clean; after 2 s with no send the effect is left
// silent (a clean state once); the work area words a new effect uses are
// cleared a step a block, the effect silent until they are clean. 1: the block stops here, each
// voice's gain set to its send.
static int COLD unusual(int type, int moving)
{
    unsigned f, n;
    if (type != run_type) {
        const struct mw_fx *fx = list[type];
        reset_state(fx);
        run_type = blk.rtype = type;
        blk.ltrim = fx->trim;
        blk.mode = fx->flags & MW_FX_24K ? (fx->flags & MW_FX_LIFT ? 3 : 1) : 0;
    }
    if (idle >= IDLE_BLOCKS) {
        if (idle == IDLE_BLOCKS) {
            reset_state(list[type]);
            idle++;
        }
    } else if (clear_at < clear_end) {
        n = clear_end - clear_at < CLEAR_STEP ? clear_end - clear_at : CLEAR_STEP;
        for (f = 0; f < n; f++) work[clear_at + f] = 0;
        clear_at += n;
    } else {
        return 0;
    }
    if (moving) set_gains();
    return 1;
}

// The input while a send moves: voice by voice down the block (a word every
// 12), each voice's gain stepped from the block before's to its send.
static void COLD input_moving(int half)
{
    int v, f, n = 0, m = half ? N24 : 32, *x = blk.xb;
    for (f = 0; f < m; f++) x[f] = 0;
    for (v = 0; v < VOICES; v++) {
        const volatile int *in = &RX(0, 2 + (VOICE_WORD(v) & 7));
        int tgt = target(v), g = g_voice[v], st = (tgt - g) / 32;
        if (!tgt && !g) continue;
        n++;
        if (half)
            for (f = 0, st <<= 1; f < N24; f++, in += 24) { g += st; x[f] += (((in[0] >> 16) + (in[12] >> 16)) * g) >> 16; }
        else
            for (f = 0; f < 32; f++, in += 12) { g += st; x[f] += ((*in >> 16) * g) >> 15; }   // 16-bit x Q15
    }
    if (n > 1)
        for (f = 0; f < m; f++) x[f] = clamp(x[f], SIG_MAX);
    set_gains();
    if (blk.mode & 2) lift(x);
}

// The input of two voices or more, steady: through the EMAC, all eight at
// once, each word's gain the sum of its voices'.
static void __attribute__((noinline)) input8(int half)
{
    int v, gw[VOICES];
    for (v = 0; v < VOICES; v++) gw[v] = 0;
    for (v = 0; v < blk.nv; v++) gw[blk.vl[v][0] / 4 - 2] += blk.vl[v][1];
    mw_send_in8(&RX(0, 2), gw, blk.xb, half);
    if (blk.mode & 2) lift(blk.xb);
}

// A-H as the full block plays them (par): each control's lock on the FX trig
// that played last (stock left word 0's mark and the pairs in its smoother
// state), else its knob. Worked out again when word 0 is not the one par was
// worked out with (a trig changed it, or the UI asked with ~0), and at every
// block while a lock plays, as another trig may change the pairs alone.
static void COLD play_values(int type, unsigned m)
{
    unsigned mask = (m & 0xc000) == LOCK_MARK ? m >> 1 & 0xff : 0;
    int k;
    blk.lockw = (int)m;
    for (k = 0; k < 8; k++) {
        int v = knob[k];
        if (mask >> k & 1) {
            unsigned w = SMOOTH_FX(LOCK_WORD_FIRST + k / 2);
            int top = top_of(list[type], k);
            v = k & 1 ? (int)(w & 127) : (int)(w >> 8 & 127);
            if (v > top) v = top;
        }
        par[k] = (unsigned char)v;
    }
}

// A full block, from the FX returns' hook (gate.s).
// (On the author's unit, with a busy project, the block's time left the UI
// seconds behind. Its time there goes as much to the cache lines a block
// touches, refilled every block as stock's own work evicts them, as to its
// instructions: hence every loop kept short, the light blocks, the rare
// paths out of the way, and the returns and inputs in blk.)
void mw_send_block(int slot)
{
    int v, n, moving = 0, half, tlev, type = fx_type;
    unsigned m;

    mw_clock_block();
    if (type >= n_fx) {                          // no effect, or the kit's is missing: no return
        if (moving) set_gains();
        run_type = -1;
        blk.state = 0;
        return;
    }

    for (v = 0; v < VOICES; v++) moving |= target(v) != g_voice[v];   // a send moved
    n = moving ? active() : blk.nv;
    if (n) idle = 0;
    else if (idle < IDLE_BLOCKS) idle++;
    if ((type != run_type || idle >= IDLE_BLOCKS || clear_at < clear_end) && unusual(type, moving)) return;

    // A-H: one word read a block, the lock pairs only while a lock plays.
    m = SMOOTH_FX(LOCK_WORD_MASK);
    if ((int)m != blk.lockw || (m & 0xc000) == LOCK_MARK) play_values(type, m);

    // LEV, Q13: 127 is about 2x, 71 about 0.6x; 16 bits -> 24, as the chorus
    // was heard. The gain is stepped across the block. The return goes out a
    // block late: a light block gives back the one worked out for it, a full
    // block the light block's (worked out from its input, xb, now), then
    // works out its own for the block after.
    half = blk.mode & 1;
    tlev = (lev * lev * blk.ltrim) >> 8;
    if (blk.state == 2) {
        mw_clock_date(1);
        run_fx(type, blk.xb, half ? &blk.ob[0][1] : blk.ob[0], half ? &blk.ob[1][1] : blk.ob[1]);
        mw_send_ret(&blk, PRE(slot, 0), tlev);
    }

    // The input, into xb: 32 frames, or for a 24 kHz effect the mean of each
    // pair; one voice needs no clamp: its gain is at most unity.
    if (moving) input_moving(half);
    else if (blk.nv > 1) input8(half);
    else mw_send_inl(&blk, &RX(0, 0));
    mw_clock_date(0);
    run_fx(type, blk.xb, half ? &blk.ob[0][1] : blk.ob[0], half ? &blk.ob[1][1] : blk.ob[1]);
    blk.state = 1;
    blk.glev = tlev;
}

// Everything below runs in the UI task: built for size, as the 128 KB the
// mods share holds core-ar2, every other mod and what is left of it is the
// send effects' work area. The audio block above stays at the build's -O2.
#pragma GCC optimize ("Os")

// ---------------------------------------------------------------- storage

static void *accessor(int track)
{
    char *project = (char *)PROJECT_SINGLETON();
    return (void *)KIT_TRACK_SOUND(project + PROJECT_KIT, track);
}

static void *live_sound(void *acc)
{
    word_t (*get)(void *) = (*(word_t (***)(void *))acc)[ACC_LIVE_SOUND / 4];
    return (void *)get(acc);
}

// The notice stock's sound setters send, without which a sound field is lost
// at a reboot unless the kit is saved (rytm2_mods voice-dac).
static void notify(void *acc)
{
    struct { const void *vtable; unsigned char kind; } info = { (const void *)SOUND_CONFIG_CHANGED_VT, 1 };
    void (*changed)(void *, void *) = (*(void (***)(void *, void *))acc)[ACC_CONFIG_CHANGED / 4];
    changed(acc, &info);
}

// The kit now in use: its first sound sits KIT_SOUND0 bytes in (the layout
// core-ar2's store-check reads), and stock's accessor gives that sound for the
// active kit, so the kit follows LOAD KIT and pattern changes. (The project's
// +352 object is not a kit: fields kept there were never saved; a fixed
// working-kit address did not follow a kit change.)
#define KIT_SOUND0 42

static void *live_kit(void)
{
    char *s = (char *)live_sound(accessor(0));
    return s ? s - KIT_SOUND0 : 0;
}

// The knobs or the effect changed: the next full block works par out again.
// (Written after them: the audio block can come between any two writes.)
static void knobs_moved(void)
{
    __asm__ volatile("" ::: "memory");
    *(volatile int *)&blk.lockw = ~0;
}

// The kit keeps its effect's id and A-H, each XOR the effect's default, so zero is the list's first effect at
// its defaults: a = id << 21 | A << 14 | B << 7 | C, b = D << 21 | E << 14 | F << 7 | G, c = H.
static void load_kit(void)
{
    unsigned w[3], id;
    int t, k, v, moved;
    w[0] = core_store_get(STORE(mw_send_a), live_kit(), 0);
    w[1] = core_store_get(STORE(mw_send_b), live_kit(), 0);
    w[2] = core_store_get(STORE(mw_send_c), live_kit(), 0);
    id = w[0] >> 21 & 63;
    t = id ? index_of(id) : n_fx > 0 ? 0 : MISSING;
    if (!id && t != MISSING) id = list[t]->id;
    moved = t != fx_type || id != fx_id;
    fx_type = (unsigned char)t;
    fx_id = id;
    for (k = 0; k < 8; k++) {
        unsigned word = w[k < 3 ? 0 : k < 7 ? 1 : 2];
        v = (int)(word >> (k < 3 ? 14 - 7 * k : k < 7 ? 21 - 7 * (k - 3) : 0) & 127);
        if (t != MISSING) {
            v ^= list[t]->c[k].def;
            if (v > top_of(list[t], k)) v = top_of(list[t], k);
        }
        if (v != knob[k]) { knob[k] = (unsigned char)v; moved = 1; }
    }
    if (moved) {                                 // another kit (or effect): SRC + NO has nothing of its to bring back
        knobs_moved();
        undo_type = -1;
    }
    lev = (unsigned char)((core_store_get(STORE(mw_send_lev), 0, 0) & 127) ^ LEV_DEFAULT);
}

// A missing effect's values stay as the kit has them.
static void save_kit(void)
{
    unsigned w[3] = { fx_id << 21, 0, 0 };
    int k;
    if (fx_type == MISSING)
        return;
    for (k = 0; k < 8; k++) {
        unsigned v = (unsigned)(knob[k] ^ list[fx_type]->c[k].def) & 127;
        if (k < 3) w[0] |= v << (14 - 7 * k);
        else if (k < 7) w[1] |= v << (21 - 7 * (k - 3));
        else w[2] |= v;
    }
    core_store_set(STORE(mw_send_a), live_kit(), 0, w[0]);
    core_store_set(STORE(mw_send_b), live_kit(), 0, w[1]);
    core_store_set(STORE(mw_send_c), live_kit(), 0, w[2]);
}

// A new effect starts from its own defaults.
static void set_type(int t)
{
    int k;
    fx_type = (unsigned char)t;
    fx_id = list[t]->id;
    for (k = 0; k < 8; k++) knob[k] = list[t]->c[k].def;
    knobs_moved();
    save_kit();
}

// ---------------------------------------------------------------- locks
// A-H's locks are set as stock sets its own (TrackPattern setLock on the FX
// track), so stock saves, copies, clears and plays them. UI task only.

static void *fx_track_pattern(void)
{
    return (void *)TRACK_PATTERN((void *)PATTERN_OF((void *)PROJECT_SINGLETON()), FX_TRACK);
}

static volatile unsigned short *lock_word(void *tp, int step, int w)
{
    void *locks = *(void **)((char *)tp + TP_LOCKS);
    char *table = (char *)(*(*(word_t (***)(void *))locks)[VT_LOCK_TABLE / 4])(locks);
    return (volatile unsigned short *)(table + LOCK_TRACK_BYTES * FX_TRACK + LOCK_STEP_BYTES * step + 2 * w);
}

static unsigned lock_mask(void *tp, int step)
{
    unsigned m = *lock_word(tp, step, LOCK_WORD_MASK);
    return (m & 0xc000) == LOCK_MARK ? m >> 1 & 0xff : 0;
}

// control k's lock on a step, or -1
static int lock_get(void *tp, int step, int k)
{
    unsigned w;
    if (!(lock_mask(tp, step) >> k & 1))
        return -1;
    w = *lock_word(tp, step, LOCK_WORD_FIRST + k / 2);
    return k & 1 ? (int)(w & 127) : (int)(w >> 8 & 127);
}

// sets control k's lock on a step to v, or clears it (v < 0): its pair's word,
// then word 0's mask
static void lock_set(void *tp, int step, int k, int v)
{
    unsigned mask = lock_mask(tp, step), w = *lock_word(tp, step, LOCK_WORD_FIRST + k / 2);
    unsigned hi = w == NO_LOCK ? 0 : w >> 8 & 127, lo = w == NO_LOCK ? 0 : w & 127;
    if (v >= 0) mask |= 1u << k; else mask &= ~(1u << k);
    if (k & 1) lo = v >= 0 ? (unsigned)v : 0; else hi = v >= 0 ? (unsigned)v : 0;
    SET_LOCK(tp, step, LOCK_WORD_FIRST + k / 2, mask >> (k & ~1) & 3 ? (int)(hi << 8 | lo) : NO_LOCK, 0);
    SET_LOCK(tp, step, LOCK_WORD_MASK, mask ? (int)(LOCK_MARK | mask << 1) : NO_LOCK, 1);
}

// the steps held in grid recording, 0-31 and 32-63 (stock fills them only then)
static void held_steps(unsigned *lo, unsigned *hi)
{
    char *rec = (char *)REC_STATE();             // a word: see singleton_t
    *lo = *(volatile unsigned *)(rec + REC_HELD_LO);
    *hi = *(volatile unsigned *)(rec + REC_HELD_HI);
}

static int first_held(void)
{
    unsigned lo, hi;
    int s;
    held_steps(&lo, &hi);
    for (s = 0; s < 64; s++)
        if ((s < 32 ? lo >> s : hi >> (s - 32)) & 1)
            return s;
    return -1;
}

// A turn of control k by steps on the FX page: with steps held in grid
// recording, their locks (from the lock, or the knob); in live recording, the
// knob, and a lock on the FX track's step playing, with a lock trig where
// there is none, as stock's recording does. 0: the caller turns the knob.
static int lock_turn(int k, int steps)
{
    void *tp = fx_track_pattern();
    unsigned lo, hi;
    int s, v, any = 0, top = top_of(cur(), k);
    if (!tp)
        return 0;
    held_steps(&lo, &hi);
    for (s = 0; s < 64; s++) {
        if (!((s < 32 ? lo >> s : hi >> (s - 32)) & 1))
            continue;
        v = lock_get(tp, s, k);
        v = (v < 0 ? knob[k] : v) + steps;
        lock_set(tp, s, k, v < 0 ? 0 : v > top ? top : v);
        any = 1;
    }
    if (any || !IS_LIVE_REC((void *)REC_STATE()))
        return any;
    s = PLAYING_STEP((void *)SEQ_STATE(), FX_TRACK);
    if (s < 0 || s > 63)
        return 0;
    if (!HAS_TRIG(tp, s) && !HAS_TRIG2(tp, s))
        ADD_LOCK_TRIG(tp, s, 1);
    v = knob[k] + steps;                         // the knob's new value, which the caller sets too
    lock_set(tp, s, k, v < 0 ? 0 : v > top ? top : v);
    return 0;
}

// An encoder pressed with steps held: their locks of that control cleared.
static int lock_clear(int k)
{
    void *tp = fx_track_pattern();
    unsigned lo, hi;
    int s, any = 0;
    if (!tp)
        return 0;
    held_steps(&lo, &hi);
    for (s = 0; s < 64; s++)
        if ((s < 32 ? lo >> s : hi >> (s - 32)) & 1) {
            if (lock_get(tp, s, k) >= 0)
                lock_set(tp, s, k, -1);
            any = 1;
        }
    return any;
}

// What the FX page shows for A-H: the first held step's locks, else the
// knobs; locked, the controls a held step locks.
static unsigned char disp[8];
static unsigned disp_locked;

static void view_values(void)
{
    void *tp;
    int k, s = page == PAGE_SHOWN_FX ? first_held() : -1;
    disp_locked = 0;
    for (k = 0; k < 8; k++) disp[k] = knob[k];
    if (s < 0 || !(tp = fx_track_pattern()))
        return;
    for (k = 0; k < 8; k++) {
        int v = lock_get(tp, s, k);
        if (v >= 0) {
            disp[k] = (unsigned char)(v > top_of(cur(), k) ? top_of(cur(), k) : v);
            disp_locked |= 1u << k;
        }
    }
}

// ---------------------------------------------------------------- UI

static int selected_track(void)
{
    char *project = (char *)PROJECT_SINGLETON();
    return TRACK_INDEX_OF(project + PROJECT_TRACKSEL);
}

// What the open page shows, folded into one word: a redraw is asked for when
// it changes. (A full page is some 500 drawing calls; drawn at every tick it
// kept the unit's UI busy, and the knobs seemed to lag on the screen.)
static unsigned last_shown = ~0u;

static int sending(void);
static int page_up(int p);
static void header_keep(void);
static void header_send(void);
static void header_end(void);

static unsigned shown_state(void)
{
    unsigned h = (unsigned)page * 31u + fx_type * 131u + lev * 7u + (unsigned)(shown_knob + 1) * 977u + (random_ticks != 0) * 11u;
    int k, sel = selected_track();
    view_values();
    for (k = 0; k < 8; k++) h = h * 33u + disp[k];
    h = h * 33u + disp_locked;
    h = h * 33u + (unsigned)sending();
    if (IS_KEY_HELD(KEY_FUNC)) h = h * 33u + 1000u + (unsigned)cpu_shown;
    if (sel >= 0 && sel < SOUND_TRACKS) h = h * 33u + send[sel] + (unsigned)sel * 128u;
    return h;
}

// ev_tick, about 20 Hz: copy each sound's send and the kit's values for the
// audio block, close a page whose track went away, and redraw an open page.
void mw_send_tick(char *ctrl)
{
    int track;
    if (!ready)
        return;
    g_ctrl = ctrl;
    for (track = 0; track < SOUND_TRACKS; track++) {
        void *live = live_sound(accessor(track));
        send[track] = (unsigned char)(live ? core_store_get(STORE(mw_send_send), live, 0) & 127 : 0);
    }
    load_kit();
    if (show_ticks && !--show_ticks) {
        if (page == PAGE_SHOWN_SEND) header_end();   // the send's name leaves the header with its value
        shown_knob = -1;
    }
    if (random_ticks) random_ticks--;
    if (page) {
        int sel = selected_track();
        if ((page == PAGE_SHOWN_FX) != (sel == FX_TRACK) || sel < 0 || sel > FX_TRACK)
            page = 0;
        else if (!page_up(page)) {               // its view stepped on: stock's page, drawn clean
            page = 0;
            ctrl[0x20] = 1;
        }
        if (page == PAGE_SHOWN_FX) header_keep();
        if (page && shown_state() != last_shown)  // redraw only on a change, as stock's pages do
            ctrl[0x20] = 1;
    }
}

// Stock's window for the held steps' retrig locks (RETRIG pressed with steps
// held in grid recording) is over the page: it stays up until the steps are
// let go, whether RETRIG is still held or not, and takes every knob turn and
// push while it is, knobs A, D, E and H setting its four values. So the mod's
// pages must not take them first. The window is known by its draw routine in
// the view controller's ring, as the last frame of the page found it
// (draw_popups); the steps let go close it before the next frame. (RETRIG
// held first, the track's retrig menu, leaves the knobs with the page on
// stock, and so here.)
#define RETRIG_KNOB(k) ((k) == 0 || (k) == 3 || (k) == 4 || (k) == 7)
static unsigned char retrig_up;    // the window was in the ring at the last frame
static int retrig_window(void)
{
    unsigned lo, hi;
    if (!retrig_up)
        return 0;
    held_steps(&lo, &hi);
    return (lo | hi) != 0;
}

// SRC + YES on the FX page: A-H at random, a feedback (FDBK) kept below its
// runaway (100 of 127); SRC + NO: the values before it, once. The kit keeps
// them as if turned; locks stay.
static void random_knobs(int roll)
{
    int k;
    if (fx_type == MISSING)
        return;
    for (k = 0; k < 8; k++) {
        if (roll) {
            unsigned v = (unsigned)top_of(list[fx_type], k) + 1;
            undo_knob[k] = knob[k];
            urnd = urnd * 1664525u + DTCN0;
            v = (urnd >> 16) * v >> 16;
            if (list[fx_type]->c[k].icon == MW_IC_FDBK) v = v * 101 >> 7;
            if (list[fx_type]->c[k].icon != MW_IC_EMPTY) knob[k] = (unsigned char)v;
        } else if (undo_type == fx_type) {
            knob[k] = undo_knob[k];
        }
    }
    undo_type = roll ? fx_type : -1;
    random_ticks = roll ? SHOW_TICKS : 0;
    knobs_moved();
    save_kit();
    if (g_ctrl)
        g_ctrl[0x20] = 1;
}

// ev_key: the page keys step through core-ar2's lists, so a page key, a menu
// key or any other key but FUNC, TRK, the trigs, the pads and the transport
// leaves the mod's page as far as this mod knows; the next frame that draws
// one of its pages tells it again (mw_send_draw), and that frame is asked for
// here, so a key that changes nothing on the screen does not leave the page
// unknown until something else draws it.
int mw_send_key(void *brain, char *ev)
{
    int key = *(int *)(ev + 12), flags = *(int *)(ev + 16);
    (void)brain;
    if (!ready || !(flags & KEY_PRESSED))
        return 0;
    // TRK lets go of the page as any other key does: a double press opens stock's list, which stock draws without
    // asking the page again, so a page kept would be drawn over it. TRK + a pad still changes track.
    if (key == KEY_FUNC || key <= KEY_TRIG_LAST
        || (key >= KEY_PAD_FIRST && key <= KEY_PAD_LAST) || (key >= KEY_RECORD && key <= KEY_STOP))
        return 0;
    if (page == PAGE_SHOWN_FX && (key == KEY_YES || key == KEY_NO) && IS_KEY_HELD(KEY_SRC)) {
        random_knobs(key == KEY_YES);
        return 1;
    }
    if (page && key >= KEY_PUSH_FIRST && key <= KEY_PUSH_LAST && retrig_window())
        return !RETRIG_KNOB(key - KEY_PUSH_FIRST);   // as the turns: the window's four go to stock, the others do nothing
    if (page && key >= KEY_PUSH_FIRST && key <= KEY_PUSH_LAST) {
        if (page == PAGE_SHOWN_SEND)             // LEVELS: the send's encoder pressed does nothing; the others are stock's own
            return key == KEY_PUSH_FIRST + KNOB_SND;
        lock_clear(key - KEY_PUSH_FIRST);        // with steps held: their locks of that control
        return 1;                                // an encoder pressed on the FX page: nothing else, the page stays
    }
    if (page && g_ctrl)
        g_ctrl[0x20] = 1;                        // the frame that tells which page is up after this key
    page = 0;
    drawn = 0;                                   // what stock asked before the key is the page left
    return 0;
}

// ev_enc: on the FX page A-H set its controls, FUNC + A chooses the effect
// and FUNC + E sets LEV; on LEVELS knob F sets the track's send and the other
// knobs are left to stock.
int mw_send_enc(void *brain, char *ev)
{
    int enc = *(int *)(ev + 12), delta = *(int *)(ev + 16), steps, func, per;
    (void)brain;
    if (!ready || !page || enc < 0 || enc > 7)
        return 0;
    if (retrig_window())                         // stock's: A, D, E and H are the window's, the others do nothing
        return !RETRIG_KNOB(enc);
    if (page == PAGE_SHOWN_SEND && enc != KNOB_SND)
        return 0;
    func = page == PAGE_SHOWN_FX && IS_KEY_HELD(KEY_FUNC) != 0;
    if (enc != acc_enc || func != acc_func) { acc_enc = enc; acc_func = func; acc_cnt = 0; }
    per = func && enc == 0 ? TYPE_COUNTS : !func && page == PAGE_SHOWN_FX && cur()->c[enc].icon == MW_IC_SYNC ? SYNC_COUNTS : COUNTS;
    acc_cnt += delta;
    steps = acc_cnt / per;
    acc_cnt -= steps * per;
    shown_knob = func ? (enc == 4 ? SHOWN_LEV : -1) : enc;
    show_ticks = SHOW_TICKS;
    if (page == PAGE_SHOWN_SEND) header_send();
    if (g_ctrl)
        g_ctrl[0x20] = 1;                        // redraw now, not at the next tick
    if (!steps)
        return 1;
    if (page == PAGE_SHOWN_FX && func) {
        if (enc == 0) {                          // from MISSING: right the first effect, left the last
            int t = fx_type == MISSING ? (steps > 0 ? 0 : n_fx - 1) : fx_type + (steps > 0 ? 1 : -1);
            if (t >= 0 && t < n_fx) set_type(t);
        } else if (enc == 4) {
            int v = lev + steps;
            lev = (unsigned char)(v < 0 ? 0 : v > 127 ? 127 : v);
            core_store_set(STORE(mw_send_lev), 0, 0, (unsigned)(lev ^ LEV_DEFAULT));
        }
    } else if (page == PAGE_SHOWN_FX) {
        int v;
        if (cur()->c[enc].icon == MW_IC_EMPTY)
            return 1;
        if (lock_turn(enc, steps))
            return 1;
        v = knob[enc] + steps;
        knob[enc] = (unsigned char)(v < 0 ? 0 : v > top_of(cur(), enc) ? top_of(cur(), enc) : v);
        knobs_moved();
        save_kit();
    } else {
        int sel = selected_track(), v;
        void *acc, *live;
        if (sel < 0 || sel >= SOUND_TRACKS)
            return 1;
        acc = accessor(sel);
        live = live_sound(acc);
        if (!live)
            return 1;
        v = send[sel] + steps;
        v = v < 0 ? 0 : v > 127 ? 127 : v;
        send[sel] = (unsigned char)v;
        core_store_set(STORE(mw_send_send), live, 0, (unsigned)v);
        notify(acc);
    }
    return 1;
}

static int levels_send(void);

// ev_project: a loaded or new project starts clean. Until the first one the
// kit is not built, so nothing runs.
void mw_send_project(int how, unsigned dropped)
{
    (void)how;
    (void)dropped;
    page = 0;
    if (n_fx < 0) build_list();
    idle = IDLE_BLOCKS;                          // cleared at once, then silent until a send
    mw_levels_send = levels_send;
    ready = 1;
}

// ---------------------------------------------------------------- pages
// core-ar2 0.4 lists the pages behind the page keys: DELAY on the FX track
// steps DELAY, then the FX page; AMP on a sound track steps AMP, then LEVELS
// (levels.c, in every variant), whose knob F is this bus's send while an
// effect is installed. Page ids 12-15 are rytm2_mods' and the AE ports'. Each
// page carries a parameter id that core hands this mod first (core_params):
// stock asks its value and text while it draws the page, which tells
// mw_send_draw which page is up, and the mod draws its own controls over
// stock's. The ids are records of the hidden TEST machines, which no machine
// uses; build.json points their sound index nowhere (-1), so stock maps them
// to no word.
struct core_page { int page; const char *name; int ids[8]; };
struct core_page_fn { int page; const struct core_page *(*info)(int page); };
struct core_view_page { int view; int page; int (*shown)(void *view); };
struct core_text { void *obj; int id; int value; char *buf; };
struct core_param {
    int first, last;
    int (*get)(int id, int *value);
    int (*delta)(void *view, int id, int delta, int func);
    int (*text)(struct core_text *t);
};

#define PAGE_FX 17
#define VIEW_DELAY 5               // CORE_VIEW_DELAY, the FX track's
#define ID_FX 430                  // knob A of the FX page
#define ID_SEND 431                // knob F of LEVELS
#define VIEW_PAGES 124             // a view: its page list (core's copy)
#define VIEW_SEL 140               // and the selected index in it

// Core asks a page's shown each time the page key steps onto it, with the
// view: kept, it tells which page that view has selected. A frame can ask
// this mod's ids just before the key steps off its page (mw_send_key), so a
// page whose view has stepped on is not up, whatever stock last asked. With
// no send effect installed the key steps over the FX page, as on stock, and
// LEVELS has no send.
static char *fx_view;

static int shown_fx(void *view) { fx_view = view; return n_fx > 0; }
static int levels_send(void) { return n_fx > 0 ? ID_SEND : 0; }

static int page_up(int p)
{
    char *v = fx_view;
    if (p == PAGE_SHOWN_SEND) return mw_levels_up();
    return !v || (*(int **)(v + VIEW_PAGES))[*(int *)(v + VIEW_SEL)] == PAGE_FX;
}

// The FX page's entry, asked each time: its title is the kit's effect.
static struct core_page page_fx = { PAGE_FX, "SEND FX", { ID_FX } };

static const char *fx_title(void);

static const struct core_page *fx_info(int p)
{
    (void)p;
    page_fx.name = ready ? fx_title() : "SEND FX";
    return &page_fx;
}

const struct core_page_fn mw_send_page_fx = { PAGE_FX, fx_info };
const struct core_view_page mw_send_view_fx = { VIEW_DELAY, PAGE_FX, shown_fx };

static int mw_send_get(int id, int *value)
{
    int sel;
    if (id == ID_FX) {
        drawn |= 1 << PAGE_SHOWN_FX;
        *value = knob[0] << 8;
        return 1;
    }
    drawn |= 1 << PAGE_SHOWN_SEND;
    sel = selected_track();
    *value = (sel >= 0 && sel < SOUND_TRACKS ? send[sel] : 0) << 8;
    return 1;
}

// The pages' knobs never get a turn here: mw_send_enc takes it first.
static int mw_send_delta(void *view, int id, int delta, int func)
{
    (void)view;
    (void)id;
    (void)delta;
    (void)func;
    return 1;
}

// A value's text, which a turn asks without a get: the page is up too.
static int mw_send_text(struct core_text *t)
{
    drawn |= 1 << (t->id == ID_FX ? PAGE_SHOWN_FX : PAGE_SHOWN_SEND);
    return 0;
}

const struct core_param mw_send_params = { ID_FX, ID_SEND, mw_send_get, mw_send_delta, mw_send_text };

// ---------------------------------------------------------------- the header
// Stock's header shows a text for a while (a page's title after its key, a parameter's name while its knob
// turns), then the kit's name again: SHOW_HEADER sets the text and starts its count, kept in the same object as
// the recorder's state. On the FX page the effect's name stays up while the page is, and a turned control's name
// takes its place while the value shows; on LEVELS the send's name shows with its value.
typedef void (*show_header_t)(void *state, void *string);
typedef void (*hide_header_t)(void *state);
typedef void (*string_from_cstr_t)(void *string, const char *text, void *allocator);
typedef void (*string_dtor_t)(void *string);
typedef int (*text_width_t)(void *ctx, const char *const *text, int count);
#define SHOW_HEADER ((show_header_t)SHOW_HEADER_AT)
#define HIDE_HEADER ((hide_header_t)HIDE_HEADER_AT)
#define TEXT_WIDTH ((text_width_t)TEXT_WIDTH_AT)
#define HEADER_TEXT 72             // the state: the text shown (a String: its characters' pointer)
#define HEADER_COUNT 76            // and what is left of its time, counted down to 0
#define HEADER_FULL 70             // the count stock starts a text with
#define HEADER_LOW 20              // the effect's name is given its full time again below this
#define HEADER_WIDTH 66            // the columns a header text has
#define HEADER_MAX 28

// A control's names: its label as the effect gives it (up to five letters), the three letters a stock page has
// room for, and its name in the header. A label not listed is cut to three letters and named by itself.
static const struct { char label[5], abbr[4], name[10]; } names[] = {
    { "SPD", "SPD", "SPEED" }, { "DEP", "DEP", "DEPTH" }, { "TIME", "TIM", "TIME" }, { "WDTH", "WID", "WIDTH" },
    { "FDBK", "FDB", "FEEDBACK" }, { "HPF", "HPF", "HP FILTER" }, { "LPF", "LPF", "LP FILTER" },
    { "TUNE", "TUN", "TUNE" }, { "SHP", "SHP", "SHAPE" }, { "SHPE", "SHP", "SHAPE" }, { "LAG", "LAG", "LAG" },
    { "FREQ", "FRQ", "FREQUENCY" }, { "STG", "STG", "STAGES" }, { "FOLD", "FLD", "FOLD" },
    { "SYMM", "SYM", "SYMMETRY" }, { "DYN", "DYN", "DYNAMICS" }, { "DRV", "DRV", "DRIVE" },
    { "TONE", "TON", "TONE" }, { "BLND", "MIX", "BLEND" },
};

static int same(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

static int named(const char *label)
{
    unsigned i;
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
        if (same(names[i].label, label)) return (int)i;
    return -1;
}

// The label under a control: three letters.
static const char *abbr(const char *label, char *buf)
{
    int i = named(label);
    if (i >= 0) return names[i].abbr;
    for (i = 0; i < 3 && label[i]; i++) buf[i] = label[i];
    buf[i] = 0;
    return buf;
}

static char *join(char *to, const char *a, const char *b)
{
    char *p = to, *end = to + HEADER_MAX - 1;
    while (*a && p < end) *p++ = *a++;
    if (*b && p < end) *p++ = ' ';
    while (*b && p < end) *p++ = *b++;
    *p = 0;
    return to;
}

static int fits(const char *text) { return TEXT_WIDTH(TEXT_CTX, &text, -1) <= HEADER_WIDTH; }

static void *header_state(void) { return (void *)REC_STATE(); }

// The text the header shows now, or 0 once its time is over.
static const char *header_now(void)
{
    char *state = header_state();
    return *(int *)(state + HEADER_COUNT) > 0 ? *(const char **)(state + HEADER_TEXT) : 0;
}

static void header_show(const char *text)
{
    unsigned string[2];
    char allocator;
    ((string_from_cstr_t)STRING_FROM_CSTR_AT)(string, text, &allocator);
    SHOW_HEADER(header_state(), string);
    ((string_dtor_t)STRING_DTOR_AT)(string);
}

// What the FX page's header reads: RANDOM after SRC + YES, a turned control's name, else the effect's. The name
// goes with the effect's where both fit ("CHORUS TIME"), then with the effect's and the control's own label
// ("CHORUS FDBK"), else alone ("SYMMETRY").
// The FX page's title: "SEND: CHORUS", so the page reads as the send bus's and not as a stock one. Where that is
// too wide for the header the first of these that fits: "SEND:WAVEFOLDER", "SND: WAVEFOLDER", "SND:WAVEFOLDER",
// and last the effect's name alone.
static char *title(char *to, const char *name)
{
    static const char *const lead[] = { "SEND: ", "SEND:", "SND: ", "SND:", "" };
    unsigned i;
    for (i = 0; i < sizeof lead / sizeof lead[0]; i++) {
        char *p = to, *end = to + HEADER_MAX - 1;
        const char *a = lead[i], *n = name;
        while (*a) *p++ = *a++;
        while (*n && p < end) *p++ = *n++;
        *p = 0;
        if (fits(to)) break;
    }
    return to;
}

// The page's name as stock shows it when its key is pressed: the same title.
static const char *fx_title(void)
{
    static char text[HEADER_MAX];
    return title(text, cur()->name);
}

static char header_text[HEADER_MAX], header_last[HEADER_MAX];
static int header_for = -1;        // what header_text was made for
static int header_wait;            // ticks until a refused text is shown again
#define HEADER_RETRY 10

static void header_make(void)
{
    const struct mw_fx *fx = cur();
    int k = shown_knob, what = random_ticks ? 1 << 16 : fx_type << 8 | (k + 1), i;
    if (what == header_for)
        return;
    header_for = what;
    if (random_ticks) join(header_text, "RANDOM", "");
    else if (k == SHOWN_LEV) join(header_text, "FX VOLUME", "");
    else if (k < 0 || k > 7 || fx->c[k].icon == MW_IC_EMPTY) title(header_text, fx->name);
    else {
        const char *label = fx->c[k].label, *name = (i = named(label)) >= 0 ? names[i].name : label;
        if (!fits(join(header_text, fx->name, name)) && !fits(join(header_text, fx->name, label)))
            join(header_text, name, "");
    }
}

// Each tick while the FX page is up. The effect's name (or what stands for it) is shown when the header is free
// or what this page last put there has changed, and given its full time again before it runs out; a text stock
// put there itself is left its time.
static void header_keep(void)
{
    const char *now;
    header_make();
    now = header_now();
    if (now && same(now, header_text)) {
        int *count = (int *)((char *)header_state() + HEADER_COUNT);
        if (*count < HEADER_LOW) *count = HEADER_FULL;
    } else if (!same(header_text, header_last) || (!now && !header_wait)) {
        header_show(header_text);                // stock may refuse a text (a mode of its own holds the header):
        header_wait = HEADER_RETRY;              // asked again only now and then
    }
    if (header_wait) header_wait--;
    join(header_last, header_text, "");
}

// LEVELS: the send's name while its value shows, with the effect's where it is installed and both fit.
static void header_send(void)
{
    char text[HEADER_MAX];
    const char *now = header_now();
    if (fx_type == MISSING || !fits(join(text, cur()->name, "SEND")))
        join(text, "FX SEND", "");
    if (!now || !same(now, text))
        header_show(text);
    else
        *(int *)((char *)header_state() + HEADER_COUNT) = HEADER_FULL;
    join(header_last, text, "");
}

static void header_end(void)
{
    const char *now = header_now();
    if (now && same(now, header_last))
        HIDE_HEADER(header_state());
}

// ---------------------------------------------------------------- drawing
// The pages are drawn with stock's own routines, so every control looks as on a stock page: the dial, the fader
// and the filter box are stock's pictures, a label is stock's text. Rows count up from the screen's bottom row
// (0), as stock's routines take them. A page has four columns of 32 and two rows of knobs; stock draws a knob's
// picture centred on (16 + 32 column, 46 or 24) and its label's bottom row at 33 or 11.

typedef void (*blit_t)(void *bmp, void *picture, int x, int y, int centred);
typedef void (*dial_t)(int value, void *bmp, int x, int y, int kind);
typedef void (*fader_t)(void *functor, int value, void *bmp, int x, int y, int one);
typedef void (*filter_box_t)(void *view, void *bmp, int x, int column, int row, int hpf, int lpf);
#define BLIT ((blit_t)BLIT_AT)                   // a picture, centred on x, y
#define DIAL ((dial_t)DIAL_AT)                   // a dial at an 8.8 value
#define FADER ((fader_t)FADER_AT)                // a fader at an 8.8 value (the routine stock's records call)
#define FILTER_BOX ((filter_box_t)FILTER_BOX_AT) // the DELAY page's box over two columns: x its left, 8.8 values
#define NONE_PICTURE ((void *)NONE_PICTURE_AT)   // the dithered box of a knob without a parameter
#define DIAL_PLAIN 17              // DIAL's kinds: from the left stop round to the right
#define DIAL_BIPOLAR 8             // and from the middle, with its centre mark
#define CELL_X(k) (16 + 32 * ((k) & 3))
#define PICTURE_Y(k) ((k) < 4 ? 46 : 24)
#define NONE_Y(k) ((k) < 4 ? 43 : 21)            // where stock centres the dithered box
#define WORD_Y(k) ((k) < 4 ? 44 : 22)            // the bottom row of a word drawn in a picture's place
#define LABEL_Y(k) ((k) < 4 ? 33 : 11)
#define PAGE_BOTTOM 9              // the rows between stock's header and footer bars
#define PAGE_TOP 54

static void *g_bmp;

static void cell_label(int k, const char *t) { mw_levels_text(g_bmp, CELL_X(k), LABEL_Y(k), t); }
static void cell_word(int k, const char *t) { mw_levels_text(g_bmp, CELL_X(k), WORD_Y(k), t); }
static void cell_none(int k) { BLIT(g_bmp, NONE_PICTURE, CELL_X(k), NONE_Y(k), 1); }
static void cell_dial(int k, int v, int kind) { DIAL(v << 8, g_bmp, CELL_X(k), PICTURE_Y(k), kind); }
static void cell_fader(int k, int v) { FADER(0, v << 8, g_bmp, CELL_X(k), PICTURE_Y(k), 1); }
// A control locked on the held step: its picture inverted, as stock inverts a locked knob's.
static void cell_locked(int k) { FILLRECT(g_bmp, CELL_X(k) - 9, PICTURE_Y(k) - 7, CELL_X(k) + 9, PICTURE_Y(k) + 7, -1); }

// v in figures, at least digits of them; sign: + before a value above 0, as stock writes a bipolar one.
static const char *number(char *buf, int v, int digits, int sign)
{
    char t[8];
    int n = 0, i = 0;
    unsigned u = (unsigned)(v < 0 ? -v : v);
    do { t[n++] = (char)('0' + u % 10); u /= 10; } while (u || n < digits);
    if (v < 0) buf[i++] = '-';
    else if (sign && v > 0) buf[i++] = '+';
    while (n) buf[i++] = t[--n];
    buf[i] = 0;
    return buf;
}

static const char type8_name[8][5] = { "LP4", "LP2", "BP2", "HP2", "LPN", "NOT1", "NOT2", "OFF" };

// A value shown by name, as the effect gives it (OFF, RAND, a ratio), or 0 for the number.
static const char *special(int k)
{
    const struct mw_fx *fx = cur();
    return fx->text ? fx->text(k, disp[k]) : 0;
}

// A stepped control: its picture is its value in words (a division, a count, ON or OFF), as on stock's COMPRESSOR.
static int stepped(int icon)
{
    return icon == MW_IC_SYNC || icon == MW_IC_SWITCH || icon == MW_IC_TYPE8 || icon == MW_IC_STAGES
        || icon == MW_IC_BITS || icon == MW_IC_T128 || icon == MW_IC_TYPE;
}

// Control k's value as text: the effect's own word, a stepped control's, else the number, signed from the middle
// for a bipolar control.
static const char *value_text(int k, char *buf)
{
    static const unsigned char n128[14] = { 1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128 };
    static const char name128[14][6] = { "1/128", "1/64", "1/64.", "1/32", "1/32.", "1/16", "1/16.", "1/8", "1/8.", "1/4", "1/4.", "1/2", "1/2.", "1" };
    const struct mw_fx *fx = cur();
    const char *word = special(k);
    int v = disp[k], j;
    if (word) return word;
    switch (fx->c[k].icon) {
    case MW_IC_SYNC: return div_name[v < DIVS ? v : DIVS - 1];
    case MW_IC_SWITCH: return v ? "ON" : "OFF";
    case MW_IC_TYPE8: return type8_name[v >> 4];
    case MW_IC_TYPE: return v < 43 ? "LP" : v < 86 ? "BP" : "HP";
    case MW_IC_STAGES: return number(buf, 2 + 2 * (v * 3 / 127), 0, 0);   // 2, 4, 6 or 8 stages
    case MW_IC_BITS: return number(buf, 16 - v * 15 / 127, 0, 0);        // the bits left
    case MW_IC_T128:
        for (j = 0; j < 14; j++)
            if (n128[j] == v + 1) return name128[j];
        return number(buf, v + 1, 0, 0);
    }
    return bipolar(fx, k) ? number(buf, v - 64, 0, 1) : number(buf, v, 0, 0);
}

// The filter box that starts at control k: 1 an HPF with the LPF after it, the pair stock's DELAY page draws as one
// box; 2 a filter alone with an unused knob after it in its row, drawn as the same box with the other side open,
// over both; 0 none (a filter with a control after it is a dial).
static int box_at(const struct mw_fx *fx, int k)
{
    int icon = fx->c[k].icon, next = (k & 3) < 3 ? fx->c[k + 1].icon : -1;
    if (icon == MW_IC_HPF && next == MW_IC_LPF) return 1;
    if (k & 3 && fx->c[k - 1].icon == MW_IC_HPF && icon == MW_IC_LPF) return 0;   // the pair's LPF
    return (icon == MW_IC_HPF || icon == MW_IC_LPF) && next == MW_IC_EMPTY ? 2 : 0;
}

static int sending(void)
{
    int t, n = 0;
    for (t = 0; t < SOUND_TRACKS; t++) n += send[t] != 0;
    return n;
}

// The FX page while FUNC is held: what FUNC + a knob sets, and what the bus is doing. A the effect's number
// (FUNC + A chooses it), B how many tracks send, D the audio block's share of the CPU, E the return's level
// (FUNC + E).
static void __attribute__((noinline)) draw_func(void)
{
    char buf[8];
    int n = (cpu_shown + 5) / 10, i = 0;
    cell_word(0, number(buf, (int)fx_id, 2, 0));
    cell_label(0, "FX");
    cell_word(1, number(buf, sending(), 0, 0));
    cell_label(1, "SND");
    cell_none(2);
    number(buf, n > 99 ? 99 : n, 0, 0);
    while (buf[i]) i++;
    buf[i] = '%';
    buf[i + 1] = 0;
    cell_word(3, buf);
    cell_label(3, "CPU");
    cell_fader(4, lev);
    cell_label(4, shown_knob == SHOWN_LEV ? number(buf, lev, 0, 0) : "VOL");
    cell_none(5);
    cell_none(6);
    cell_none(7);
}

// The FX page, between stock's header and footer bars: the eight controls on stock's grid, each a stock picture
// by its kind with a three-letter label, or its value while its knob turns or the held step locks it.
// MW_IC_COMB, MW_IC_BAND and MW_IC_SKIP, which drew one picture over two columns, are a dial each.
static void __attribute__((noinline)) draw_fx(void)
{
    const struct mw_fx *fx = cur();
    char buf[8];
    int k;
    FILLRECT(g_bmp, 0, PAGE_BOTTOM, 127, PAGE_TOP, 0);
    if (IS_KEY_HELD(KEY_FUNC)) {
        draw_func();
        return;
    }
    for (k = 0; k < 8; k++) {
        const struct mw_fx_control *c = &fx->c[k];
        int icon = c->icon, v = disp[k], box = box_at(fx, k), locked = disp_locked >> k & 1;
        if (icon == MW_IC_EMPTY) {
            if (!(k & 3) || box_at(fx, k - 1) != 2) cell_none(k);
            continue;
        }
        if (box == 1) FILTER_BOX(0, g_bmp, CELL_X(k) - 10, 0, k >> 2, v << 8, disp[k + 1] << 8);
        else if (box) FILTER_BOX(0, g_bmp, CELL_X(k) - 10, 0, k >> 2, icon == MW_IC_HPF ? v << 8 : 0, icon == MW_IC_HPF ? 127 << 8 : v << 8);
        else if (icon == MW_IC_LPF && k & 3 && box_at(fx, k - 1) == 1) ;        // in the pair's box
        else if (stepped(icon)) cell_word(k, value_text(k, buf));
        else cell_dial(k, v, bipolar(fx, k) || icon == MW_IC_BIP ? DIAL_BIPOLAR : DIAL_PLAIN);
        cell_label(k, shown_knob == k || locked ? value_text(k, buf) : abbr(c->label, buf));
        if (locked) cell_locked(k);
    }
}

// LEVELS: knob F, the selected track's send, drawn over what stock drew for its id: stock's dial, as OVR's, so
// it stands apart from the faders of SRC and SMP above it, and SND or the value while the knob turns. Stock
// draws the page's other knobs.
static void __attribute__((noinline)) draw_send(void)
{
    char buf[8];
    int sel = selected_track();
    if (sel < 0 || sel >= SOUND_TRACKS)
        return;
    FILLRECT(g_bmp, CELL_X(KNOB_SND) - 16, LABEL_Y(KNOB_SND) - 1, CELL_X(KNOB_SND) + 15, PICTURE_Y(KNOB_SND) + 7, 0);
    cell_dial(KNOB_SND, send[sel], DIAL_PLAIN);
    cell_label(KNOB_SND, shown_knob == KNOB_SND ? number(buf, send[sel], 0, 0) : "SND");
}

// ev_draw, after stock composed the frame: a page of this mod's whose id
// stock just asked is the one up (a frame that asked none, such as a header
// redraw, leaves it as it was; a key leaves it, mw_send_key), while its view
// still has it selected (page_up).
// Stock's popups and notices (KIT 1 SAVED!, COPY PATTERN, BANK A : CHOOSE
// PTN, the tempo) are windows the view controller draws over the page's
// view, in drawAll (ring head ctrl + 20, under the lock at ctrl + 4): each
// is added after stock's footer bar while it is up. ev_draw comes after
// drawAll, so what this mod draws covered them: they are drawn again over
// it, but the title window, which stock drew itself and nothing here covers.
struct win_node { struct win_node *next, *prev; void *win; };
typedef void (*win_draw_t)(void *win, void *bmp);
typedef void (*lock_guard_t)(void *guard, void *mutex);
typedef void (*unlock_guard_t)(void *guard);
#define LOCK_GUARD ((lock_guard_t)LOCK_GUARD_AT)     // stock's scoped lock: takes the mutex
#define UNLOCK_GUARD ((unlock_guard_t)UNLOCK_GUARD_AT)   // and gives it back
#define VC_MUTEX 4                 // the view controller: its windows' lock
#define VC_WINDOWS 20              // and their ring's head
#define WIN_DRAW 16                // a window's vtable: draw(win, bmp)
#define WIN_COVERED 23             // a window: 1 while a full-screen menu (KIT ...) covers it, and drawAll skips it

static void __attribute__((noinline)) draw_popups(char *ctrl, void *bmp)
{
    struct win_node *head = (struct win_node *)(ctrl + VC_WINDOWS), *n;
    struct { void *mutex; unsigned char held, pad[3]; } guard;   // as drawAll's
    int after = 0;
    LOCK_GUARD(&guard, ctrl + VC_MUTEX);
    for (n = head->next; n != head; n = n->next) {
        win_draw_t draw = *(win_draw_t *)(*(char **)n->win + WIN_DRAW);
        if ((word_t)draw == RETRIG_DRAW_AT) retrig_up = 1;
        if ((word_t)draw == FOOTER_DRAW_AT) after = 1;
        else if (after && (word_t)draw != TITLE_DRAW_AT) draw(n->win, bmp);
    }
    UNLOCK_GUARD(&guard);
}

void mw_send_draw(void *bmp, void *ctrl)
{
    int d = drawn, was = page;
    char *view;
    drawn = 0;
    retrig_up = 0;
    if (d & 1 << PAGE_SHOWN_FX) page = PAGE_SHOWN_FX;
    else if (d & 1 << PAGE_SHOWN_SEND) page = PAGE_SHOWN_SEND;
    if (page && !page_up(page))
        page = 0;
    // A full-screen menu over the page's view (the KIT menu, OS UPGRADE): stock's
    // alone, as its own pages are (the page was drawn under it, mixed with it).
    view = page == PAGE_SHOWN_FX ? fx_view : mw_levels_view;
    if (page && view && view[WIN_COVERED])
        page = 0;
    if (!page)
        return;
    if (page != was) {                           // just opened
        acc_enc = -1;
        shown_knob = -1;
        show_ticks = 0;
    }
    last_shown = shown_state();
    g_bmp = bmp;
    if (page == PAGE_SHOWN_FX) draw_fx(); else draw_send();
    draw_popups((char *)ctrl, bmp);
}
