// SPDX-License-Identifier: GPL-3.0-or-later
// Stock routines and data on Analog Rytm MKII OS 1.74 (addresses only).

#define PROJECT_SINGLETON_AT 0x4017fa0a     // () -> the project
#define PROJECT_KIT 352                     // project + 352: the active kit's accessor
#define KIT_TRACK_SOUND_AT 0x400a67ca       // (kit, track) -> the track's sound accessor
#define KIT_PARAM_SET_AT 0x400a648e         // (kit, track) -> the sound's parameter set
#define SET_READ 0x28                       // parameter set method: read(set, id), 8.8
#define SET_VALUE_AT 0x400a906c             // (set, id, value 8.8, track, 1, 1): stock's setter, clamped, with its notice
#define TRACK_LEVEL_GET_AT 0x400a685c       // (kit, track) -> the track's level, 8.8 (what the LEVEL knob sets)
#define TRACK_LEVEL_SET_AT 0x400a7b12       // (kit, track, level 8.8, 1): what the LEVEL knob calls (0x400c8f3a), clamped, with its notice
#define ACC_LIVE_SOUND 0x28                 // sound accessor method: the live sound
#define ACC_CONFIG_CHANGED 0x10             // sound accessor method: the change notice
#define SOUND_CONFIG_CHANGED_VT 0x401cb88c
#define IS_KEY_HELD_AT 0x40081c28
#define PAD_GLOW_AT 0x419ca178              // a long a track: the running mean of its voice's square

#define ID_DEL 60                           // AMP page: delay send
#define ID_REV 61                           //           reverb send
#define ID_PAN 62
#define ID_VOL 63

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

// Key events.
#define EV_KEY 12
#define EV_FLAGS 16
#define FLAG_DOWN 1
#define FLAG_DOUBLE 4                       // a second press of the same key inside stock's double-press time
#define FLAG_REPEAT 8
#define ENC_KNOB 12
#define ENC_COUNT 16
#define ENC_LEVEL 8
#define KEY_FX 0x10
#define KEY_PAGE_FIRST 0x30                 // TRIG, SRC, SMPL, FLTR, AMP, LFO
#define KEY_PAGE_LAST 0x35
#define KEY_YES 0x44
#define KEY_NO 0x45
#define KEY_PUSH_A 0x70
#define KEY_PUSH_LEVEL 0x78                 // the LEVEL knob's push
#define KEY_FUNC 0x80
#define KEY_PAD_FIRST 0x90                  // the twelve pads, BD first
#define KEY_PLAY_MODE 0xb5

// The meter: the pad light's size in bits. One fader row a METER_BITS_A_STEP bits (3 dB a bit).
#define METER_FLOOR 10
#define METER_BITS_A_STEP 2

// What may be on the view stack while a parameter page is in sight (OS 1.74 vtables, read in
// rytm-emu from the stack on every page and pad mode): the four views stock keeps over a
// page, the page views, the three under them and the page holder, and the pad modes, which
// draw the page as it is. A menu, a popup, the PAGE screen and scene or performance edit
// are none of these.
#define THROUGH_VIEWS \
    0x4023502c, 0x402310a8, 0x401cbf84, 0x401cccb4,             /* sampler LEDs, quick performance, help bubble, pattern selection */ \
    0x401e37ac, 0x401e3148, 0x401e3420, 0x401e3574,             /* SRC, TRIG, SMPL, the other sound pages */ \
    0x401cc370, 0x401e1590, 0x401e1458,                         /* the FX track's pages */ \
    0x401e1798, 0x401cc92c, 0x401ccdec, 0x401e20d4,             /* under every page; the page holder */ \
    0x401e2bbc, 0x401e1394, 0x401e305c, 0x401e26c4,             /* MUTE, CHRO, SCNE, PERF modes */ \
    0x40234f80, 0x401e39a0                                      /* PLAY MODE held, TRK held */

// The pads' trig flash: stock's pad light loop (0x400c98b6) adds it to the glow. A singleton,
// made on first use (pointer at PAD_FLASH_AT, 0 before); a count a track at +32, above 0
// from a trig until the flash has run out.
#define PAD_FLASH_AT 0x419f2928
#define PAD_FLASH_COUNTS 32

// Scene and performance mode: a pad held there edits the scene or macro with the knobs
// (the machine guide), so the page stands back while one is down.
#define SCENE_VIEW 0x401e305c
#define PERFORMANCE_VIEW 0x401e26c4

// The view stock puts up while PAGE is held (LoopPagesMenuView): it draws a banner and
// leaves the page as it is. Another module may give that view a copy of this table with
// some routines of its own (Roll Repeat does), so it is known by its second routine too,
// which belongs to this class alone.
#define PAGE_HELD_VIEW 0x401cfb3c
#define PAGE_HELD_SECOND 0x40184cd0
