// SPDX-License-Identifier: GPL-3.0-or-later
// Tap Tempo Count for the Analog Rytm MKII: stock's TAP window (FUNC held, TEMPO
// tapped) goes on averaging after the fourth tap, up to sixteen, but does not say
// so. This adds the number of taps in the average and a box for each to the window.
// Drawing only: the tempo stays stock's. Nothing saved.

#include "ar2-1.74.h"

#define TAPS_MAX (INTERVALS_MAX + 1)
#define CELL 5                          // a box's width, and with its gap
#define PITCH 6
#define GROUP_GAP 3                     // more between each four
#define CELLS_X 17                      // clear of the key icon
#define CELLS_Y 0                       // rows count up from the bottom
#define CELLS_TOP 2
#define AVG_X 1                         // two short lines over TAP!
#define AVG_Y 26
#define OF_Y 19

#define TEXTF ((void (*)(unsigned bitmap, unsigned font, int x, int y, int how, const char *format, ...))TEXTF_AT)
#define FILL ((void (*)(unsigned bitmap, int x0, int y0, int x1, int y1, int colour))FILL_AT)

// In the window's own bitmap, once the tempo is written, so from the fourth tap on.
__attribute__((used)) static void draw_count(unsigned bitmap, unsigned view)
{
    int taps = *(volatile int *)(view + VIEW_INTERVALS) + 1, i;

    if (taps > TAPS_MAX)
        taps = TAPS_MAX;                // stock drops the oldest from here on
    TEXTF(bitmap, SMALL_FONT, AVG_X, AVG_Y, 0, "AVG");
    TEXTF(bitmap, SMALL_FONT, AVG_X, OF_Y, 0, "OF %d", taps);
    for (i = 0; i < TAPS_MAX; i++) {
        int x = CELLS_X + i * PITCH + (i >> 2) * GROUP_GAP;

        if (i < taps)
            FILL(bitmap, x, CELLS_Y, x + CELL - 1, CELLS_TOP, 1);
        else
            FILL(bitmap, x, CELLS_Y, x + CELL - 1, CELLS_Y, 1);
    }
}

// In place of stock's call that writes BPM, the last thing in the window: does
// that call with the same six arguments, then draws the count. The draw routine
// keeps its view VIEW_ON_STACK above the return address here.
__asm__(
    "\t.text\n"
    "\t.globl tap_tempo_count_draw\n"
    "tap_tempo_count_draw:\n"
    "\tmoveq #5,%d0\n"
    "1:\tmove.l 24(%sp),-(%sp)\n"
    "\tsubq.l #1,%d0\n"
    "\tbpl.s 1b\n"
    "\tjsr " STR(TEXT_AT) "\n"
    "\tlea 24(%sp),%sp\n"
    "\tmove.l " STR(VIEW_ON_STACK) "(%sp),-(%sp)\n"
    "\tmove.l 8(%sp),-(%sp)\n"
    "\tjsr draw_count\n"
    "\taddq.l #8,%sp\n"
    "\trts\n");
