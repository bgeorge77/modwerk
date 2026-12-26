// SPDX-License-Identifier: GPL-3.0-or-later
// Negative Retrig for the Analog Rytm MKII, OS 1.74: a trig's retrig can run up to the
// trig instead of away from it. This half plays it; window.c is the RETRIG window.
//
// Where it is kept: in the step's own retrig bytes. RATE 17..31 is negative (stock stops at
// 16 and saves five bits): the real RATE is 15 less. LEN and VEL are as on stock, mirrored:
// a hit k RATEs before the trig plays while that is shorter than LEN, and VEL is how much
// the level changes over LEN, going away from the trig.
//
// How it plays: the trig's own event stays where it is and loses its retrig. Stock builds
// each track's events one step ahead. After each of them this looks up to a bar further for
// a negative trig whose first hit falls into the next step's time, and puts one more event
// there: the coming trig's own sound and locks, with a stock retrig that ends at the trig.
// A trig's condition is decided once, for the run-up and the trig together.
//
// All of this runs in the interrupt that builds the sequencer's events.

#include "negative.h"

#define EVENT ((volatile word_t *)0x42ac1704)       // where the builder leaves an event
#define EVENT_OFFSET (*(volatile int *)0x42ac17ac)  // and its distance from the step's start
#define EVENTS(t, slot) ((volatile word_t *)(0x42ac5fb0 + 224 * (t) + 56 * (slot)))
#define EVENT_TIME(t, slot) (((volatile int *)0x8000fd50)[3 * (t) + (slot)])
#define EVENTS_USED(t) (((volatile byte_t *)0x800067a4)[t])
#define EVENT_WORDS 14
enum { E_VALID, E_VELOCITY, E_NOTE, E_FLAGS = 5, E_KIT = 7, E_RATE = 9, E_LEN, E_CURVE };
#define FLAG_NOTE 0x180                             // SYN or SMP: more than a lock trig
#define BUILD ((void (*)(int, int, int, int))0x4009aa28)

// The pattern picked next, or -1. After DIRECT START and DIRECT JUMP it keeps naming the
// pattern that now plays, until STOP: only another one is still to come.
#define PICKED (*(const volatile int *)0x412f5a03)
#define CLOCK (*(const volatile int *)0x8000fe54)   // the audio block's time
#define LOOPS ((volatile word_t *)0x4193c024)       // per track, for the A:B conditions
#define PRE_STATE ((volatile byte_t *)0x4193bff9)   // per track: the last condition failed
#define CONDITION ((int (*)(int, int, int, int))0x40099520)  // 0 plays
#define CHANCE ((int (*)(int))0x400994d8)           // 0 does not play
#define COND_PRE 24
#define COND_NOT_PRE 25

#define SPEED_PULSES ((const int *)0x401db6f8)
#define PULSE 900000                // the musical clock in a pulse, 24 to a quarter note
#define TICK 90000                  // and in a retrig tick, 960 to a whole note, 2 ms
#define LENGTHS ((const word_t *)0x401f88d0)        // LEN's time, half clock units
#define FINE 22500                  // LEN's smallest step is 15 of these, a tick 4
#define LOOK_AHEAD 17               // steps: the longest LEN and an early micro timing

#define LOUDEST 0x7f00              // velocity 127, 8.8
#define KNOWN 0x80                  // a condition decided ahead: this, the loop, the result

struct played {
    int time;
    int step;                       // -1: no more than a time
};

static struct {
    struct played last[3];          // the track's last notes, newest first
    int led;                        // the time of the last trig that got its run-up
    int pattern;
    byte_t has_led, count;
    byte_t known[64];
} tracks[VOICES];

static struct { int track, pattern, step; byte_t fresh, mode; } now;
enum { STOCK, AHEAD, DECIDED };     // now.mode, for the condition hooks

static const unsigned short periods[17] = {
    960, 480, 320, 240, 192, 160, 120, 96, 80, 60, 48, 40, 30, 24, 20, 15, 12
};

// The musical clock runs through its whole range every few minutes, so times are compared
// by their distance, never by size. Unsigned, for the compiler may assume int never wraps.
static int since(int time, int then)
{
    return (int)((word_t)time - (word_t)then);
}

