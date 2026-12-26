// SPDX-License-Identifier: GPL-3.0-or-later
// Stock routines and data on Analog Rytm MKII OS 1.74 (addresses only).

#define PROJECT_SINGLETON_AT 0x4017fa0a     // () -> the project
#define PROJECT_KIT_AT 0x400ae4ca           // (project) -> its kit
#define SEQ_EDIT_AT 0x400ae492              // (project) -> its editor state
#define ACTIVE_TRACK_AT 0x400b693e          // (editor state) -> the active track, 0..12
#define KIT_TRACK_AT 0x400a67ca             // (kit, track) -> the track's sound
#define KIT_PARAM_SET_AT 0x400a648e         // (kit, track) -> the sound's parameter set
#define VEL_CONF_AT 0x400bcb4a              // (sound) -> its velocity mod config
#define TOUCH_CONF_AT 0x400bcb56            // (sound) -> its aftertouch mod config
#define TOUCH_SET 44                        // ... + 44: the same four slots
#define VEL_SET 36                          // ... + 36: the four slots

// Methods of the slots: an amount (8.8) and a parameter's index a slot.
#define SLOTS_SET_DEST 32                   // (set, slot, id)
#define SLOTS_DEST 36                       // (set, slot) -> the index
#define SLOTS_SET_AMOUNT 40                 // (set, slot, amount), clamped, with its notice
#define SLOTS_AMOUNT 44                     // (set, slot) -> the amount
#define SET_ID_OF 76                        // parameter set method: (set, index) -> the parameter's id

// The parameter table: 469 rows of 52 bytes.
#define PARAM_TABLE 0x401bfbc8
#define PARAM_ROWS 469
#define PARAM_ROW_BYTES 52
#define ROW_CATEGORY 0
#define ROW_LABEL 48                        // its three letters
#define CATEGORY_LABEL_AT 0x40007296        // (category) -> its page's letters
#define DESTINATIONS_AT 0x400aa280          // (set, flags), a0 = where the shared vector of ids goes
#define FLAG_MOD_DEST 0x200

// The box FUNC + FIX opens, FIXED VELOCITY.
#define BOX_VTABLE 0x40234ec0
#define BOX_KEY_AT 0x4013803e               // (view, event): slot 2
#define BOX_DRAW_AT 0x401380e0              // (view, bitmap): slot 4
#define BOX_ENC_AT 0x40137e8c               // (view, event): slot 23 holds a thunk to it
#define FIXED_ON_AT 0x400b7724              // (editor state) -> FIX is on, a byte
#define FIXED_VELOCITY_AT 0x400b775c        // (editor state) -> its velocity, a byte, 0 for AUTO
#define VIEW_MANAGER 44
#define VIEW_CHANGED_AT 0x40078580          // (view): draw it again

// Aftertouch now, a word a track, 0..32767: what the pads and MIDI write, and LEVEL on stock's
// AFTERTOUCH screen, whose two routines these are (it calls them at 0x400efd4c, 0x400efd1a).
#define SOUND_ENGINE_AT 0x40194a54          // () -> what both take first
#define SET_PRESSURE_AT 0x400b90dc          // (engine, track, value), with its notice
#define PRESSURE_AT 0x400b9104              // (engine, track) -> the value

// The parameter list MODULATION SETUP opens. Scrolling writes the slot at once; closing
// it with 0 gives the slot its old parameter back through the callback, with 1 keeps it.
#define PICKER_BYTES 0xe0
#define PICKER_VTABLE 0x401cf7a8
#define PICKER_CTOR_AT 0x4004ad20           // (this, track, set, slot, id, slot, flags, x, w, y, h)
#define PICKER_CALLBACK_AT 0x4004a83e       // (picker, &function)
#define PICKER_SELECT_AT 0x4004ac84         // (picker, id, slot)
#define PICKER_CLOSE_AT 0x4004aba8          // (picker, keep)
#define PICKER_SLOT 180
#define PICKER_X 184
#define PICKER_Y 192
#define PICKER_CLOSING 48                   // a view on its way out
#define RESTORE_MANAGE_AT 0x4004b18a        // the callback stock gives it, over {slot, set}
#define RESTORE_INVOKE_AT 0x4004b124
#define FUNCTION_DROP_AT 0x40170b92         // (&function)
#define SHARED_BLOCK_VTABLE 0x401cc49c      // the count block of a shared picker
#define SHARED_DROP_AT 0x40170bd8           // (&shared.count)
#define SHOW_VIEW_AT 0x40079462             // (manager, &shared, 0)
#define MEM_NEW_AT 0x40082a40

// Events.
#define EV_KEY 12
#define EV_FLAGS 16
#define FLAG_DOWN 1
#define FLAG_REPEAT 8
#define ENC_KNOB 12
#define ENC_COUNT 16
#define ENC_STEPS_AT 0x4006efca             // (event, step, step when pushed)
#define KEY_PUSH_A 0x70
#define KEY_LEFT 0x40
#define KEY_RIGHT 0x41
#define KEY_UP 0x42
#define KEY_DOWN 0x43
#define KEY_FIX 0xb3
#define KEY_FUNC 0x80
#define IS_KEY_HELD_AT 0x40081c28

// The screen.
#define FILLRECT_AT 0x40070726              // (bmp, x0, y0, x1, y1, colour), rows counted from the bottom; -1 inverts
#define TEXT_AT 0x40071340                  // (bmp, font, x, y, how, fmt, ...)
#define TEXT_CENTRED 2
#define TEXT_FONT 0x417e389c                // the header's and the labels' font
#define DOTS_AT 0x4006ff4a                  // (bmp, x, y0, y1, 1)
#define SPRITE_AT 0x40071b8c                // (strip, value 8.8, round) -> the picture for it
#define BLIT_AT 0x400716e0                  // (bmp, picture, x, y, centred)
#define DIAL_STRIP 0x419f1398
#define FADER_STRIP 0x419f0a3c

// The view stack: brain + 32 the manager, + 20 its list's sentinel, + 24 the top node; a node's
// previous at + 4, its view at + 8.
#define BRAIN_AT 0x419f28f8
#define BRAIN_VIEWS 32
#define MANAGER_LIST 20
#define MANAGER_LAST 24
