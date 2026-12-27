// SPDX-License-Identifier: GPL-3.0-or-later
// The pattern at 1/2, 3/4, 1 or 3/2 of its speed, for TRIG 9 to 12 under PAGE.
//
// Stock has one clock for the beat and for the sequencer. The audio block counts it down and
// at each quarter of a pulse (24 to a quarter note) forces the beat's interrupt, for
// MIDI clock and sync out, which forces the sequencer's. At another speed the block counts
// two: the beat's, at the BPM, and the sequencer's, faster or slower, each forcing its
// own interrupt. The sequencer, and the audio engine where it plays the sequencer's
// events, retrigs and note lengths, read only theirs, so SCALE, swing, micro timing,
// conditions, rolls, live recording and pattern changes all hold as they are. The BPM, LFOs,
// delay and the clock sent out do not change.
//
// At the pattern's own speed all of this is stock's.

#include "ar2-1.74.h"
#include "speed.h"

#define QUARTER (PULSE / 4)

volatile int speed_wanted = SPEED_OWN;
int speed_now = SPEED_OWN;
volatile int speed_beat;
int speed_tempo;                    // TEMPO_AT for the sequencer's events

// After a change stock's way goes on until its countdown is set again, and after PLAY
// until the first pulse is done.
#define SPLIT 0                     // the two clocks run
#define SPLIT_NEXT 1
#define SPLIT_AFTER_PULSE 2
static volatile int waiting;
static volatile int due;            // a pulse of the sequencer's, or a quarter
static volatile int beat_due;       // the beat has moved on: TRIG 11 may land
static int midi;                    // the source is MIDI clock in: whole pulses, when they come
static int beat_left;               // of the beat's quarter; with MIDI clock the whole pulse
static int beat_whole;              // quarters until a whole one, 0 if it is the next
static volatile int beat_is_whole;  // the quarter that has just begun
static volatile int jumped;         // MIDI clock came before its time
static int left;                    // with MIDI clock: until the sequencer's next pulse
static int rest;

static void force(unsigned bit) { U32(FORCE_INTERRUPT_AT) |= bit; }

static int source(void) { return ((int (*)(void))SYNC_SOURCE_AT)(); }

// What of the beat's clock is the sequencer's.
static int scaled(int passed)
{
    int quarters = passed * speed_now + rest;
    rest = quarters & 3;
    return quarters >> 2;
}

// The two clocks begin where stock's one is.
static void split(int from_midi)
{
    left = U32(CLOCK_AT) - U32(AUDIO_CLOCK_AT);
    if (left < 1 || left > PULSE)
        left = PULSE;
    if (from_midi) {
        beat_left = left;
    } else {
        beat_left = U32(COUNTDOWN_AT);
        beat_whole = (int)U32(PULSE_LEFT_AT) / QUARTER;
    }
    midi = from_midi;
    jumped = 0;
    rest = 0;
}

