// SPDX-License-Identifier: GPL-3.0-or-later
// Stock routines and data on Analog Rytm MKII OS 1.74 (addresses only).

#define PALETTE_AT 0x40287b70               // what was last sent for each entry: red, green, blue bytes
#define SET_PALETTE_AT 0x40095ed4           // (entry, red, green, blue), 0..31 each; sends only a change
#define LED_MANAGER_AT 0x401822f6
#define FILLRECT_AT 0x40070726              // (bmp, x0, y0, x1, y1, colour), rows counted from the bottom
#define TEXT_DRAW_AT 0x4007154c             // (bmp, font, x, y, centred, 0, width, fmt, ...)
#define TEXT_FONT_AT 0x40071be8
#define TEXT_CTX_AT 0x417e389c
#define BRAIN_AT 0x419f28f8
#define BRAIN_VIEWS 32
#define MANAGER_LIST 20
#define MANAGER_LAST 24
#define EV_KEY 12
#define EV_FLAGS 16
#define FLAG_DOWN 1
#define FLAG_FUNC 2
#define FLAG_REPEAT 8
#define KEY_UP 0x42
#define KEY_DOWN 0x43
#define KEY_NO 0x45
#define KEY_PLAY 0x51
#define KEY_FUNC 0x80
#define KEY_PAD 0x90                        // BD, to 0x9b for CB
#define VIEW_REDRAW_AT 0x40078580           // (view)
#define PAD_FIRST_ENTRY 0x74                // a pad's palette entry: this + its track
#define SEND_LIGHT_AT 0x40095fc0            // (light, palette entry); pads are lights 16..27
#define LED_ON 44                           // in the LED manager: what each light should show
#define LED_HUE 816
#define LED_LEVEL 1588
#define KEY_STOP 0x52
#define KEY_GLOBAL 0xb0
#define GLOBAL_VTABLE 0x401e51b8            // the GLOBAL menu
