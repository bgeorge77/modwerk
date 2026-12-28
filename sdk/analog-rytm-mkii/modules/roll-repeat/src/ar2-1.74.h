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
#define SET_PALETTE_AT 0x40095ed4   // (entry, red, green, blue), 0 to 31 each; sends only what changed
#define PALETTE_AT 0x40287b70       // what was last sent for each entry: 0, red, green, blue
#define LED_THEME_AT 0x400faac4     // LED INTENSITY and panel type: 0 and 1 bright, 2 and 3 middle, 4 and 5 low

#define PLAYING_AT 0x405c8cf8
#define MASTER_STEP_AT 0x405c8c94
#define MASTER_PULSE_AT 0x405c8c96
#define MASTER_HEARD_AT 0x405c8c98       // the step that sounds
#define CHANGING_AT 0x405c8dd8          // the next pattern comes in on the next step
#define MASTER_SPEED_AT 0x405c8d24
#define CLOCK_AT 0x405c8b20             // the pulse the sequencer is at, in units of 1/900000 pulse
#define QUARTER_LEFT_AT 0x405c8b24      // of the quarter of a pulse at hand, 0 when it begins
#define PULSE_LEFT_AT 0x405c8b28        // of the whole one
#define TEMPO_AT 0x40287ffc             // twice this passes in an audio block
#define AUDIO_CLOCK_AT 0x8000fe54       // where the audio is, in the same units
#define COUNTDOWN_AT 0x800067c0         // until the next quarter of a pulse
#define COUNT_REST_AT 0x800067bc        // what the last one overshot it by, 0 or less
#define COUNT_STOPPED 0x7fffffff        // the countdown once it has run out, until the sequencer sets it
#define FORCE_INTERRUPT_AT 0xfc048010
#define FORCE_BEAT 0x1000               // MIDI clock and sync out, which goes on to force the next
#define FORCE_SEQUENCER 0x2000000
#define SYNC_SOURCE_AT 0x4009e4b8       // 1 for MIDI clock in, 0 for the machine's own tempo
#define SYNC_SOURCE_MIDI 1
#define SYNC_FOLLOWS_AT 0x4009ebac      // 3: the tempo follows a source, by the next one
#define SYNC_FOLLOWS 3
#define FOLLOWED_AT 0x4009eef8          // what passes in this block then
#define CLOCK_DONE_AT 0x42ac13e4        // the same once every track has been moved to it
#define PATTERN_PLAYING_AT 0x405c8d04
#define STEP_PULSES_AT 0x401db6f8       // by speed
#define TRACK_SPEED_AT 0x405c8d25
#define TRACK_STEP_AT 0x405c8cd0
#define TRACK_HEARD_AT 0x405c8cea       // the step that sounds
#define TRACK_PULSE_AT 0x405c8cdd       // pulses into the step
#define TRACK_RESTART_AT 0x405c8d6a      // pulses until the track goes to its first step, below 0 for none
#define TRACK_PASS_AT 0x405c8de0        // steps into the loop
#define TRACK_LOOPS_AT 0x4193c024
#define FILL_CUED_AT 0x4193c006         // moved on when a loop is counted
#define FILL_RUNNING_AT 0x4193c013

// A step goes from PREPARE's result to one of the track's slots; the audio block plays
// it when its time has come. Four slots a track, the last for the pads.
#define PREPARE_AT 0x4009aa28           // (track, pattern, step, slot): the step's event, below
#define NEW_EVENT_AT 0x42ac1704         // its first long is 0 for none
#define NEW_EVENT_OFFSET_AT 0x42ac17ac  // swing and micro timing, in the clock's units
#define EVENTS_AT 0x42ac5fb0            // [track][4], 56 bytes each
#define EVENT_TIMES_AT 0x8000fd50       // [track][3]
#define PENDING_AT 0x800067a4           // per track: a bit for each slot in use

