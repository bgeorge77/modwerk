// SPDX-License-Identifier: GPL-3.0-or-later
// Stock's TAP window (TapTempoView) on Analog Rytm MKII OS 1.74.

#define STR_(x) #x
#define STR(x) STR_(x)

// Its draw routine (0x40069f00) writes BPM with the call at 0x4006a126, the one
// site this mod patches; it gets there only when the view holds three intervals.
#define TEXT_AT 0x400712d8              // (bitmap, font, x, y, -1, text): no format
#define TEXTF_AT 0x40071340             // (bitmap, font, x, y, 0 from the left, format, ...)
#define VIEW_ON_STACK 104               // the view, from the stack pointer after that jsr
#define VIEW_INTERVALS 112              // times between taps since FUNC went down
#define INTERVALS_MAX 15                // stock averages the last 15 (0x417e352c, 0x40069db4)
#define FILL_AT 0x40070726              // (bitmap, x0, y0, x1, y1, colour), y up from the bottom row
#define SMALL_FONT 0x417e3874           // the one BPM and TAP! are written in
