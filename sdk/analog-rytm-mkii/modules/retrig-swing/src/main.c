// SPDX-License-Identifier: GPL-3.0-or-later
// Quantize Retrig to Swing for the Analog Rytm MKII, OS 1.74: the hits of a trig's
// retrig follow the pattern's swing.
//
// Stock swings the trig and then runs its retrig evenly from there, so a trig on step 1
// with RATE 1/16 and a long LEN plays straight 16ths against swung tracks. Here every
// hit lands where a trig of that track would have been: on a step, at that step's swung
// time; between two steps, in proportion between the two. A trig's micro timing moves
// its whole roll, as on stock. Which hits LEN lets through is counted on the straight
// grid, so swing never adds or drops one.
//
// Stock runs a retrig in the audio block with a tick counter (960 ticks a whole note) and
// the next tick's deadline on the musical clock, 90000 units a tick at any tempo. A count
// of 1 always fires at the deadline and reloads 960. ev_render_out, after the block, sets
// both for the next hit. The first count that could fire on stock is 12 ticks away, 10 ms
// at 300 BPM, so one track a block is enough and no block has more work than that.
//
// Two hooks in stock tell it what it needs: the sequencer leaves the trig's step in a
// spare byte of its trig event, and the audio block marks a track when a trig starts a
// retrig. Pad retrigs (the RETRIG menu) are not touched.
//
// Swing is what the pattern has: stock's amount and the track's swing trigs or, when
// Improved EFGH is in the build, its groove (efgh_shift, weak).

#include <stdint.h>
#include "analog-rytm-mk2/store.h"

#define TRACKS 12
#define TICK 90000                      // musical-clock units in a tick
#define STEP_UNIT 1500                  // clock units in 1/600 step, per pulse of the step
#define PULSE_TICKS 10
#define FIRES 1                         // the count that always fires
#define NO_END 0x7fffffff

#define RT_ACTIVE ((volatile uint8_t *)0x8000fe44)      // [t] 1: a pad's retrig
#define RT_DEADLINE ((volatile int32_t *)0x8000fdec)    // [t] its next tick
#define RT_COUNT ((volatile int32_t *)0x42adf5d0)       // [t] 960..1
#define RT_LEFT ((volatile int32_t *)0x42ade0e4)        // [t] time to its end, clock / 2
#define RT_TRIG(t) (0x42ac6b48u + 56 * (t))             // the trig event it repeats
#define TRIG_ON(t) (*(volatile int32_t *)RT_TRIG(t))
#define TRIG_STEP(t) (*(volatile uint8_t *)(RT_TRIG(t) + 29))   // spare: ours
#define NO_STEP 0xff                    // in there: a run-up of Negative Retrig, already placed
#define TRIG_RATE(t) (*(volatile int32_t *)(RT_TRIG(t) + 36))
#define TRIG_LEN(t) (*(volatile int32_t *)(RT_TRIG(t) + 40))
#define LENGTHS ((const int32_t *)0x401f88d0)           // [LEN] clock / 2, 0 is INF
#define CLOCK (*(volatile int32_t *)0x8000fe54)

#define SEQ_PATTERN (*(volatile int8_t *)0x405c8d04)
#define PATTERN(p) ((const uint8_t *)0x407dd8e3 + 85760 * (p))
#define SPEED_PULSES ((const int32_t *)0x401db6f8)
#define TRACK_BYTES 917
#define TRK_LENGTH 709
#define TRK_SPEED 711
#define PAT_LENGTH 85684
#define PAT_SWING 85688
#define PAT_SCALE 85689                 // 1: ADVANCED, each track its own length and speed
#define PAT_SPEED 85690
#define STEP_SWING 0x10

// The setting: 1 is off, so a project that has never seen this mod has it checked. It is
// the last of the 40 spare bits stock keeps with a GLOBAL slot. Used without a declared
// field: a declared one gives the build another project layout, and bg's other builds
// would then read every mod setting of the project as zero.
#define OFF_BIT ((unsigned)STORE_GLOBAL << 28 | 1u << 22 | 39)
#define GLOBAL_SLOT (*(volatile uint32_t *)0x413189af)

