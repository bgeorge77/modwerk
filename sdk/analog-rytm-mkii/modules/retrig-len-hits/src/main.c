// SPDX-License-Identifier: GPL-3.0-or-later
// Retrig LEN in Hits for the Analog Rytm MKII, OS 1.74: with a trig held and its RETRIG
// window up, knob D moves LEN by whole hits of the trig's own RATE. Pushed and turned,
// it moves in stock's fine steps (stock's own push only made it eight times faster).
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

// The RATE settings, as divisions of a bar.
static const unsigned char rates[17] = {1, 2, 3, 4, 5, 6, 8, 10, 12, 16, 20, 24, 32, 40, 48, 64, 80};
// This turn of the knob: whole hits to go, or 0 for a fine turn.
static int hits;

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