static void forget(int t, int all)
{
    int i;

    for (i = 0; i < 64; i++)
        tracks[t].known[i] = 0;
    tracks[t].has_led = 0;
    for (i = 0; i < 3; i++)
        tracks[t].last[i].step = -1;
    if (all)
        tracks[t].count = 0;
}

// Before stock builds a step's event. Slot -1 is the first step at a start.
void negative_enter(int t, int pattern, int step, int slot)
{
    if (now.mode != STOCK)
        return;
    now.track = t;
    now.pattern = pattern;
    now.step = step;
    now.fresh = slot >= 0;
    if (slot < 0 && t < VOICES)
        forget(t, 1);
}

static byte_t tag(int t)
{
    return KNOWN | (LOOPS[t] & 31) << 1;
}

static byte_t *known_at(void)
{
    return now.track < VOICES && (word_t)now.step < 64 ? &tracks[now.track].known[now.step] : 0;
}

// In place of stock's check of a trig's condition, and of its chance below.
int negative_condition(int t, int step, int condition, int start)
{
    byte_t *known = known_at();
    int skip;

    if (now.mode == DECIDED)
        return 0;
    if (start || condition < 0 || !known)
        return CONDITION(t, step, condition, start);
    if (*known >> 1 == tag(t) >> 1) {
        skip = *known & 1;
        if (condition != COND_PRE && condition != COND_NOT_PRE)
            PRE_STATE[t] = (byte_t)skip;
        if (now.mode == STOCK)
            *known = 0;
        return skip;
    }
    skip = CONDITION(t, step, condition, start) != 0;
    *known = now.mode == AHEAD ? tag(t) | skip : 0;
    return skip;
}

int negative_chance(int percent)
{
    byte_t *known = known_at();
    int skip;

    if (now.mode == DECIDED)
        return 1;
    if (percent >= 100 || !known)
        return CHANCE(percent);
    if (*known >> 1 == tag(now.track) >> 1) {
        skip = *known & 1;
        if (now.mode == STOCK)
            *known = 0;
        return !skip;
    }
    skip = !CHANCE(percent);
    *known = now.mode == AHEAD ? tag(now.track) | skip : 0;
    return !skip;
}

// What a place in the track's running order holds: its flags with SYN and SMP filled in,
// or 0 if no note plays there. *rate and *len are the retrig's.
static int look(const byte_t *track, int step, int *rate, int *len)
{
    int count = (signed char)track[TRACK_ORDER_COUNT], from, flags, sounds;

    if (count > 0)
        step = track[TRACK_ORDER + step % count];
    if ((word_t)step > 63)
        return 0;
    from = step;
    if (track[TRACK_EUCLID] == 1) {
        from = (signed char)track[TRACK_EUCLID_STEPS + step];
        if (from < 0)
            return 0;
        flags = track[2 * from] << 8 | track[2 * from + 1] | 1;
    } else {
        flags = track[2 * from] << 8 | track[2 * from + 1];
        if (flags & 4 || !(flags & 1))
            return 0;
    }
    sounds = track[TRACK_SOUNDS] << 8 | track[TRACK_SOUNDS + 1];
    if (!(flags & 0x800))
        flags = (flags & ~0x80) | (sounds & 0x80);
    if (!(flags & 0x1000))
        flags = (flags & ~0x100) | (sounds & 0x100);
    *rate = track[STEP_RATE + from];
    *len = track[STEP_LEN + from] < LONGEST ? track[STEP_LEN + from] : LONGEST;
    return flags & FLAG_NOTE ? flags : 0;
}

static int track_length(const byte_t *pattern, const byte_t *track)
{
    int n = pattern[PATTERN_SCALE] == 1 ? track[TRACK_LENGTH] : pattern[PATTERN_LENGTH];

    return n < 1 || n > 64 ? 64 : n;
}

