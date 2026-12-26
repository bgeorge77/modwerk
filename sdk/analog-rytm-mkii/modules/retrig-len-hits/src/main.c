// SPDX-License-Identifier: GPL-3.0-or-later
// Retrig LEN in Hits for the Analog Rytm MKII, OS 1.74: with a trig held and its RETRIG
// window up, knob D moves LEN by whole hits of the trig's own RATE. Pushed and turned,
// it moves in stock's fine steps (stock's own push only made it eight times faster).
// LEFT and RIGHT do what a click of knob D does. Stock's window left them to the view
// below, which put MICRO TIMING on top; that still opens with the window down.
//
// LEN has fixed settings, so a whole number of hits is the longest setting that still
// plays that many. RATE is never changed. Runs in the UI task; nothing is saved.

#define STEP_RETRIG_LEN 384         // a track's data, per step
#define STEP_RETRIG_RATE 448
#define LEN_LONGEST 126             // 128 steps
#define LEN_INF 127
#define PUSH_FACTOR 8               // stock multiplies a pushed knob's counts by this
#define RATE_TURN ((const void *)0x417e3790)    // how fast stock's RATE knob turns

typedef unsigned (*track_data_t)(void *track);
#define TRACK_DATA(track) ((*(track_data_t **)(track))[10](track))
#define SET_RETRIG_LEN ((void (*)(void *track, int step, int len))0x400c0a02)
#define KNOB_STEPS ((int (*)(void *knobs, int knob, int counts, const void *turn, int pushed))0x4006f1fa)

#define KEY_ID ((int (*)(void *event))0x40071efc)
#define FUNC_FLAG ((unsigned char (*)(void *event))0x40071f90)
#define VIEW_KEY ((int (*)(void *view, void *event))0x4007843a)
#define EDITOR ((unsigned (*)(void))0x401816f4)
#define TRIG_HELD ((unsigned char (*)(unsigned editor))0x400367c6)
#define KEY_LEFT 0x40
#define KEY_RIGHT 0x41
#define EVENT_FLAGS 4               // words of a key event; of a knob event, how far
#define PRESSED 1
#define REPEATED 8
#define EVENT_KNOB 3
#define EVENT_WORDS 6
#define KNOB_LEN 3
#define WINDOW_KNOB 18              // the window's vtable: its knob handler
// A press goes as far as Negative Retrig wants knob D turned on at one hit (12 counts)
// to go below it. A key kept down gets there slower.
#define PRESS_TURN 12
#define REPEAT_TURN 3

// The RATE settings, as divisions of a bar.
static const unsigned char rates[17] = {1, 2, 3, 4, 5, 6, 8, 10, 12, 16, 20, 24, 32, 40, 48, 64, 80};
// This turn of the knob: whole hits to go, or 0 for a fine turn.
static int hits;
static int by_key;                  // the turn is a key's
static int taken;                   // the arrow key whose release is ours too

// A LEN setting in sixteenths of a step.
static int length(int len)
{
    int n = len + 2, octave = n / 16 - 1;

    return octave > 0 ? (16 + n % 16) << octave : n;
}

// Is this the longest LEN for some whole number of hits? A bar is 256 sixteenths.
static int is_whole(int len, int rate)
{
    if (len >= LEN_LONGEST)
        return 1;
    return ((length(len) * rate + 255) & ~255) < length(len + 1) * rate;
}

// Over stock's knob reading for LEN: returns the steps to move by.
int retrig_len_turn(void *knobs, int knob, int counts, const void *turn, int pushed)
{
    int steps;

    if (by_key) {
        hits = counts < 0 ? -1 : 1;
        return hits;
    }
    if (pushed & 0xff) {
        hits = 0;
        return KNOB_STEPS(knobs, knob, counts / PUSH_FACTOR, turn, 0);
    }
    steps = KNOB_STEPS(knobs, knob, counts, RATE_TURN, 0);
    hits = steps;
    return steps;
}

// Over stock's setter in the same place, once for every held trig.
void retrig_len_set(void *track, int step, int len)
{
    const unsigned char *d = (const unsigned char *)TRACK_DATA(track);
    int n = hits, rate, to;

    if (n && d && step >= 0 && step < 64 && d[STEP_RETRIG_RATE + step] < sizeof rates) {
        rate = rates[d[STEP_RETRIG_RATE + step]];
        len = d[STEP_RETRIG_LEN + step] & 127;
        for (; n > 0 && len < LEN_INF; n--)
            do
                len++;
            while (!is_whole(len, rate));
        for (; n < 0; n++) {
            for (to = len - 1; to >= 0 && !is_whole(to, rate); to--)
                ;
            if (to < 0)
                break;              // one hit is the least
            len = to;
        }
    }
    SET_RETRIG_LEN(track, step, len);
}

// Over the call that hands the window's unused keys on.
int retrig_len_key(void *window, unsigned *event)
{
    unsigned turn[EVENT_WORDS], flags = event[EVENT_FLAGS];
    int key = KEY_ID(event), far, i;

    if (key != KEY_LEFT && key != KEY_RIGHT)
        return VIEW_KEY(window, event);
    if (!(flags & PRESSED)) {
        if (key != taken)
            return VIEW_KEY(window, event);
        taken = 0;
        return 1;
    }
    if (FUNC_FLAG(event) || !TRIG_HELD(EDITOR()))
        return VIEW_KEY(window, event);
    taken = key;
    far = flags & REPEATED ? REPEAT_TURN : PRESS_TURN;
    for (i = 0; i < EVENT_WORDS; i++)
        turn[i] = 0;
    turn[EVENT_KNOB] = KNOB_LEN;
    turn[EVENT_FLAGS] = (unsigned)(key == KEY_LEFT ? -far : far);
    by_key = 1;
    (*(int (***)(void *, unsigned *))window)[WINDOW_KNOB](window, turn);
    by_key = 0;
    return 1;
}
