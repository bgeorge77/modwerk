// SPDX-License-Identifier: GPL-3.0-or-later
// Improved DIRECT START for the Analog Rytm MKII: in stock's DIRECT START mode, a
// pattern picked on the beat or a little after it starts at once and on the grid,
// where stock waits for the next 16th.
//
// Stock's pattern select asks the sequencer for the restart with one call. This
// mod takes that call's place: it asks as stock does, then moves the restart up
// if the pick was early enough in the step. While FUNC and the pick's TRIG
// key are both held, whichever went down first, the pattern restarts on every
// step. Nothing saved.

#include "ar2-1.74.h"

#define LATE 2                      // a pick in the first 1 / LATE of a step
                                    // counts for the step that just sounded

#define U8(at) (*(volatile unsigned char *)(at))
#define U32(at) (*(volatile unsigned *)(at))
#define ASK_CHANGE ((void (*)(int pattern, int restart))ASK_CHANGE_AT)
#define CLOCK_SOURCE ((int (*)(void))CLOCK_SOURCE_AT)
#define IS_KEY_HELD ((unsigned (*)(int key))IS_KEY_HELD_AT)
#define PATTERN_MODE ((int (*)(unsigned settings))PATTERN_MODE_AT)

__attribute__((used)) volatile struct {     // any of these: direct_start_work has something to do
    unsigned char catching;                 // 1 the restart is asked for, 2 it is catching up
    unsigned char repeating;                // FUNC and the pick's TRIG key are held
    unsigned char armed;                    // the last pick's TRIG key is still down: FUNC repeats it
    unsigned char none;
} direct_start_on __attribute__((aligned(4)));
#define catching direct_start_on.catching
#define repeating direct_start_on.repeating
#define armed direct_start_on.armed
static volatile unsigned owed;              // sequencer time the new pattern is still behind
static volatile unsigned char quiet;        // pulses still to pass without a MIDI clock byte
static unsigned last;                       // SEQ_PULSE_LEFT as the last block found it
static unsigned clock_send;                 // stock's MIDI clock setting, while this holds it off
static volatile unsigned char asked_again;  // the restart stock waits with is the repeat's
static int repeated;                        // the pattern that repeats
static int armed_pattern;
static unsigned armed_view;                 // the view that picked, for the banner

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
// instead, and direct_start_work then runs the new pattern on by the pulses it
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

// The TRIG key a pattern is picked with, in any bank.
static int trig_held(int pattern)
{
    return IS_KEY_HELD(pattern & (TRIG_KEYS - 1)) != 0;
}

static int restart_waits(void)
{
    return U32(START_ASKED) || (int)U32(START_IN) > 0;
}

// The repeat ends, and with it a restart that waits, if it is the repeat's own
// and not a pick from elsewhere: the pattern runs on from the step it is on.
static void stop_repeating(void)
{
    if (asked_again && restart_waits() && (int)U32(START_PATTERN) == repeated)
        U32(START_ASKED) = U32(START_IN) = 0;
    repeating = asked_again = 0;
}

// FUNC and TRIG are held: whenever no restart waits, ask stock for the next one, which it
// makes when its step counter moves on. So the pattern's first step sounds on
// every step, on stock's own grid.
static void repeat(void)
{
    unsigned sr = mask_interrupts();

    if (U32(SEQ_PLAYING) != 1 || !IS_KEY_HELD(KEY_FUNC) || !trig_held(repeated))
        stop_repeating();
    else if (!catching && !restart_waits()) {
        if (*(volatile signed char *)SEQ_PATTERN != repeated)
            repeating = asked_again = 0;    // something else changed the pattern
        else {
            U32(START_PATTERN) = repeated;
            U32(START_RESTARTS) = 1;
            U32(START_ASKED) = 1;
            asked_again = 1;
        }
    }
    restore_interrupts(sr);
}

