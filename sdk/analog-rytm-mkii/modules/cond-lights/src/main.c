// SPDX-License-Identifier: GPL-3.0-or-later
// Improved GRID REC Indicators for the Analog Rytm MKII: in GRID RECORDING, a trig with a
// trig condition lights amber instead of red, and one with its retrig on lights a
// deep magenta red. With both, the condition's amber wins.
//
// Stock's view gives each TRIG key a hue and a level, and lights it with palette
// entry 16 * hue + level. Its seven hues fill entries 0 to 0x6f, and it uses 0x70,
// 0x71 and 0x74 to 0x7f for black and the pads. 0x72 and 0x73 are free and hold
// ours. Lock trigs (yellow) and Euclidean pulses (purple) keep stock's hue.
//
// Runs in the UI task when the grid's lights are redrawn. Nothing is saved.

#include "ar2-1.74.h"

#define COND_NONE 0xff
#define HUE_TRIG 0
#define RETRIG_ON 2                 // step word: its retrig is on
#define OURS 0x72                   // the first of our entries: hue 6, level 0x12
#define OUR_LEVEL 0x12

typedef unsigned (*step_test_t)(void *track, int step);
typedef unsigned (*step_flag_t)(void *track, int step, int mask);
typedef void (*set_palette_t)(int entry, int red, int green, int blue);
typedef int (*led_theme_t)(void);
#define STEP_COND ((step_test_t)STEP_COND_AT)
#define STEP_FLAG ((step_flag_t)STEP_FLAG_AT)
#define SET_PALETTE ((set_palette_t)SET_PALETTE_AT)
#define LED_THEME ((led_theme_t)LED_THEME_AT)

enum { CONDITION, RETRIG };

// By LED INTENSITY, high to low.
static const struct { unsigned char red, green, blue; } colors[][3] = {
    [CONDITION] = { { 31, 9, 0 }, { 24, 7, 0 }, { 15, 4, 0 } },
    [RETRIG] = { { 24, 0, 8 }, { 18, 0, 6 }, { 12, 0, 4 } },
};

__asm__(
    // Over stock's pushes of the level, 15, and the hue, a4, for one key. d5 is the
    // step, the track is 48 bytes up stock's stack, and d0 is wanted after.
    ".globl cond_lights_color\n"
    "cond_lights_color:\n"
    "    move.l %d0,%sp@-\n"
    "    move.l %a4,%sp@-\n"
    "    move.l %d5,%sp@-\n"
    "    move.l %sp@(64),%sp@-\n"
    "    jsr cond_lights_level\n"
    "    lea %sp@(12),%sp\n"
    "    move.l %d0,%d1\n"
    "    move.l %sp@+,%d0\n"
    "    move.l %sp@+,%a0\n"
    "    tst.l %d1\n"
    "    beq.s 1f\n"
    "    move.l %d1,%sp@-\n"
    "    pea 6\n"
    "    jmp %a0@\n"
    "1:  pea 15\n"
    "    move.l %a4,%sp@-\n"
    "    jmp %a0@\n");

// The level to use with hue 6 for a key of ours, 0 to leave it to stock.
int cond_lights_level(void *track, int step, int hue)
{
    int theme, which;

    if (hue != HUE_TRIG)
        return 0;
    if ((STEP_COND(track, step) & 0xff) != COND_NONE)
        which = CONDITION;
    else if (STEP_FLAG(track, step, RETRIG_ON) & 0xff)
        which = RETRIG;
    else
        return 0;
    theme = LED_THEME();
    theme = theme < 0 || theme > 5 ? 0 : theme >> 1;
    SET_PALETTE(OURS + which, colors[which][theme].red, colors[which][theme].green, colors[which][theme].blue);
    return OUR_LEVEL + which;
}
