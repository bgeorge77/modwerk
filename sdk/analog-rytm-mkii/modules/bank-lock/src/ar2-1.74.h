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

// The sequencer, for DIRECT START. Its time runs in units of 900000 to a pulse
// (24 pulses a quarter note, six to a 16th at speed 1x), whatever the tempo.
#define SEQ_PLAYING 0x405c8c90          // 1 while a pattern plays
#define SEQ_PULSE 0x405c8c96            // pulses into the step, 0 as the step sounds
#define SEQ_PATTERN 0x405c8d04          // the pattern playing
#define PATTERN_SPEED 0x407f279d        // a pattern's speed, + 85760 a pattern
#define PATTERN_BYTES 85760
#define STEP_PULSES 0x401db6f8          // pulses a step, by speed
#define START_ASKED 0x405c8d98          // DIRECT START was asked for (set by 0x4009a8a4)
#define START_IN 0x405c8d94             // and the pulses left until it happens (0x4009b17e on)
#define CLOCK_SOURCE_AT 0x4009e4b8      // () -> 0 on the internal clock
#define SEQ_NOW 0x8000fe54              // the sequencer's time
#define SEQ_NEXT 0x800067c0             // time left to its next quarter pulse; 0x7fffffff
#define SEQ_NEXT_WAITS 0x7fffffff       // while that one waits for its interrupt (0x4009b0b4)
#define SEQ_PULSE_LEFT 0x405c8b28       // of the pulse, after the interrupt: 675000 when it
#define PULSE_BEGUN 675000              // began a pulse (and sent the clock byte), 0 before the next
#define PULSE_TIME 900000
#define SETTINGS_SLOT 0x413189af        // the settings in use: SETTINGS + 228 * slot
#define SETTINGS 0x413192ff
#define SETTINGS_BYTES 228
#define SETTINGS_CLOCK_SEND 120         // MIDI clock is sent, one 0xf8 a pulse (0x40099af6)
#define TRACKS 13
#define QUEUE_SLOTS 3                   // what a track has queued to sound:
#define QUEUE_TIMES 0x8000fd50          // its time, [track][slot]
#define QUEUE_EVENTS 0x42ac5fb0         // the event, 0 in its first word for none,
#define QUEUE_TRACK_BYTES 224           // + 224 a track
#define QUEUE_EVENT_BYTES 56            // + 56 a slot
#define QUEUE_WAITING 0x800067a4        // and a bit a slot, by track