// Builds the trig at `step`, whose step starts at `start`, and places its run-up if that
// begins before `to`. Returns 0 if the trig's condition fails.
static int lead(int t, int pattern, int step, int start, int from, int to, int slot,
                const struct played *before, int step_time)
{
    volatile word_t *event = EVENT, *out;
    int time, period, len, length, velocity, curve, hits, first, end, i;

    event[E_VALID] = 0;
    now.step = step;
    BUILD(t, pattern, step, slot);
    if (!event[E_VALID])
        return 0;
    if (!is_negative((int)event[E_RATE]))
        return 1;
    time = start + EVENT_OFFSET;
    if (tracks[t].has_led && (word_t)since(time, tracks[t].led) + step_time / 2 < (word_t)step_time)
        return 1;                   // it has its run-up
    period = periods[event[E_RATE] - NEGATIVE];
    len = (int)event[E_LEN];
    if (len < 0 || len > LONGEST)
        len = LONGEST;
    length = (int)(LENGTHS[len] / (FINE / 2));
    velocity = (int)(event[E_VELOCITY] >> 16 & 0x7fff);     // 8.8
    curve = (signed char)event[E_CURVE];

    period *= 4;
    for (hits = (length - 1) / period; hits > 0; hits--) {
        first = time - hits * period * FINE;
        // After a restart a step is built late. Stock plays a late event at once, and a
        // retrig that is later than its LEN would never end.
        if (since(first, from) < 0 || since(first, CLOCK) < TICK
            || (before && since(first, before->time) <= 0 && since(before->time, time) < 0))
            continue;               // too late for this one, or the last trig is still on
        if (velocity + curve * hits * period / length * 256 >= 256)
            break;                  // the first that is not silent
    }
    if (hits <= 0 || since(first, to) >= 0)
        return 1;

    // The retrig ends half a RATE before the trig, or later when LEN has no such setting.
    end = hits * period - period / 2;
    for (i = 0; i < len && (int)(LENGTHS[i] / (FINE / 2)) < end; i++)
        ;
    len = i;
    i = (int)(LENGTHS[len] / (FINE / 2));
    if (velocity + curve * hits * period / length * 256 > LOUDEST) {
        // It can't start that loud: from full level straight down to the trig's.
        curve = (velocity - LOUDEST) / 256 * i / (hits * period);
        velocity = LOUDEST;
    } else {
        velocity += (curve * hits * period * 16 / length) * 16;
        curve = -curve * i;
        curve = (curve + (curve < 0 ? -length : length) / 2) / length;
    }

    out = EVENTS(t, slot);
    for (i = 0; i < EVENT_WORDS; i++)
        out[i] = event[i];
    // The velocity's lower half is the step's lock, or -1.
    out[E_VELOCITY] = (word_t)velocity << 16
        | ((event[E_VELOCITY] & 0xffff) == 0xffff ? 0xffff : (word_t)velocity);
    out[E_FLAGS] |= RETRIG;
    out[E_KIT] = (out[E_KIT] & 0xff00ffff) | 0xff0000;      // for retrig-swing: keep it even
    out[E_RATE] = event[E_RATE] - NEGATIVE;
    out[E_LEN] = (word_t)len;
    out[E_CURVE] = (word_t)curve;
    EVENT_TIME(t, slot) = first;
    EVENTS_USED(t) |= 1 << slot;
    tracks[t].led = time;
    tracks[t].has_led = 1;
    return 1;
}

