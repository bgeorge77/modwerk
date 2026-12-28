// SPDX-License-Identifier: GPL-3.0-or-later
// Stock routines and data on Analog Rytm MKII OS 1.74. Stock returns pointers in d0, so they are declared as uint32_t.

typedef uint32_t __attribute__((may_alias)) word;  // a long of a stock object, whatever its type
#define VTABLE(object, slot) (((const word *)*(const word *)(object))[slot])

// The project and its kits. Stock keeps two copies of each of the 128 kits: as edited, and as saved.
#define PROJECT ((uint32_t (*)(void))0x4017fa0a)
#define KITS 128
#define KIT_BYTES 2531
#define KIT_NAME 16                                 // bytes, at the start
#define KIT_SCENE 2430                              // the scene chosen last; choosing one is not an edit
#define PROJECT_KIT 352                             // the object that plays the active kit
#define KIT_ACTIVE 27                               // its method: the active kit's number
#define PROJECT_SLOTS 7388                          // the saved kits' objects, 68 bytes each
#define SLOT_OBJECT_BYTES 68
#define SLOT_DATA 10                                // their methods: the saved copy, and "it changed"
#define SLOT_CHANGED 4
#define EDITED_KIT ((uint32_t (*)(uint32_t, int))0x40196b54) // (kit object, number)
#define SAVE_ACTIVE_KIT ((void (*)(uint32_t, int, const char *))0x400b1208) // KIT menu's own SAVE KIT
#define KITS_CHANGED ((void (*)(uint32_t))0x400afc28)
#define PATTERN_KIT(p) (*(volatile uint8_t *)(0x407dd8e3 + 85760 * (p) + 85687)) // 0xff: none

// Saving a project: ProjectManager's callback for a name typed in, (functor, name, slot).
#define SAVE_PROJECT ((void (*)(void *, uint32_t *, int))0x40052908)
#define SAVE_PROJECT_MANAGER ((int (*)(void *, void *, int))0x4005258c) // (to, from, 2 copy or 3 destroy)
#define EMPTY_STRING 0x419f2a0cu

// Boxes and the view stack.
#define STRING_FROM_CSTR ((void (*)(void *, const char *, void *))0x401bcff0)
#define STRING_DTOR ((void (*)(void *))0x401bb540)
#define MEM_NEW ((uint32_t (*)(uint32_t))0x40082a40)
#define PROMPT_CTOR ((void (*)(void *, void *, void *, void *, int))0x4006e346) // stock's Y/N box
#define PROMPT_BYTES 0x7c
#define PROMPT_VTABLE ((const uint32_t *)0x401d63f0) // from the two words before its first entry
#define PROMPT_VTABLE_WORDS 24
#define PROMPT_DELETE ((void (*)(void *))0x40189160)
#define PROMPT_KEY ((int (*)(void *, void *))0x4006e4f0)
#define PROMPT_CLOSE ((void (*)(void *))0x40078624)
#define POPUP_CTOR ((void (*)(void *, void *))0x40076754)
#define POPUP_BYTES 0xa0
#define SHARED_PTR_CTOR ((void (*)(void *, void *))0x401832ec)
#define SHARED_PTR_RELEASE ((void (*)(void *))0x40170bd8)
#define SHOW_POPUP ((void (*)(uint32_t, void *, int))0x40079462)
#define VIEW_REDRAW ((void (*)(uint32_t))0x40078580)
#define EVENT_KEY ((int32_t (*)(void *))0x40071efc)
#define EVENT_PRESSED ((int8_t (*)(void *))0x40071f24)
#define KEY_UP 0x42
#define KEY_DOWN 0x43
#define KEY_YES 68
#define KEY_NO 69

// Menus.
#define MENU_ITEM_CTOR ((void (*)(uint32_t *, void *, void *, void *, void *, int, int))0x40072fbc)
#define ITEM_PICK 7                                 // words: its callbacks, each {functor[2], manager, invoker}
#define ITEM_DRAW 11
#define ITEM_CHANGE 15
#define MENU_VIEWS 25                               // word: the view stack it is on
#define MENU_LIST 56                                // byte: the list widget, to redraw
#define MENU_CLOSE 32                               // its method
#define GLOBAL_SLOT (*(volatile uint32_t *)0x413189af) // the GLOBAL slot in use, 0 to 3
#define CHECK_GLYPHS (*(const uint8_t *const *)0x419f0910) // -> the checkbox, 28 bytes each: empty, checked

// Drawing. y = 0 is the display's bottom row.
#define FILL_RECT ((void (*)(void *, int, int, int, int, int))0x40070726)
#define FRAME_RECT ((void (*)(void *, int, int, int, int, int))0x400703f4)
#define DRAW_BITMAP ((void (*)(void *, const void *, int, int, int))0x400716e0)
#define DRAW_TEXT ((void (*)(void *, uint32_t, int, int, int, const char *, ...))0x40071340) // 2 centers on x
#define DRAW_ROW_TEXT ((void (*)(void *, uint32_t, int, int, int, int, const char *, const char *, ...))0x4007154c)
#define FONT_BOX 0x417e3884u                      // the font object of stock's boxes
#define FONT_GLYPHS ((uint32_t (*)(uint32_t))0x40071be8) // (font object): its glyphs
#define FONT_ROW 0x4027aa28u
#define FONT_WIDTHS(font) (*(const uint8_t *const *)((font) + 8))
