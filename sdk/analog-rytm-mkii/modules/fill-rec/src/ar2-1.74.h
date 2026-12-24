// SPDX-License-Identifier: GPL-3.0-or-later
// Stock routines and sequencer state on Analog Rytm MKII OS 1.74.

#define PLACE_TRIG_AT 0x400c2620    // (track, step, 1): puts a trig on the step
#define STEP_FLAG_AT 0x400bfa78     // (track, step, mask): those bits of the step's word, d0's low byte
#define HAS_TRIG_AT 0x400bff7e      // (track, step): a trig that plays, in d0's low byte
#define STEP_COND_AT 0x400c0396     // (track, step): its condition, -1 for none, in d0's low byte
#define SET_STEP_COND_AT 0x400c03d6 // (track, step, condition)
#define EUCLID_MODE_AT 0x400c0e6e   // (track): 1 with EUC on, in d0's low byte

#define FILL_KEY_AT 0x4193c020      // 1 while FILL is held or latched
#define FILL_LOOP_AT 0x4193c013     // [index] 1 while the one-loop fill is on
#define LOOPS_AT 0x4193c024         // [index] loops the sequencer has begun, longs
#define PLAYED_STEP_AT 0x405c8cea   // [index] the step before the one built last
#define NEXT_LOOP_REST_AT 0x40099756 // stock's start of a track's loop, past the 8 bytes replaced

#define GRID_TRIG_REST_AT 0x4003d718 // stock's TRIG press, after it has noted what the release does

#define IS_KEY_HELD_AT 0x40081c28    // (key)
#define KEY_FILL 0xb2
#define KEY_FUNC 0x80
