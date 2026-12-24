// SPDX-License-Identifier: GPL-3.0-or-later
// Stock routines and PatternSelectionView's state on Analog Rytm MKII OS 1.74.

#define IS_KEY_HELD_AT 0x40081c28
#define KEY_EVENT_CTOR_AT 0x40071e7c    // (event, key, flags, 0, 127)
#define KEY_EVENT_DTOR_AT 0x4018984e
#define KEY_EVENT_BYTES 24
#define EVENT_KEY 12
#define EVENT_FLAGS 16

// PatternSelectionView, vtable 0x401cccb4. Its key handler (vtable + 8, the
// word at 0x401cccbc) is the one stock routine this mod stands in front of.
#define VIEW_VTABLE 0x401cccb4
#define VIEW_KEY_AT 0x40040056          // (view, event), the answer in d0's low byte
#define VIEW_LEDS_AT 0x4003eb5c         // (view, what): its LED routine, vtable + 20 (0x401cccc8)
#define VIEW_EDITOR 108                 // the editor state the mode lives in
#define VIEW_BANKS 124                  // BANK keys stock takes as held, bit 0 for A
#define VIEW_TRIGS 128                  // TRIG keys held in pattern select
#define VIEW_TAP 132                    // a BANK press with no pick yet: its release opens CHOOSE PTN
#define VIEW_WINDOW 164                 // the CHOOSE PTN window, and at + 4 its
#define VIEW_WINDOW_REF 168             // shared count block: + 4 is 0 once it closed
#define WINDOW_KEY 196                  // the BANK key that opened the window

#define EDITOR_SELECT 417               // pattern select is on: the TRIG keys pick patterns
#define EDITOR_BANK 420                 // the bank the TRIG keys show, 0 for A
#define SET_SELECT_AT 0x40036416        // (editor, on)

#define LED_MANAGER_AT 0x401822f6       // () -> the LED manager, in d0
#define LED_SET_AT 0x400a0636           // (manager, led, on, blink, level): as stock lights a BANK key
#define LED_BANK 0xa6                   // BANK A's LED, to 0xad for H
#define LED_MODE 44                     // the manager's record of LED n's mode, at + 4 * n: 0 off, 1 lit

#define SEQ_PLAYING 0x405c8c90          // 1 while a pattern plays
