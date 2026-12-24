// SPDX-License-Identifier: GPL-3.0-or-later
// Default RETRIG Length for the Analog Rytm MKII, OS 1.74: when a trig's retrig is
// switched on, its LEN starts as the trig's own LEN, one step at the least.
//
// Stock's step reset, 0x400c0b18, gives every new trig LEN 1/4 and RATE 1/16. Two
// constant patches in build.json make that 1/16 and 1/32. The two places in the trig's
// RETRIG window that switch retrig on (knob A; UP or DOWN) call retrig_length_flag in
// place of stock's flag setter, so the LEN is read at that moment: the trig's own LEN
// if it is locked, else the track's from the TRIG page.
//
// Only a retrig that still holds a new trig's values is given a LEN, stock's own
// (patterns made without this module) or ours. One you have set up is left alone.
// Runs in the UI task. Nothing is added to what is saved.

#define RETRIG 2                    // the step's flag word: retrig on
#define LEN_STEP 14                 // LEN 1/16
#define LEN_STOCK 46                // 1/4
#define RATE_NEW 12                 // 1/32
#define RATE_STOCK 9                // 1/16
#define STEP_LEN 256                // a track's data: LEN lock per step, 0xff none
#define STEP_RETRIG_LEN 384
#define STEP_RETRIG_RATE 448
#define STEP_RETRIG_VEL 512
#define TRACK_LEN 706               // the TRIG page's LEN

typedef unsigned (*track_data_t)(void *track);
#define SET_FLAGS ((void (*)(void *track, int step, int flags, int on))0x400c2482)
#define SET_RETRIG_LEN ((void (*)(void *track, int step, int len))0x400c0a02)
#define SET_RETRIG_RATE ((void (*)(void *track, int step, int rate))0x400c0978)
#define TRACK_DATA(track) ((*(track_data_t **)(track))[10](track))

void retrig_length_flag(void *track, int step, int flags, int on)
{
    const unsigned char *d = (const unsigned char *)TRACK_DATA(track);

    if (d && step >= 0 && step < 64 && flags == RETRIG && (on & 0xff) && !(d[2 * step + 1] & RETRIG)) {
        int len = d[STEP_RETRIG_LEN + step], rate = d[STEP_RETRIG_RATE + step];

        if (!d[STEP_RETRIG_VEL + step] && ((len == LEN_STEP && rate == RATE_NEW)
            || (len == LEN_STOCK && rate == RATE_STOCK))) {
            len = d[STEP_LEN + step];
            if (len > 127)
                len = d[TRACK_LEN];
            SET_RETRIG_LEN(track, step, len < LEN_STEP ? LEN_STEP : len);
            SET_RETRIG_RATE(track, step, RATE_NEW);
        }
    }
    SET_FLAGS(track, step, flags, on);
}