static void look_ahead(int t, int slot, int time)
{
    const byte_t *pattern = (const byte_t *)PATTERNS + PATTERN_SIZE * now.pattern;
    const byte_t *track = pattern + TRACK_SIZE * t;
    int step = now.step, start = time - EVENT_OFFSET, length = track_length(pattern, track);
    int speed = pattern[PATTERN_SCALE] == 1 ? track[TRACK_SPEED] : pattern[PATTERN_SPEED];
    int step_time = SPEED_PULSES[speed < 7 ? speed : 2] * PULSE;
    int from = start - step_time / 12 * 11, to = from + step_time;
    int played, i, at, wrapped = 0, flags, rate = 0, len = 0, negative, used, free;
    const struct played *before;
    byte_t state = PRE_STATE[t];

    if (tracks[t].pattern != now.pattern) {
        tracks[t].pattern = now.pattern;
        forget(t, 0);
    }
    played = EVENTS_USED(t) >> slot & 1 && EVENTS(t, slot)[E_VALID] && EVENTS(t, slot)[E_FLAGS] & FLAG_NOTE;
    if (played) {
        tracks[t].last[2] = tracks[t].last[1];
        tracks[t].last[1] = tracks[t].last[0];
        tracks[t].last[0].time = time;
        tracks[t].last[0].step = step;
        if (tracks[t].count < 3)
            tracks[t].count++;
    }
    used = EVENTS_USED(t);
    free = !(used & 1) ? 0 : !(used & 2) ? 1 : 2;
    // Nor does a step that repeats by itself (a roll) lead up to anything.
    if (used >> free & 1 || track[TRACK_ORDER_COUNT] == 1)
        return;

    at = step ? step - 1 : length - 1;
    for (i = -1; i <= LOOK_AHEAD; i++) {
        flags = look(track, at, &rate, &len);
        negative = flags & RETRIG && is_negative(rate);
        if (i < 1) {
            // A step that is already built, late ones included: it has played or not.
            int n = i < 0 ? played : 0;
            int on = i < 0 ? tracks[t].count > n && tracks[t].last[n].step == at : played;

            before = tracks[t].count > n + 1 ? &tracks[t].last[n + 1] : 0;
            if (negative && on) {
                now.mode = DECIDED;
                lead(t, now.pattern, at, start + i * step_time, from, to, free, before, step_time);
                now.mode = STOCK;
                if (EVENTS_USED(t) != used)
                    break;
            }
            if (!i && on)
                break;
        } else if (flags) {
            int plays;

            // No trig comes more than a step early.
            if (!negative || since(start + (i - 1) * step_time - (int)(2 * LENGTHS[len]), to) >= 0)
                break;
            before = tracks[t].count ? &tracks[t].last[0] : 0;
            now.mode = AHEAD;
            LOOPS[t] += wrapped;
            plays = lead(t, now.pattern, at, start + i * step_time, from, to, free, before, step_time);
            LOOPS[t] -= wrapped;
            now.mode = STOCK;
            if (plays)
                break;
        }
        if (++at >= length) {
            at = 0;
            if (i >= 0) {
                if (PICKED >= 0 && PICKED != now.pattern)
                    break;          // another pattern comes first
                wrapped++;
            }
        }
    }
    PRE_STATE[t] = state;
}

// After stock has placed a track's event for the step: `time` is its place.
void negative_after(int t, int slot, int time)
{
    if (now.fresh && t == now.track && t < VOICES && now.pattern >= 0 && slot < 3)
        look_ahead(t, slot, time);
    now.fresh = 0;
}

__asm__(
    // Over the builder's first two instructions.
    ".text\n.even\n"
    ".globl negative_build_site\n"
    "negative_build_site:\n"
    "    move.l %sp@(16),%sp@-\n"
    "    move.l %sp@(16),%sp@-\n"
    "    move.l %sp@(16),%sp@-\n"
    "    move.l %sp@(16),%sp@-\n"
    "    jsr negative_enter\n"
    "    lea %sp@(16),%sp\n"
    "    lea %sp@(-88),%sp\n"
    "    move.l %sp@(96),%d0\n"
    "    jmp 0x4009aa30\n"

    // Over move.l a5,52(a4); bra to the builder's end. A negative trig plays plainly.
    ".globl negative_built_site\n"
    "negative_built_site:\n"
    "    move.l %a5,%a4@(52)\n"
    "    moveq #16,%d0\n"
    "    cmp.l %a4@(36),%d0\n"
    "    jbge 1f\n"
    "    bclr #1,%a4@(23)\n"
    "1:  jmp 0x4009b0aa\n"

    // Over clr.l of the builder's event, after the track's slots are sorted out.
    ".globl negative_after_site\n"
    "negative_after_site:\n"
    "    move.l %d6,%sp@-\n"
    "    move.l %d3,%sp@-\n"
    "    move.l %d2,%sp@-\n"
    "    jsr negative_after\n"
    "    lea %sp@(12),%sp\n"
    "    clr.l 0x42ac1704\n"
    "    rts\n"
);
