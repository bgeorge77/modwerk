// SPDX-License-Identifier: GPL-3.0-or-later
// The sequencer's state on Analog Rytm MKII OS 1.74, as far as DIRECT START needs it.

// Stock's pattern select asks for a DIRECT START or a DIRECT JUMP with this routine
// (pattern, restart: 1 for START, 0 for JUMP), at 0x4003e9d0: the one site this mod
// patches. The routine's other callers (chains, song mode, MIDI) stay stock's.
#define ASK_CHANGE_AT 0x4009c608

// Its time runs in units of 900000 to a pulse
// (24 pulses a quarter note, six to a 16th at speed 1x), whatever the tempo.
#define SEQ_PLAYING 0x405c8c90          // 1 while a pattern plays
#define SEQ_PULSE 0x405c8c96            // pulses into the step, 0 as the step sounds
#define SEQ_PATTERN 0x405c8d04          // the pattern playing
#define PATTERN_SPEED 0x407f279d        // a pattern's speed, + 85760 a pattern
#define PATTERN_BYTES 85760
#define STEP_PULSES 0x401db6f8          // pulses a step, by speed
#define START_ASKED 0x405c8d98          // DIRECT START was asked for (set by ASK_CHANGE)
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