extern int efgh_shift(const unsigned char *data, int step, int track, unsigned flags);
extern char core_zero[];
extern void core_additem(void *menu, const void *const *row);
extern void retrig_swing_label(void);
extern void STOCK_VIEW_REDRAW(uint32_t view);
extern void STOCK_BITMAP_DRAW(void *canvas, const void *glyph, int x, int y, int mode);
#define CHECK_GLYPHS (*(const uint8_t *const *)0x419f0910)

static const uint8_t period[17] = { 0, 0, 0, 240, 192, 160, 120, 96, 80, 60, 48, 40, 30, 24, 20, 15, 12 };
static const uint16_t slow_period[3] = { 960, 480, 320 };

uint8_t retrig_swing_armed[16];         // [t] a trig has started a retrig (hooks.s)
uint32_t retrig_swing_any;              // some of them is set
static uint16_t ours;                   // the tracks whose next hit is ours
static uint8_t turn;                    // the track to look at first
static volatile uint8_t on = 1;

static struct {
    int32_t at;                         // the last hit's time
    int32_t shift;                      // how far swing has moved it
    int32_t left;                       // of LEN after it, clock / 2, on the straight grid
    int16_t tick;                       // its place on the straight grid: in the step
    uint8_t step;
} roll[TRACKS];

typedef struct {
    const uint8_t *data;
    int pulses, length;
} place_t;

static int find_place(int t, place_t *p)
{
    int n = SEQ_PATTERN, speed, length;
    const uint8_t *track;

    if (n < 0)
        return 0;
    p->data = PATTERN(n);
    track = p->data + TRACK_BYTES * t;
    if (p->data[PAT_SCALE] == 1) {
        speed = track[TRK_SPEED];
        length = track[TRK_LENGTH];
    } else {
        speed = p->data[PAT_SPEED];
        length = p->data[PAT_LENGTH];
    }
    if (speed > 6 || length < 1 || length > 64)
        return 0;
    p->pulses = SPEED_PULSES[speed];
    p->length = length;
    return 1;
}

// How far swing moves a step of the track, in clock units.
static int32_t step_shift(const place_t *p, int t, int step)
{
    volatile uint32_t groove = (uint32_t)efgh_shift, none = (uint32_t)core_zero;
    unsigned flags = ((const uint16_t *)(p->data + TRACK_BYTES * t))[step];
    int part;

    if (groove != none)
        part = efgh_shift(p->data, step, t, flags);
    else
        part = flags & STEP_SWING ? 12 * (int8_t)p->data[PAT_SWING] : 0;
    return part * p->pulses * STEP_UNIT;
}

// And a point some ticks into it: in proportion between the step and the next.
static int32_t shift_at(const place_t *p, int t, int step, int tick)
{
    int32_t a = step_shift(p, t, step), b;
    int ticks = p->pulses * PULSE_TICKS;

    if (!tick)
        return a;
    b = step_shift(p, t, step + 1 >= p->length ? 0 : step + 1) - a;
    return a + b / ticks * tick + b % ticks * tick / ticks;
}

// The hit after the last one.
static void next_hit(int t)
{
    int rate = TRIG_RATE(t), ticks, in_step, step = roll[t].step, tick;
    int32_t shift;
    place_t p;

    if (!on || rate < 0 || rate > 16 || !find_place(t, &p)) {
        ours &= ~(1u << t);             // stock runs the rest of it, evenly, from here
        return;
    }
    ticks = rate < 3 ? slow_period[rate] : period[rate];
    if (roll[t].left != NO_END) {
        roll[t].left -= ticks * (TICK / 2);
        if (roll[t].left <= 0) {
            ours &= ~(1u << t);
            RT_LEFT[t] = 1;             // LEN is over: stock ends it in the next block
            return;
        }
    }
    in_step = p.pulses * PULSE_TICKS;
    tick = roll[t].tick + ticks;
    while (tick >= in_step) {
        tick -= in_step;
        if (++step >= p.length)
            step = 0;
    }
    shift = shift_at(&p, t, step, tick);
    roll[t].at += ticks * TICK + shift - roll[t].shift;
    roll[t].shift = shift;
    roll[t].step = step;
    roll[t].tick = tick;
    RT_DEADLINE[t] = roll[t].at;
    RT_COUNT[t] = FIRES;
    if (roll[t].left != NO_END) {       // the end moves with the hit
        int32_t wait = (roll[t].at - CLOCK) >> 1;

        RT_LEFT[t] = (wait < 0 ? 0 : wait) + roll[t].left;
    }
    ours |= 1u << t;
}

