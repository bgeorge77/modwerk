// SPDX-License-Identifier: GPL-3.0-or-later
// Stock routines on Analog Rytm MKII OS 1.74.

#define STEP_COND_AT 0x400c0396     // (track, step): its condition, -1 for none, in d0's low byte
#define STEP_FLAG_AT 0x400bfa78     // (track, step, mask): those bits of the step's word, d0's low byte
#define SET_PALETTE_AT 0x40095ed4   // (entry, red, green, blue), 0 to 31 each; sends only what changed
#define LED_THEME_AT 0x400faac4     // LED INTENSITY and panel type: 0 and 1 bright, 2 and 3 middle, 4 and 5 low
#define GLOBAL_SLOT_AT 0x413189af   // the GLOBAL slot in use, 0 to 3
#define CHECK_GLYPHS_AT 0x419f0910  // -> the checkbox, 28 bytes each: empty, checked
