// SPDX-License-Identifier: GPL-3.0-or-later
// Stock routines and sequencer state on Analog Rytm MKII OS 1.74.

#define PROJECT_SINGLETON_AT 0x4017fa0a
#define PROJECT_SEQ_AT 0x400ae492       // project -> sequencer state
#define SELECTED_TRACK_AT 0x400b693e    // sequencer state -> track, 12 the FX track
#define APP_SINGLETON_AT 0x401816f4
#define IS_KEY_HELD_AT 0x40081c28
#define GRID_REC_AT 0x4003625c
#define LIVE_REC_AT 0x40036370
#define LED_AT 0x40095fc0

#define PLAYING_AT 0x405c8cf8
#define MASTER_STEP_AT 0x405c8c94
#define PATTERN_PLAYING_AT 0x405c8d04
#define STEP_PULSES_AT 0x401db6f8       // by speed
#define TRACK_SPEED_AT 0x405c8d25
#define TRACK_STEP_AT 0x405c8cd0
#define TRACK_HEARD_AT 0x405c8cea       // the step that sounds
#define TRACK_PULSE_AT 0x405c8cdd       // pulses into the step
#define TRACK_PASS_AT 0x405c8de0        // steps into the loop
#define TRACK_LOOPS_AT 0x4193c024
#define FILL_CUED_AT 0x4193c006         // moved on when a loop is counted
#define FILL_RUNNING_AT 0x4193c013

#define PATTERNS_AT 0x407dd8e3
#define PATTERN_BYTES 85760
#define PATTERN_LENGTH 0x14eb3
#define PATTERN_PER_TRACK 0x14eb9
#define TRACK_BYTES 917
#define TRACK_LENGTH 709
#define TRACK_COUNT 852
#define TRACK_LIST 853

#define CHOICES 16092                   // in the project, one a pattern
#define CHOICES_BYTES 1468
#define CHOSEN_PAGES 1428
#define CHOSEN_TRACKS 1429

#define MANAGER_TOP 24
#define NODE_BELOW 4
#define NODE_VIEW 8
#define PAGE_VIEW_VTABLE 0x401cfb34     // LoopPagesMenuView, the screen a PAGE hold opens; +16 its draw
#define FILLRECT_AT 0x40070726          // (bitmap, x0, y0, x1, y1, colour), y up from the bottom row
#define LED_ORDER_AT 0x42fb6e88       // per LED: the order of its four palette entries
#define LED_ENTRIES_AT 0x42fb6f49     // per LED: four palette entries, -1 unused
#define LED_NEXT_ORDER_AT 0x401d8960  // [order][entry]: the order once that entry is used (long, low byte)