// Once an audio block, at its end, while a restart is on (direct_start_block).
// First it waits for stock's next pulse, which must be the restart: if anything
// else took the request meanwhile, this stands down and stock's timing holds.
// Then it catches up: the new pattern started `owed` of sequencer time after the
// step it answers. Each block that finds the sequencer waiting for its next
// quarter pulse gives it that pulse at once and takes what was left of the wait
// off `owed`, until the pattern is where it would be had it started on the step.
// Those pulses are not new time, so MIDI clock is held off for as many pulses
// as the restart came late: a machine that follows the clock sees no change.
// STOP in the middle changes nothing here: the clock runs on while stopped.
__attribute__((used)) void direct_start_work(void)
{
    unsigned sr, left, pulse, began;

    if (repeating)
        repeat();
    if (armed && !trig_held(armed_pattern))
        armed = 0;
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

// The audio block's way past this module when it has nothing to do: one line of the instruction
// cache, which every block fetches again.
__asm__(
    "\t.text\n"
    "\t.balign 16\n"
    "\t.globl direct_start_block\n"
    "direct_start_block:\n"
    "\ttst.l direct_start_on\n"
    "\tbne.s 1f\n"
    "\trts\n"
    "1:\tjmp direct_start_work\n");

// Stock's short message, as for a pattern mode.
static void banner(unsigned view, const char *text)
{
    struct { unsigned object, count; } made = { 0, 0 };
    unsigned scratch = 0;

    MAKE_MESSAGE(&made.count, 0, 0, &scratch, text);
    if (!made.count)
        return;
    made.object = SHARED_OBJECT(&made.count, MESSAGE_KIND);
    SHOW_MESSAGE(view, &made, 0);
    SHARED_DROP(&made.count);
}

static void start_repeating(unsigned view, int pattern, int quietly)
{
    repeated = pattern;
    repeating = 1;
    if (!quietly)
        banner(view, "REPEAT STEP 1");
}

// Stock's pattern select picks a pattern, in stock's call's place: restart is 1 in
// DIRECT START and 0 in DIRECT JUMP, which goes on from the step it is on and so
// stays stock's. A pick while an earlier one still waits for its step does too,
// but not one while the repeat's own restart waits: that one gives way.
// The site keeps its view in a2, which direct_start_pick hands on.
__attribute__((used)) static void picked(unsigned view, int pattern, int restart)
{
    unsigned sr = mask_interrupts(), was = repeating, asked;

    stop_repeating();
    armed = 0;
    restore_interrupts(sr);
    asked = U32(START_ASKED) | U32(START_IN);
    ASK_CHANGE(pattern, restart);
    if (!restart)
        return;
    if (!asked)
        start_now();
    if (U32(SEQ_PLAYING) != 1 || !trig_held(pattern))
        return;
    armed_pattern = pattern;
    armed_view = view;
    armed = 1;
    if (IS_KEY_HELD(KEY_FUNC))
        start_repeating(view, pattern, was);
}

__asm__(
    "\t.text\n"
    "\t.globl direct_start_pick\n"
    "direct_start_pick:\n"
    "\tmove.l 8(%sp),-(%sp)\n"         // restart
    "\tmove.l 8(%sp),-(%sp)\n"         // pattern
    "\tmove.l %a2,-(%sp)\n"            // PatternSelectionView
    "\tjsr picked\n"
    "\tlea 12(%sp),%sp\n"
    "\trts\n");

// For Bank Lock, which keeps FUNC + TRIG from pattern select while it is locked:
// 1 if such a press repeats a pattern here.
int direct_start_repeats(unsigned view)
{
    return PATTERN_MODE(U32(view + VIEW_SETTINGS)) == MODE_DIRECT_START;
}

// FUNC pressed while the pick's TRIG key is still down repeats too, from the next
// step on. A second TRIG key while one is down is no longer a pick (stock's chains,
// or a catch loop where Page, Roll, Catch Looping is installed): the repeat makes way.
int direct_start_key(void *brain, void *event)
{
    unsigned key = U32((unsigned)event + EVENT_KEY), other, sr;

    (void)brain;
    if (!(repeating || armed) || (U32((unsigned)event + EVENT_FLAGS) & (DOWN | REPEAT)) != DOWN)
        return 0;
    if (key == KEY_FUNC) {
        if (armed && !repeating && U32(SEQ_PLAYING) == 1 && trig_held(armed_pattern))
            start_repeating(armed_view, armed_pattern, 0);
        return 0;
    }
    if (key >= TRIG_KEYS)
        return 0;
    for (other = 0; other < TRIG_KEYS; other++)
        if (other != key && IS_KEY_HELD(other)) {
            sr = mask_interrupts();
            stop_repeating();
            armed = 0;
            restore_interrupts(sr);
            break;
        }
    return 0;
}
