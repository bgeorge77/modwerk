// SPDX-License-Identifier: GPL-3.0-or-later
// Negative Retrig: a held trig's RETRIG window. Knob D turned left past one hit makes LEN
// negative, turned back right it comes out again. Everything else works as before; RATE,
// VEL and the switch do the same on both sides. Runs in the UI task.

#include "negative.h"

typedef word_t (*track_data_t)(void *track);
#define TRACK_DATA(track) ((byte_t *)(*(track_data_t **)(track))[10](track))
#define SET_LEN ((void (*)(void *, int, int))0x400c0a02)
#define SET_RATE ((void (*)(void *, int, int))0x400c0978)   // stores up to 31, see build.json
// Stock returns pointers in d0: as integers, here.
#define EDITOR() ((byte_t *)((word_t (*)(void))0x401816f4)())
#define KIT_AND_PATTERN ((word_t (*)(void))0x4017fa0a)
#define ACTIVE_TRACK(at) ((void *)((word_t (*)(word_t))0x400af0e2)(at))
#define HELD_HIGH 344               // the editor's held steps, 32-63
#define HELD_LOW 348                // 0-31

#define KNOB_EVENT ((int (*)(void *, word_t *))0x400e3412)
enum { KNOB_ID = 3, KNOB_TURN };    // words of a knob event: which, and how far
#define KNOB_D 3
#define STOP 12                     // counts to turn on at one hit before LEN goes negative

#define WINDOW_DRAW ((void (*)(void *, void *))0x4007613c)
#define TEXT ((int (*)(void *, word_t, int, int, int, int, int, const char *, ...))0x4007154c)
#define INVERT ((void (*)(void *, int, int, int, int, int))0x40070726)
#define PICTURE ((void (*)(void *, word_t, int, int, int))0x400716e0)
#define FONT 0x4027aa28
#define SWITCH (*(const word_t *)0x419f175c)    // the off and on pictures, 28 bytes each
#define LEN_TEXT ((const char *const *)0x4027c698)

// The RATE settings, as divisions of a bar.
static const byte_t rates[17] = {1, 2, 3, 4, 5, 6, 8, 10, 12, 16, 20, 24, 32, 40, 48, 64, 80};

static int stop_turned;             // counts at the stop so far
static int stop_step = -1;

static int held(const byte_t *editor, int step)
{
    return (step < 32 ? *(const word_t *)(editor + HELD_LOW) >> step
                      : *(const word_t *)(editor + HELD_HIGH) >> (step - 32)) & 1;
}

static int first_held(const byte_t *editor)
{
    int step;

    for (step = 0; step < 64; step++)
        if (held(editor, step))
            return step;
    return -1;
}

static int is_voice(const byte_t *data)
{
    return ((word_t)data - PATTERNS) % PATTERN_SIZE < VOICES * TRACK_SIZE;
}

// A LEN setting in sixteenths of a step.
static int length(int len)
{
    int n = len + 2, octave = n / 16 - 1;

    return octave > 0 ? (16 + n % 16) << octave : n;
}

// No longer than one RATE. A bar is 256 sixteenths.
static int is_one_hit(int len, int rate)
{
    return length(len) * rates[rate] <= 256;
}

// The longest LEN for two hits.
static int two_hits(int rate)
{
    int len = 0;

    while (len < LONGEST && length(len + 1) * rates[rate] <= 512)
        len++;
    return len;
}

// Over stock's RATE setter where the window's knob E and UP and DOWN call it: a RATE stays
// on its side.
void negative_set_rate(void *track, int step, int rate)
{
    const byte_t *data = TRACK_DATA(track);
    int negative = data && step >= 0 && step < 64 && is_negative(data[STEP_RATE + step]);
    int least = negative ? NEGATIVE_FIRST : 0, most = negative ? NEGATIVE_LAST : 16;

    SET_RATE(track, step, rate < least ? least : rate > most ? most : rate);
}

