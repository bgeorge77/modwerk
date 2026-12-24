// SPDX-License-Identifier: GPL-3.0-or-later
// Default RETRIG Length for the Analog Rytm MKII, OS 1.74: a trig's retrig LEN starts
// as the track's LEN (TRIG page), or the trig's own LEN lock, in place of stock's 1/4.
//
// Stock gives every new trig LEN 1/4, RATE 1/16, VEL 0. That set of values is taken as
// "not set up yet", and the LEN is filled in when the trig's RETRIG window opens, so
// the window shows it, and again when retrig is switched on in the window. A retrig
// that is on, or that has any other value, is left alone.
// Runs in the UI task. Nothing is added to what is saved.

#define RETRIG 2                    // the step's flag word: retrig on
#define LEN_STOCK 46                // 1/4
#define RATE_STOCK 9                // 1/16
#define LEN_RT01 14                 // what this module's first two builds gave new trigs
#define RATE_RT01 12
#define STEP_LEN 256                // a track's data: LEN lock per step, 0xff none
#define STEP_RETRIG_LEN 384
#define STEP_RETRIG_RATE 448
#define STEP_RETRIG_VEL 512
#define TRACK_LEN 706               // the TRIG page's LEN
#define HELD_HIGH 344               // the editor's held steps, 32-63
#define HELD_LOW 348                // 0-31

typedef unsigned (*track_data_t)(void *track);
#define SET_FLAGS ((void (*)(void *track, int step, int flags, int on))0x400c2482)
#define SET_RETRIG_LEN ((void (*)(void *track, int step, int len))0x400c0a02)
#define SET_RETRIG_RATE ((void (*)(void *track, int step, int rate))0x400c0978)
#define MARK_HELD ((void (*)(void *editor))0x40036238)
#define KIT_AND_PATTERN ((unsigned (*)(void))0x4017fa0a)
#define ACTIVE_TRACK ((unsigned (*)(unsigned))0x400af0e2)
#define TRACK_DATA(track) ((*(track_data_t **)(track))[10](track))

static void fill_in(void *track, int step)
{
    const unsigned char *d = (const unsigned char *)TRACK_DATA(track);
    int len, rate;

    if (!d || step < 0 || step > 63 || (d[2 * step + 1] & RETRIG) || d[STEP_RETRIG_VEL + step])
        return;
    len = d[STEP_RETRIG_LEN + step];
    rate = d[STEP_RETRIG_RATE + step];
    if (!(len == LEN_STOCK && rate == RATE_STOCK) && !(len == LEN_RT01 && rate == RATE_RT01))
        return;
    len = d[STEP_LEN + step];
    if (len > 127)
        len = d[TRACK_LEN];
    SET_RETRIG_LEN(track, step, len);
    SET_RETRIG_RATE(track, step, RATE_STOCK);
}

// Over stock's flag setter where the window switches retrig on.
void retrig_length_flag(void *track, int step, int flags, int on)
{
    if (flags == RETRIG && (on & 0xff))
        fill_in(track, step);
    SET_FLAGS(track, step, flags, on);
}

// Over stock's call just before a held trig's RETRIG window opens.
void retrig_length_open(unsigned char *editor)
{
    void *track = (void *)ACTIVE_TRACK(KIT_AND_PATTERN());
    unsigned low = *(unsigned *)(editor + HELD_LOW), high = *(unsigned *)(editor + HELD_HIGH);
    int step;

    for (step = 0; track && step < 64; step++)
        if ((step < 32 ? low >> step : high >> (step - 32)) & 1)
            fill_in(track, step);
    MARK_HELD(editor);
}
