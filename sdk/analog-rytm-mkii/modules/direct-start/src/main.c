// SPDX-License-Identifier: GPL-3.0-or-later
// Improved DIRECT START for the Analog Rytm MKII: in stock's DIRECT START mode, a
// pattern picked on the beat or a little after it starts at once and on the grid,
// where stock waits for the next 16th.
//
// Stock's pattern select asks the sequencer for the restart with one call. This
// mod takes that call's place: it asks as stock does, then moves the restart up
// if the pick was early enough in the step. No key, no screen, nothing saved.

#include "ar2-1.74.h"

#define LATE 2                      // a pick in the first 1 / LATE of a step
                                    // counts for the step that just sounded

#define U8(at) (*(volatile unsigned char *)(at))
#define U32(at) (*(volatile unsigned *)(at))
#define ASK_CHANGE ((void (*)(int pattern, int restart))ASK_CHANGE_AT)
#define CLOCK_SOURCE ((int (*)(void))CLOCK_SOURCE_AT)

static volatile unsigned char catching;     // 1 the restart is asked for, 2 it is catching up
static volatile unsigned owed;              // sequencer time the new pattern is still behind
static volatile unsigned char quiet;        // pulses still to pass without a MIDI clock byte
static unsigned last;                       // SEQ_PULSE_LEFT as the last block found it
static unsigned clock_send;                 // stock's MIDI clock setting, while this holds it off

static inline unsigned mask_interrupts(void)
{
    unsigned short sr;
    __asm__ volatile("move.w %%sr,%0\n\tmove.w #0x2700,%%sr" : "=d"(sr) : : "memory");
    return sr;
}

static inline void restore_interrupts(unsigned sr)
{
    __asm__ volatile("move.w %0,%%sr" : : "d"((unsigned short)sr) : "memory");
}

static unsigned clock_setting(void)
{
    return SETTINGS + SETTINGS_BYTES * U32(SETTINGS_SLOT) + SETTINGS_CLOCK_SEND;
}

// DIRECT START. Stock restarts when its step counter next moves on, one pulse
// before that step sounds. A pick in the last pulse before a 16th sounds, or a
// moment after it, so waits nearly a whole step and lands a 16th late. Here a
// pick while the counter is in the first 1 / LATE of its step (from one pulse
// before the 16th sounds to two after, at speed 1x) restarts on the next pulse
// instead, and direct_start_block then runs the new pattern on by the pulses it
// started late: its first step sounds at once and its second where the next
// 16th was due. Picks later in a step stay stock's, which is on time for them.
static void start_now(void)
{
    unsigned sr = mask_interrupts();
    int pulses = U32(STEP_PULSES + 4 * *(volatile signed char *)(PATTERN_SPEED + PATTERN_BYTES * *(volatile signed char *)SEQ_PATTERN));
    int pulse = *(volatile signed char *)SEQ_PULSE, t, slot;

    if (catching < 2 && U32(SEQ_PLAYING) == 1 && (U32(START_ASKED) || (int)U32(START_IN) > 1)
        && pulse >= 0 && pulse * LATE < pulses && !CLOCK_SOURCE()) {
        U32(START_ASKED) = 0;
        U32(START_IN) = 1;                  // stock restarts on its next pulse
        if (!pulse)                         // the step under way has not sounded yet:
            for (t = 0; t < TRACKS; t++)    // take back what it queued, as stock does
                for (slot = 0; slot < QUEUE_SLOTS; slot++)  // at 0x4009bc4c
                    if (U32(QUEUE_TIMES + 4 * (QUEUE_SLOTS * t + slot)) >= U32(SEQ_NOW)) {
                        U32(QUEUE_EVENTS + QUEUE_TRACK_BYTES * t + QUEUE_EVENT_BYTES * slot) = 0;
                        U8(QUEUE_WAITING + t) &= ~(1 << slot);
                    }
        owed = PULSE_TIME * (pulse + 1);
        quiet = pulse + 1;
        last = U32(SEQ_PULSE_LEFT);
        catching = 1;
    }
    restore_interrupts(sr);
}

// Once an audio block, at its end. Nothing but a test while no restart is on.
// First it waits for stock's next pulse, which must be the restart: if anything
// else took the request meanwhile, this stands down and stock's timing holds.
// Then it catches up: the new pattern started `owed` of sequencer time after the
// step it answers. Each block that finds the sequencer waiting for its next
// quarter pulse gives it that pulse at once and takes what was left of the wait
// off `owed`, until the pattern is where it would be had it started on the step.
// Those pulses are not new time, so MIDI clock is held off for as many pulses
// as the restart came late: a machine that follows the clock sees no change.
// STOP in the middle changes nothing here: the clock runs on while stopped.
void direct_start_block(void)
{
    unsigned sr, left, pulse, began;

    if (!catching)
        return;
    sr = mask_interrupts();
    left = U32(SEQ_NEXT);
    if (left != SEQ_NEXT_WAITS) {
        pulse = U32(SEQ_PULSE_LEFT);
        began = pulse == PULSE_BEGUN && last != PULSE_BEGUN;
        last = pulse;
        if (catching == 1) {
            if (!began)
                goto out;
            if (U32(START_IN) || U32(SEQ_PLAYING) != 1) {
                catching = quiet = 0;       // not the restart this asked for
                goto out;
            }
            clock_send = U32(clock_setting());
            U32(clock_setting()) = 0;
            catching = 2;
        } else if (quiet && began && !--quiet)
            U32(clock_setting()) = clock_send;
        if (owed > left) {
            owed -= left;
            U32(SEQ_NOW) += left;
            U32(SEQ_NEXT) = 0;
        } else {
            U32(SEQ_NOW) += owed;
            U32(SEQ_NEXT) = left - owed;
            owed = 0;
            if (!quiet)
                catching = 0;
        }
    }
out:
    restore_interrupts(sr);
}

// Stock's pattern select picks a pattern, in stock's call's place: restart is 1 in
// DIRECT START and 0 in DIRECT JUMP, which goes on from the step it is on and so
// stays stock's. A pick while an earlier one still waits for its step does too.
void direct_start_pick(int pattern, int restart)
{
    unsigned asked = U32(START_ASKED) | U32(START_IN);

    ASK_CHANGE(pattern, restart);
    if (restart && !asked)
        start_now();
}