// The window's knobs. Stock's handler, and Retrig LEN in Hits inside it, moves every held
// trig's LEN; for negative trigs it gets the real RATE and the turn the other way round.
int negative_knob(byte_t *window, word_t *event)
{
    byte_t *editor = EDITOR(), *data;
    byte_t before[64], after[64];
    word_t negative_low = 0, negative_high = 0;
    void *track;
    int step, turn, rate, result = 1, positives = 0, negatives = 0, first;

    first = editor ? first_held(editor) : -1;
    if (first < 0 || event[KNOB_ID] != KNOB_D || !(track = ACTIVE_TRACK(KIT_AND_PATTERN()))
        || !(data = TRACK_DATA(track)) || !is_voice(data))
        return KNOB_EVENT(window, event);
    turn = (int)event[KNOB_TURN];
    if (turn >= 0 || first != stop_step)
        stop_turned = 0;
    stop_step = first;

    for (step = 0; step < 64; step++) {
        if (!held(editor, step))
            continue;
        before[step] = data[STEP_LEN + step] & 127;
        if (is_negative(data[STEP_RATE + step])) {
            negatives++;
            if (step < 32)
                negative_low |= 1u << step;
            else
                negative_high |= 1u << (step - 32);
        } else {
            positives++;
        }
    }
#define IS_NEGATIVE(step) ((step) < 32 ? negative_low >> (step) & 1 : negative_high >> ((step) - 32) & 1)

    if (positives) {
        int flip = 0;

        if (turn < 0) {             // at the stop?
            for (step = 0; step < 64; step++)
                if (held(editor, step) && !IS_NEGATIVE(step) && data[STEP_RATE + step] < 17
                    && is_one_hit(before[step], data[STEP_RATE + step]))
                    flip = 1;
            stop_turned = flip ? stop_turned - turn : 0;
            flip = stop_turned >= STOP;
        }
        if (!flip)
            result = KNOB_EVENT(window, event);
        for (step = 0; step < 64; step++) {
            if (!held(editor, step))
                continue;
            if (IS_NEGATIVE(step)) {
                SET_LEN(track, step, before[step]);
            } else if (flip && data[STEP_RATE + step] < 17
                       && is_one_hit(before[step], data[STEP_RATE + step])) {
                rate = data[STEP_RATE + step];
                if (rate + NEGATIVE < NEGATIVE_FIRST)
                    rate = NEGATIVE_FIRST - NEGATIVE;
                SET_RATE(track, step, rate + NEGATIVE);
                SET_LEN(track, step, two_hits(rate));
            }
            after[step] = data[STEP_LEN + step] & 127;
        }
        if (flip)
            stop_turned = 0;
    }
    if (!negatives)
        return result;

    for (step = 0; step < 64; step++)
        if (held(editor, step) && IS_NEGATIVE(step))
            data[STEP_RATE + step] -= NEGATIVE;
    event[KNOB_TURN] = (word_t)-turn;
    result = KNOB_EVENT(window, event);
    event[KNOB_TURN] = (word_t)turn;
    for (step = 0; step < 64; step++) {
        int len;

        if (!held(editor, step))
            continue;
        if (!IS_NEGATIVE(step)) {
            SET_LEN(track, step, after[step]);
            continue;
        }
        rate = data[STEP_RATE + step];
        len = data[STEP_LEN + step] & 127;
        if (turn > 0 && is_one_hit(len, rate)) {
            SET_RATE(track, step, rate);    // out on the other side
        } else {
            data[STEP_RATE + step] = (byte_t)(rate + NEGATIVE);
            if (len > LONGEST)
                len = LONGEST;
        }
        SET_LEN(track, step, len);          // tells of both
    }
    return result;
}

// The same through the window's second base, 4 bytes in.
int negative_knob_thunk(byte_t *window, word_t *event)
{
    return negative_knob(window - 4, event);
}

static void letter(void *bitmap, int x, int y, const char *text)
{
    TEXT(bitmap, FONT, x + 1, y, 0, 0, 0, text);
    INVERT(bitmap, x, y - 1, x + 4, y + 5, -1);
}

// Over the window's drawing: stock's, with room for LEN's minus sign. y counts from the
// bottom of the screen.
void negative_draw(byte_t *window, void *bitmap)
{
    byte_t *editor = EDITOR();
    const byte_t *data;
    void *track;
    int step, rate, negative;

    WINDOW_DRAW(window, bitmap);
    step = editor ? first_held(editor) : -1;
    track = step < 0 ? 0 : ACTIVE_TRACK(KIT_AND_PATTERN());
    data = track ? TRACK_DATA(track) : 0;
    if (!data)
        return;
    rate = data[STEP_RATE + step];
    negative = is_negative(rate);
    if (negative)
        rate -= NEGATIVE;

    TEXT(bitmap, FONT, 22, 35, 0, 0, 0, "RETRIG");
    INVERT(bitmap, 21, 34, 46, 40, -1);
    PICTURE(bitmap, SWITCH + 28 * (word_t)(data[2 * step + 1] >> 1 & 1), 52, 33, 0);
    letter(bitmap, 70, 35, "D");
    TEXT(bitmap, FONT, 77, 35, 0, 0, 0, negative ? "LEN -%s" : "LEN %s",
         LEN_TEXT[data[STEP_LEN + step] & 127]);
    letter(bitmap, 21, 23, "E");
    TEXT(bitmap, FONT, 28, 23, 0, 0, 0, "RATE 1/%d", rates[rate < 17 ? rate : 16]);
    letter(bitmap, 70, 23, "H");
    TEXT(bitmap, FONT, 77, 23, 0, 0, 0, "VEL %d", (signed char)data[STEP_VEL + step]);
}