// The end of each audio block, in place of stock's clock. 0 to have stock do it.
int speed_clock(void)
{
    int tempo = U32(TEMPO_AT), passed = 2 * tempo, from_midi, count;
    speed_tempo = tempo;
    if (speed_now == SPEED_OWN || waiting == SPLIT_AFTER_PULSE)
        return 0;
    from_midi = source() == SYNC_SOURCE_MIDI;
    if (waiting) {
        if (due || (!from_midi && (int)U32(COUNTDOWN_AT) > QUARTER))
            return 0;               // the pulse is still being done
        split(from_midi);
        waiting = SPLIT;
    } else if (from_midi != midi) {
        if (!from_midi) {           // whole pulses until now
            U32(COUNTDOWN_AT) = left;
            U32(PULSE_LEFT_AT) = U32(QUARTER_LEFT_AT) = 0;
        }
        split(from_midi);
    }
    speed_tempo = tempo * speed_now >> 2;
    if (midi) {                     // stock's clock waits for a late pulse, and jumps to an early one
        count = beat_left - passed < passed ? beat_left - passed : passed;
        if (count < 0)
            count = 0;
        beat_left -= count;
        count = scaled(count + jumped);
        jumped = 0;
        left -= count;
        if (left <= 0 && !due) {
            left += PULSE;
            due = 1;
            force(FORCE_SEQUENCER);
        }
        U32(AUDIO_CLOCK_AT) = U32(CLOCK_AT) + (due ? PULSE : 0) - left;
        return 1;
    }
    if (source() && ((int (*)(void))SYNC_FOLLOWS_AT)() == SYNC_FOLLOWS)
        passed = ((int (*)(void))FOLLOWED_AT)();
    count = scaled(passed);
    U32(AUDIO_CLOCK_AT) += count;
    count = U32(COUNTDOWN_AT) - count;
    if (count <= 0) {
        U32(COUNT_REST_AT) = count;
        count = COUNT_STOPPED;
        due = 1;
        force(FORCE_SEQUENCER);
    }
    U32(COUNTDOWN_AT) = count;
    beat_left -= passed;
    if (beat_left <= 0) {
        beat_left += QUARTER;
        beat_is_whole = !beat_whole;
        beat_whole = beat_whole ? beat_whole - 1 : 3;
        force(FORCE_BEAT);
    }
    return 1;
}

// The beat's interrupt: 0 if a whole pulse begins. It forces the sequencer's in any case.
int speed_whole_beat(void)
{
    if (speed_now == SPEED_OWN || waiting)
        return U32(PULSE_LEFT_AT);
    if (midi) {
        unsigned sr = mask_interrupts();
        jumped += beat_left;
        beat_left = PULSE;
        restore_interrupts(sr);
    } else if (!beat_is_whole) {
        return 1;
    }
    speed_beat++;
    beat_due = 1;
    return 0;
}

int speed_quarter_beat(void)
{
    return speed_now == SPEED_OWN || waiting ? U32(QUARTER_LEFT_AT) : 0;
}

// PLAY sets the countdown: both clocks begin there.
void speed_play(int countdown)
{
    U32(COUNTDOWN_AT) = countdown;
    speed_beat = 0;
    due = beat_due = 0;
    waiting = SPLIT_AFTER_PULSE;
    roll_repeat_began();
}

// TRIG 11 lands on a pulse of the beat, which stock's one clock goes on from.
static int land(void)
{
    unsigned sr = mask_interrupts();
    int over = midi ? 0 : beat_left - QUARTER;      // since the pulse began, below 0
    unsigned now = U32(AUDIO_CLOCK_AT) + over;
    restore_interrupts(sr);
    if (U32(PLAYING_AT) == 1 && !roll_repeat_home(now))
        return 0;
    sr = mask_interrupts();
    U32(CLOCK_AT) = now;
    U32(PULSE_LEFT_AT) = U32(QUARTER_LEFT_AT) = 0;
    // stock adds what has passed since the countdown stopped to the next quarter
    U32(COUNTDOWN_AT) = COUNT_STOPPED;
    U32(COUNT_REST_AT) = midi ? 0 : beat_left - QUARTER;
    speed_now = SPEED_OWN;
    due = 0;
    restore_interrupts(sr);
    return 1;
}

// The sequencer's interrupt: 0 if it was only the beat's.
int speed_pulse(void)
{
    int whole = !U32(PULSE_LEFT_AT), step;
    if (speed_now != SPEED_OWN && !waiting) {
        int landing = beat_due;
        beat_due = 0;
        if (landing && speed_wanted == SPEED_OWN && land())
            return 1;
        if (!due)
            return 0;
        due = 0;
    } else {
        speed_beat += whole;
        beat_due = 0;
        if (waiting)
            waiting = SPLIT_NEXT;
    }
    // Another speed counts from where the pattern's next step begins.
    step = U32(PLAYING_AT) != 1 || !U8(MASTER_PULSE_AT);
    if (whole && step && speed_wanted != speed_now && speed_wanted != SPEED_OWN) {
        if (speed_now == SPEED_OWN)
            waiting = SPLIT_NEXT;
        speed_now = speed_wanted;
    }
    return 1;
}
