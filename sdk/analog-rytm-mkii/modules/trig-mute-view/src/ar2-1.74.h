// SPDX-License-Identifier: GPL-3.0-or-later
// Stock routines and data on Analog Rytm MKII OS 1.74 (addresses only).

#define PROJECT_SINGLETON_AT 0x4017fa0a     // () -> the project
#define PATTERN_AT 0x400af0ac               // (project) -> the pattern being edited
#define SEQ_EDIT_AT 0x400ae492              // (project) -> its editor state
#define ACTIVE_TRACK_AT 0x400b693e          // (editor state) -> the active track, 0..12
#define PATTERN_TRACK_AT 0x400ab29e         // (pattern, track) -> the track's accessor
#define TRACK_STEPS_AT 0x400c0524           // (track) -> its steps: stock's setters touch none past them
#define TRACK_FLAGS 40                      // track method: its 64 step words, 0 when there are none
#define STEP_MUTE 4                         // the trig mute's bit in a step word
#define HAS_TRIG_AT 0x400bff7e              // (track, step)
#define PATTERNS 128                        // PATTERN_AT's sum: project + PATTERN_FIRST + PATTERN_SIZE * index
#define PATTERN_FIRST 16092
#define PATTERN_SIZE 1468
#define PLAYING_PATTERN_AT 0x405c8d04       // a byte
#define MUTE_MASK_AT 0x41318997             // MUTE mode's mutes, a bit a voice (not aligned)
#define SOLO_MASK_AT 0x4131899b
#define SET_MUTE_AT 0x400c28b0              // (track, step, on)

// TrigMuteMenuView, the window FUNC + BANK E opens.
#define WINDOW_VTABLE 0x401d5c90
#define WINDOW_KEY_AT 0x40066aca            // (view, event) -> taken: slot 2
#define WINDOW_LEDS_AT 0x40066e5a           // (view, &what is still to be lit): slot 5
#define LEDS_PADS 2
#define WINDOW_DRAW_AT 0x4006bc4e           // (view, bitmap): slot 4
#define WINDOW_CLEAR_AT 0x4006bb7e          // (view): slot 14, FUNC + PLAY: the active track's mutes

// A pad hit, and where KeyboardView and ChromPadsView take it (their second tables' words).
#define KEYBOARD_PADS_AT 0x400c7b7a         // (the view's pad part, hit) -> taken
#define CHROMATIC_PADS_AT 0x400c64c6
#define HIT_KIND 16
#define HIT_RELEASE 0
#define HIT_PRESS 1
#define HIT_TRACK 20

// Stock's short message over a window: a shared object of kind MESSAGE_KIND with a text.
#define MAKE_MESSAGE_AT 0x40185958          // (&shared.count, 0, 0, &scratch, text)
#define SHARED_OBJECT_AT 0x40170c76         // (&shared.count, kind) -> the object
#define MESSAGE_KIND 0x401c5de0
#define SHOW_MESSAGE_AT 0x40078684          // (view, &shared, 0)
#define SHARED_DROP_AT 0x40170bd8           // (&shared.count)

#define IS_KEY_HELD_AT 0x40081c28
#define EV_KEY 12
#define EV_FLAGS 16
#define FLAG_DOWN 1
#define FLAG_FUNC 2
#define FLAG_REPEAT 8
#define KEY_FX 0x10
#define KEY_MUTE 0x11
#define KEY_PLAY 0x51
#define KEY_FUNC 0x80
#define KEY_TRK 0x86
#define KEY_PAD 0x90                        // BD, to 0x9b for CB

#define LED_MANAGER_AT 0x401822f6
#define LED_THEME_AT 0x400faac4             // () -> twice the brightness step
#define PAD_LED_AT 0x400a0690               // (manager, track, red, green, blue, blink)
#define PAD_GREEN_AT 0x417e3688             // MUTE mode's green, three words a brightness step

// The screen.
#define FILLRECT_AT 0x40070726              // (bmp, x0, y0, x1, y1, colour), rows counted from the bottom
#define TEXT_DRAW_AT 0x4007154c             // (bmp, font, x, y, centred, 0, width, fmt, ...)
#define TEXT_FONT_AT 0x40071be8
#define TEXT_CTX_AT 0x417e389c

// The view stack: brain + 32 the manager, + 20 its list's sentinel, + 24 the top node; a node's
// previous at + 4, its view at + 8.
#define BRAIN_AT 0x419f28f8
#define BRAIN_VIEWS 32
#define MANAGER_LIST 20
#define MANAGER_LAST 24
