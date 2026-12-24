// SPDX-License-Identifier: GPL-3.0-or-later
// Stock routines and data on Analog Rytm MKII OS 1.74 (addresses only).

#define PROJECT_SINGLETON_AT 0x4017fa0a     // () -> the project
#define PROJECT_KIT 352                     // project + 352: the active kit's accessor
#define PROJECT_SEQ_AT 0x400ae492           // project -> sequencer state
#define SELECTED_TRACK_AT 0x400b693e        // sequencer state -> selected track, 12 the FX track
#define KIT_TRACK_SOUND_AT 0x400a67ca       // (kit, track) -> the track's sound accessor
#define ACC_LIVE_SOUND 0x28                 // sound accessor method: the live sound
#define ACC_CONFIG_CHANGED 0x10             // sound accessor method: the change notice
#define SOUND_CONFIG_CHANGED_VT 0x401cb88c

#define TEXT_DRAW_AT 0x4007154c             // (bmp, font, x, y, align, 0, width, fmt, ...)
#define MENU_FONT 0x4027aa28                // the menus' font, as ENV RESET's row passes it
#define ALIGN_RIGHT 2
#define VIEW_INVALIDATE_AT 0x40078580       // (a view's part at +56)

// The amp envelope's record (the base's ev_amp_record; modwerk/amp.h).
#define AMP_TRIG 0x4000007f                 // level word: the attack, at the trig
#define AMP_HELD 0x0000007f                 //             the attack held on (gate and hold states)
#define AMP_DECAY 0x00000080                //             the decay
#define AMP_CHOKE 0x40000080                //             a choke's fade
#define RATE_DECAY 0xb0100000               // rate word: a one-pole segment, started now
#define SLICE_DEC 4                         // the track's sound slice: AMP DEC's byte