#define PATTERNS_AT 0x407dd8e3
#define PATTERN_BYTES 85760
#define PATTERN_LENGTH 0x14eb3          // in ADVANCED the master's LEN, 1 for INF
#define PATTERN_PER_TRACK 0x14eb9        // SCALE is on ADVANCED
#define TRACK_BYTES 917
#define TRACK_MICRO 320             // per step: -23 to 23 24ths of it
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
#define FRAME_AT 0x400703f4             // (bitmap, x0, y0, x1, y1, colour)
#define TEXT_DRAW_AT 0x4007154c         // (bitmap, font, x, y, centred, 0, width, fmt, ...)
#define POPUP_FONT_AT 0x40278ea0        // the font of stock's short messages
#define FONT_WIDTHS 8                   // in a font: a table of letter widths, a byte each
#define FILLRECT_AT 0x40070726          // (bitmap, x0, y0, x1, y1, colour), y up from the bottom row
#define LED_ORDER_AT 0x42fb6e88       // per LED: the order of its four palette entries
#define LED_ENTRIES_AT 0x42fb6f49     // per LED: four palette entries, -1 unused
#define LED_NEXT_ORDER_AT 0x401d8960  // [order][entry]: the order once that entry is used (long, low byte)
#define LED_FX 80
#define LED_PAGE 187                    // the PAGE key's own, dark in stock
#define LED_PADS 16                    // BD first
#define EDITED_CHOICES_AT 0x400af0ac   // project -> the page and track choices of the pattern being edited
#define REBUILD_LISTS_AT 0x4004cc70    // every track's step list from them, as a pad under PAGE does

// What is on top of the stack of windows: over a page alone, and in the pad modes.
#define PAGES_VTABLE 0x4023502c
#define MUTE_VTABLE 0x401e2bbc
#define CHRO_VTABLE 0x401e1394
#define SCNE_VTABLE 0x401e305c
#define PERF_VTABLE 0x401e26c4
// Windows where FUNC + TRIG is stock's.
#define TRIG_MUTES_VTABLE 0x401d5c90
#define ACCENT_VTABLE 0x401ccea8
#define SWING_VTABLE 0x401d4ad8
#define SLIDE_VTABLE 0x401d014c
#define SCALE_VTABLE 0x401d2124
#define SELECT_VTABLE 0x401cccb4       // PatternSelectionView, always on the stack
#define SELECT_EDITOR 108
#define EDITOR_SELECTING 417
#define PAD_STRIKE_AT 0x400a0398       // (brain, event): a pad's strike or lift to the windows
#define PAD_PRESS_AT 0x400a03b4        // (brain, event): its pressure
#define PAD_EVENT_PAD 20               // BD 0 to CB 11

// Live recording. Stock turns a hit's time into the counter's step (0x4009cb2c) and wipes, records
// and retrigs there; only its knob locks and running light look the step up in the page loop.
#define PATTERN_SWING 85688             // SWING - 50
#define STEP_SWING 0x10                 // in a step's word: the swing trig
#define SEQUENCER_STEP_AT 0x4003532c    // (view's sequencer, track): TRACK_HEARD_AT as last polled
#define SEQUENCER_SINGLETON_AT 0x40181790
#define SEQUENCER_POLL_AT 0x40035348    // (sequencer): polls them, and tells who listens if one moved
#define PATTERN_TRACK_AT 0x400ab29e     // (the pattern's choices, track) -> its track object
#define TRACK_OBJECT_BYTES 96           // they lie one after another
#define TRACK_LOOPS_PAGES_AT 0x400c29f8 // (track object): it has a page loop, in d0's low byte
#define LOOPED_STEP_AT 0x400c2a2c       // (track object, counter's step) -> the step that is heard
#define QUANTIZES_AT 0x400b5be6         // (its config): QUANTIZE LIVE REC, in d0's low byte
#define RECORDER_CONFIG 236             // in the recorder
#define HELD_ELSEWHERE_AT 0x400b0730    // (recorder, track, step): a note is held that began on another step
#define TAKE_TRIG_AT 0x400c2758         // (track object, step, keep a lock trig): wipes the step
#define HAS_LOCKS_AT 0x400bfb6a         // (track object, step)

