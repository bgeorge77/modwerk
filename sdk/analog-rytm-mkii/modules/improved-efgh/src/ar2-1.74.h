// SPDX-License-Identifier: GPL-3.0-or-later
// Stock routines and data on Analog Rytm MKII OS 1.74 (addresses only).

#define PROJECT_SINGLETON_AT 0x4017fa0a     // () -> the project
#define PATTERN_AT 0x400af0ac               // (project) -> the pattern being edited
#define SEQ_EDIT_AT 0x400ae492              // (project) -> its editor state
#define ACTIVE_TRACK_AT 0x400b693e          // (editor state) -> the active track, 0..12
#define PATTERN_TRACK_AT 0x400ab29e         // (pattern, track) -> the track's accessor
#define TRACK_STEPS_AT 0x400c0524           // (track) -> its steps: stock's setters touch none past them
#define PATTERNS 128                        // PATTERN_AT's sum: project + PATTERN_FIRST + PATTERN_SIZE * index
#define PATTERN_FIRST 16092
#define PATTERN_SIZE 1468
#define PLAYING_PATTERN_AT 0x405c8d04       // a byte
#define MUTE_MASK_AT 0x41318997             // MUTE mode's mutes, a bit a voice (not aligned)
#define SOLO_MASK_AT 0x4131899b
#define HAS_TRIG_AT 0x400bff7e              // (track, step)
#define GET_FLAG_AT 0x400bfa78              // (track, step, flag)
#define TRACK_PART_AT 0x400af51a            // (project, voice, which)
#define PART_ACCENT 7
#define PART_GET 40                         // (part, parameter)
#define ACCENT_AMOUNT 0x37
#define SET_FLAG_AT 0x400c2482              // (track, step, flags, on): bits of a step word

// A track's accessor: methods by byte offset in its table.
#define TRACK_NOTIFY 16                     // (track, what changed): 0 is all of it
#define TRACK_DATA 40                       // (track) -> its live data, 917 bytes; first the 64 step words

// A pattern's live data: 13 tracks of 917 bytes, then its own settings.
#define DATA_TRACK 917
#define DATA_LEN 384                        // a track's retrig fields, a byte a step
#define DATA_RATE 448
#define DATA_VEL 512
#define DATA_AMOUNT 85688                   // the SWING amount, percent - 50, 0..30

#define STEP_TRIG 1
#define STEP_RETRIG 2
#define STEP_MUTE 4
#define STEP_ACCENT 8
#define STEP_SWING 0x10
#define STEP_SLIDE 0x20

// The windows FUNC + BANK E..H open.
#define MUTE_VTABLE 0x401d5c90
#define ACCENT_VTABLE 0x401ccea8
#define SWING_VTABLE 0x401d4ad8
#define SLIDE_VTABLE 0x401d014c
#define WINDOW_KEY_AT 0x40066aca            // (view, event) -> taken: slot 2
#define WINDOW_LEDS_AT 0x40066e5a           // (view, &what is still to be lit): slot 5
#define LEDS_TRIGS 1
#define LEDS_PADS 2
#define SWING_DRAW_AT 0x40067712            // (view, bitmap): slot 4
#define MUTE_CLEAR_AT 0x4006bb7e            // (view): slot 14, FUNC + PLAY: the active track's marks
#define ACCENT_CLEAR_AT 0x40042330
#define SLIDE_CLEAR_AT 0x4004ea7e
#define GET_AMOUNT_AT 0x40067370            // (any) -> the SWING amount, 0..30
#define SET_AMOUNT_AT 0x40067392            // (any, amount)
#define VIEW_REDRAW_AT 0x40078580           // (view)
#define VIEW_RELIGHT_AT 0x400785b8          // (view): all its lights again

// An encoder event.
#define ENC_KNOB 12
#define KNOB_A 0                            // to 7 for H
#define KNOB_D 3
#define KNOB_LEVEL 8
#define ENC_COUNT_AT 0x4006efca             // (event, factor, factor with the knob pushed)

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
#define KEY_LEFT 0x40
#define KEY_RIGHT 0x41
#define KEY_UP 0x42
#define KEY_DOWN 0x43
#define KEY_YES 0x44
#define KEY_NO 0x45
#define KEY_PLAY 0x51
#define KEY_FUNC 0x80
#define KEY_FX 0x10
#define KEY_PAGE 0x84
#define KEY_TRK 0x86
#define KEY_BANK 0xc0                       // BANK A, to 0xc7 for H
#define KEY_PAD 0x90                        // BD, to 0x9b for CB

// Lights.
#define LED_MANAGER_AT 0x401822f6
#define LED_THEME_AT 0x400faac4             // () -> twice the brightness step
#define LED_AT 0x400a0618                   // (manager, light, on, hue, level): palette entry 16 * hue + level
#define LED_BANK_E 0xaa
#define LED_FX 0x50
#define LED_MUTE 0x51
#define LED_MODES 44                        // the manager's record of a light, a word each: 0 is off
#define LED_HUES 816                        // ... its hue, a word each
#define LED_LEVELS 1588                     // ... its level, a byte each
#define SET_RECORD_AT 0x400a05aa            // the same, kept in the record and sent when it differs
#define LIGHT_BLACK 4                       // ... its mode for a light fully off; 0 is a faint white
#define SEND_RECORD_AT 0x400a043e           // (manager, light, mode, hue, level): a light as its record says
#define LOW_LEVEL_AT 0x400a0fb0             // () -> the lower of stock's two key levels
#define SEND_LIGHT_AT 0x40095fc0            // (light, palette entry)
#define PAD_LED_AT 0x400a0690               // (manager, track, red, green, blue, blink)
#define PAD_GREEN_AT 0x417e3688             // MUTE mode's green, three words a brightness step
#define PALETTE_AT 0x40287b70               // what was last sent for each entry: red, green, blue bytes
#define SET_PALETTE_AT 0x40095ed4           // (entry, red, green, blue), 0..31 each; sends only a change

// The screen.
#define FILLRECT_AT 0x40070726              // (bmp, x0, y0, x1, y1, colour), rows counted from the bottom
#define TEXT_DRAW_AT 0x4007154c             // (bmp, font, x, y, centred, 0, width, fmt, ...)
#define POPUP_FONT_AT 0x40278ea0            // the font of stock's short messages
#define FONT_WIDTHS 8                       // in a font: a table of letter widths, a byte each
#define TEXT_FONT_AT 0x40071be8
#define TEXT_CTX_AT 0x417e389c

// The view stack: brain + 32 the manager, + 20 its list's sentinel, + 24 the top node; a node's
// previous at + 4, its view at + 8.
#define BRAIN_AT 0x419f28f8
#define BRAIN_VIEWS 32
#define MANAGER_LIST 20
#define MANAGER_LAST 24