// A trig has just played its first hit and started a retrig.
static void start(int t)
{
    int len = TRIG_LEN(t);
    int32_t length;
    place_t p;

    ours &= ~(1u << t);
    if (!on || RT_ACTIVE[t] || !TRIG_ON(t) || TRIG_STEP(t) == NO_STEP || len < 0 || len > 127 || !find_place(t, &p))
        return;
    length = LENGTHS[len];
    roll[t].step = TRIG_STEP(t) < p.length ? TRIG_STEP(t) : 0;
    roll[t].tick = 0;
    roll[t].at = RT_DEADLINE[t] - (961 - RT_COUNT[t]) * TICK;
    roll[t].left = length > 0 ? length : NO_END;
    roll[t].shift = shift_at(&p, t, roll[t].step, 0);
    next_hit(t);
}

static void __attribute__((noinline)) render(void)
{
    int i, t = turn, any = 0;

    for (i = 0; i < TRACKS; i++) {
        int now = t;

        if (++t == TRACKS)
            t = 0;
        if (retrig_swing_armed[now]) {
            if (any)
                return;                 // one a block; this one waits
            retrig_swing_armed[now] = 0;
            start(now);
            turn = t;
            any = 1;
        } else if (ours >> now & 1) {
            if (!TRIG_ON(now) || RT_ACTIVE[now])
                ours &= ~(1u << now);   // stopped, or a pad has it
            else if (RT_COUNT[now] != FIRES) {
                if (any)
                    return;
                next_hit(now);
                turn = t;
                any = 1;
            }
        }
    }
    if (!any)
        retrig_swing_any = 0;
}

void retrig_swing_render(void)
{
    if (retrig_swing_any | ours)
        render();
}

// ---------------------------------------------------------------- the setting

static void read_setting(void)
{
    uint32_t slot = GLOBAL_SLOT;

    on = slot > 3 || !core_store_get(OFF_BIT, 0, slot);
}

void retrig_swing_tick(void *ctrl)      // a GLOBAL slot can be picked at any time
{
    (void)ctrl;
    read_setting();
}

// The SEQUENCER CONFIG row, a checkbox as stock's. The label's text comes back as an
// integer, in d0, where hooks.s reads it.
uint32_t retrig_swing_text(void)
{
    // \x1f is an empty letter, so each one is a pixel. Spaces make the text run into the box.
    return (uint32_t)"QUANT\x1f\x1fRTRG\x1fTO\x1fSWING";
}

static void set(void **menu, int value)
{
    uint32_t slot = GLOBAL_SLOT;

    if (slot < 4)
        core_store_set(OFF_BIT, 0, slot, !value);
    on = value;
    STOCK_VIEW_REDRAW((uint32_t)*menu + 56);
}

static void pick(void **menu)
{
    set(menu, !on);
}

static void change(void **menu, int unused, int delta)
{
    (void)unused;
    if (delta)
        set(menu, delta > 0);
}

static void draw(void *function, int unused, void *canvas, int x, int y)
{
    (void)function;
    (void)unused;
    STOCK_BITMAP_DRAW(canvas, CHECK_GLYPHS + (on ? 28 : 0), x + 11, y, 0);
}

const void *const retrig_swing_row[4] = {
    (const void *)retrig_swing_label, (const void *)pick, (const void *)draw, (const void *)change,
};
