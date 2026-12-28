// SPDX-License-Identifier: GPL-3.0-or-later
// Save All Kits for the Analog Rytm MKII. With KIT RELOAD ON CHG off, a kit keeps its edits when
// another pattern is chosen, but stock's SAVE PROJECT stores only the active kit's: the others' are
// lost at the next load or power off. This mod
//   - asks at every project save, if any kits have unsaved edits, whether to save those kits too;
//   - lets KIT menu's SAVE KIT row save them all: LEFT or RIGHT picks (KIT) or (ALL), as on RELOAD;
//   - can stop asking: ASK TO SAVE KITS in SEQUENCER CONFIG, one bit of the GLOBAL slot.
//
// A kit has unsaved edits if its edited copy differs from its saved copy; both are in stock's memory.
// NO saves the project exactly as stock does. No kit is written without a YES. All of it runs in the
// UI task, from the keys.

#include <stdint.h>
#include "analog-rytm-mk2/store.h"
#include "ar2-1.74.h"

STORE_FIELD(save_kits_no_question);   // global, 1 bit: 0 = ask, the default

extern void save_kits_label(void);

// ---- the kits ----

static uint32_t kit_object(void) { return PROJECT() + PROJECT_KIT; }

static int active_kit(void)
{
    uint32_t kit = kit_object();

    return ((int (*)(uint32_t))VTABLE(kit, KIT_ACTIVE))(kit);
}

static uint32_t slot_object(int n) { return PROJECT() + PROJECT_SLOTS + SLOT_OBJECT_BYTES * n; }

static uint8_t *saved_kit(int n)
{
    uint32_t slot = slot_object(n);

    return (uint8_t *)((uint32_t (*)(uint32_t))VTABLE(slot, SLOT_DATA))(slot);
}

static uint8_t *edited_kit(int n) { return (uint8_t *)EDITED_KIT(kit_object(), n); }

static int differ(const uint8_t *a, const uint8_t *b, int from, int to)
{
    // The two copies lie alike in memory, so both reach a long's boundary together.
    while (from < to && ((uint32_t)(a + from) & 3))
        if (a[from] != b[from])
            return 1;
        else
            from++;
    if (!(((uint32_t)a ^ (uint32_t)b) & 3))
        for (; from + 4 <= to; from += 4)
            if (*(const word *)(a + from) != *(const word *)(b + from))
                return 1;
    for (; from < to; from++)
        if (a[from] != b[from])
            return 1;
    return 0;
}

static int unsaved(int n)
{
    const uint8_t *now = edited_kit(n), *saved = saved_kit(n);

    if (!now || !saved)
        return 0;
    // A new project names its first kit without saving it; the name alone is not an edit then.
    return differ(now, saved, saved[0] ? 0 : KIT_NAME, KIT_SCENE) || differ(now, saved, KIT_SCENE + 1, KIT_BYTES);
}

// The kits found, in order. Only these are saved, whatever changes while the question is up.
static uint8_t found[KITS];
static int found_count;

static int find_unsaved(void)
{
    int n;

    for (n = found_count = 0; n < KITS; n++)
        if (unsaved(n))
            found[found_count++] = n;
    return found_count;
}

static char *put_number(char *to, int n, int digits)
{
    if (n > 99 || digits > 2)
        *to++ = '0' + n / 100;
    if (n > 9 || digits > 1)
        *to++ = '0' + n / 10 % 10;
    *to++ = '0' + n % 10;
    *to = 0;
    return to;
}

static char *put_text(char *to, const char *from)
{
    while ((*to = *from++))
        to++;
    return to;
}

// A kit's name, or the one stock gives to a kit without one.
static void kit_name(char *to, int n)
{
    const char *name = (const char *)edited_kit(n);
    int i;

    for (i = 0; i < KIT_NAME - 1 && name[i]; i++)
        to[i] = name[i];
    to[i] = 0;
    if (!i)
        put_number(put_text(to, "KIT "), n + 1, 1);
}

static void save_found(void)
{
    uint32_t project = PROJECT();
    int active = active_kit(), i, k, others = 0;

    for (i = 0; i < found_count; i++) {
        int n = found[i];
        uint8_t *now = edited_kit(n), *saved = saved_kit(n);

        if (n == active) {
            SAVE_ACTIVE_KIT(project, n, 0);
            continue;
        }
        // Stock's call would also make this kit the active one, so its steps are done here.
        if (!now[0])
            kit_name((char *)now, n);
        for (k = 0; k < KIT_BYTES; k++)
            saved[k] = now[k];
        ((void (*)(uint32_t, int))VTABLE(slot_object(n), SLOT_CHANGED))(slot_object(n), 0);
        others = 1;
    }
    if (others)
        KITS_CHANGED(project);
}

// ---- boxes ----

static void show_box(uint32_t views, void *box)
{
    struct { void *object, *counts; } shared;

    SHARED_PTR_CTOR(&shared, box);
    SHOW_POPUP(views, &shared, 0);
    SHARED_PTR_RELEASE(&shared.counts);
}

static void show_message(uint32_t views, const char *text)
{
    uint32_t string;
    char allocator;
    void *box = (void *)MEM_NEW(POPUP_BYTES);

    if (!box)
        return;
    STRING_FROM_CSTR(&string, text, &allocator);
    POPUP_CTOR(box, &string);
    show_box(views, box);
    STRING_DTOR(&string);
}

static void show_saved(uint32_t views, int count)
{
    char text[24];

    put_text(put_number(text, count, 1), count == 1 ? " KIT SAVED!" : " KITS SAVED!");
    show_message(views, count ? text : "NO UNSAVED EDITS");
}

// ---- the question ----

#define ROWS 2                        // kits shown at once
#define UNANSWERED 1                  // the box went away without YES or NO

static uint32_t box_table[PROMPT_VTABLE_WORDS];
static void *question;                // the box while it is up
static int top;                       // the first kit shown
static int lost;
static struct { uint32_t functor[2], name; int slot; } save; // the project save that waits for the answer

static void finish(int yes)
{
    uint32_t functor[2] = { save.functor[0], save.functor[1] }, name = save.name;
    uint32_t views = *(const word *)functor[0];
    int count = found_count;

    save.functor[0] = 0;              // first: stock's save runs other handlers
    if (yes)
        save_found();
    SAVE_PROJECT(functor, &name, save.slot);
    STRING_DTOR(&name);
    if (yes)
        show_saved(views, count);
    SAVE_PROJECT_MANAGER(functor, functor, 3);
}

static int question_key(void *box, void *event)
{
    int32_t key = EVENT_KEY(event);
    int down = EVENT_PRESSED(event);

    if (box != question || !save.functor[0])
        return 1;
    if ((key == KEY_UP || key == KEY_DOWN) && down) {
        int to = top + (key == KEY_DOWN ? 1 : -1);

        if (to >= 0 && to + ROWS <= found_count) {
            top = to;
            VIEW_REDRAW((uint32_t)box);
        }
    } else if ((key == KEY_YES || key == KEY_NO) && down) {
        question = 0;
        PROMPT_CLOSE(box);
        finish(key == KEY_YES);
    }
    return 1;
}

static void question_delete(void *box)
{
    if (box == question) {
        question = 0;
        lost = UNANSWERED;
    }
    PROMPT_DELETE(box);
}

static int width(const char *text)
{
    const uint8_t *widths = FONT_WIDTHS(FONT_GLYPHS(FONT_BOX));
    int w = 0;

    for (; *text; text++)
        w += widths[(uint8_t)*text] + 1;
    return w - 1;
}

// "A02 +3": the first pattern that plays kit n, and how many more do.
static void kit_patterns(char *to, int n)
{
    int p, count = 0;

    *to = 0;
    for (p = 0; p < 128; p++)
        if (PATTERN_KIT(p) == n && !count++) {
            to[0] = 'A' + (p >> 4);
            put_number(to + 1, (p & 15) + 1, 2);
        }
    if (count > 1)
        put_number(put_text(to + 3, " +"), count - 1, 1);
}

// Rows from the display's top, as in stock's own lists: y = 63 - row at the bottom of a letter.
#define TEXT_Y(row) (59 - (row))

static void question_draw(void *box, void *bitmap)
{
    char text[40];
    int i;

    (void)box;
    FILL_RECT(bitmap, 5, 2, 121, 60, 0);
    FRAME_RECT(bitmap, 6, 3, 120, 59, 1);
    put_text(put_number(text, found_count, 1), found_count == 1 ? " KIT HAS UNSAVED EDITS" : " KITS HAVE UNSAVED EDITS");
    DRAW_TEXT(bitmap, FONT_BOX, 64, TEXT_Y(9), 2, "%s", text);
    FILL_RECT(bitmap, 12, 46, 114, 46, 1);
    for (i = 0; i < ROWS && top + i < found_count; i++) {
        int n = found[top + i], y = TEXT_Y(22 + 10 * i), right = found_count > ROWS ? 109 : 115;

        put_number(text, n + 1, 2);
        DRAW_TEXT(bitmap, FONT_BOX, 12, y, 0, "%s", text);
        kit_name(text, n);
        DRAW_TEXT(bitmap, FONT_BOX, n > 98 ? 28 : 24, y, 0, "%s", text);
        kit_patterns(text, n);
        DRAW_TEXT(bitmap, FONT_BOX, right - width(text), y, 0, "%s", text);
    }
    if (found_count > ROWS) {         // where in the list, at the right
        int room = 18, bar = room * ROWS / found_count < 3 ? 3 : room * ROWS / found_count;
        int from = (room - bar) * top / (found_count - ROWS);

        FILL_RECT(bitmap, 113, 43 - from - bar + 1, 114, 43 - from, 1);
    }
    FILL_RECT(bitmap, 12, 22, 114, 22, 1);
    DRAW_TEXT(bitmap, FONT_BOX, 64, TEXT_Y(48), 2, "%s", found_count == 1 ? "SAVE THIS KIT TOO? Y/N" : "SAVE THESE KITS TOO? Y/N");
}

static int asking(void)
{
    uint32_t slot = GLOBAL_SLOT;

    return slot > 3 || !core_store_get(STORE(save_kits_no_question), 0, slot);
}

// Stock's callback for a project save, with ours in front. Every way to save a project ends here.
void save_kits_project(void *functor, uint32_t *name, int slot)
{
    uint32_t title, empty[4] = { 0, 0, 0, 0 };
    char allocator;
    void *box;
    int i;

    if (save.functor[0] || !asking() || !find_unsaved() || !(box = (void *)MEM_NEW(PROMPT_BYTES))) {
        SAVE_PROJECT(functor, name, slot);
        return;
    }
    SAVE_PROJECT_MANAGER(save.functor, functor, 2);
    save.name = *name;                // moved out, as stock's callback does
    *name = EMPTY_STRING;
    save.slot = slot;
    top = 0;
    STRING_FROM_CSTR(&title, "SAVE KITS", &allocator);
    PROMPT_CTOR(box, &title, &title, empty, 0);
    STRING_DTOR(&title);
    for (i = 0; i < PROMPT_VTABLE_WORDS; i++)
        box_table[i] = PROMPT_VTABLE[i];
    box_table[2 + 1] = (uint32_t)question_delete;
    box_table[2 + 2] = (uint32_t)question_key;
    box_table[2 + 4] = (uint32_t)question_draw;
    *(word *)box = (uint32_t)(box_table + 2);
    question = box;
    show_box(*(const word *)save.functor[0], box);
}

// If something else closed the box, the project is still saved, as with NO.
void save_kits_tick(void)
{
    if (lost) {
        lost = 0;
        if (save.functor[0])
            finish(0);
    }
}

// ---- KIT menu: SAVE KIT (KIT) or (ALL) ----

static uint8_t all;
static void (*save_one)(void *);      // stock's, which opens the list of kits

static int row_manager(uint32_t *to, uint32_t *from, int operation)
{
    if (operation == 1 || operation == 2)
        *to = *from;
    return 0;
}

static void row_pick(void *function)
{
    uint32_t menu, views;
    int count;

    if (!all) {
        save_one(function);
        return;
    }
    menu = *(const word *)*(const word *)function;
    views = ((const word *)menu)[MENU_VIEWS];
    count = find_unsaved();
    save_found();
    show_saved(views, count);
    ((void (*)(uint32_t))VTABLE(menu, MENU_CLOSE))(menu);
}

static void row_change(uint32_t *function, int unused, int delta)
{
    (void)unused;
    if (delta) {
        all ^= 1;
        VIEW_REDRAW(*function + MENU_LIST);
    }
}

static void row_draw(void *function, int unused, void *bitmap, int x, int y)
{
    (void)function;
    (void)unused;
    DRAW_BITMAP(bitmap, (const void *)0x419f0668, x, y, 0);
    DRAW_ROW_TEXT(bitmap, FONT_ROW, x + 78, y + 2, 2, 0, "(ALL KITS)", "%s", all ? "(ALL)" : "(KIT)");
}

void save_kits_change_row(uint32_t *item, uint32_t menu)
{
    all = 0;
    save_one = (void (*)(void *))item[ITEM_PICK + 3];
    item[ITEM_PICK + 3] = (uint32_t)row_pick;
    item[ITEM_DRAW + 3] = (uint32_t)row_draw;
    item[ITEM_CHANGE] = menu;
    item[ITEM_CHANGE + 2] = (uint32_t)row_manager;
    item[ITEM_CHANGE + 3] = (uint32_t)row_change;
}

// ---- SEQUENCER CONFIG: ASK TO SAVE KITS ----

// The text comes back as an integer, in d0, where hooks.s reads it (gcc returns pointers in a0).
uint32_t save_kits_text(void)
{
    return (uint32_t)"ASK TO SAVE KITS";
}

static void set(uint32_t *menu, int on)
{
    uint32_t slot = GLOBAL_SLOT;

    if (slot < 4)
        core_store_set(STORE(save_kits_no_question), 0, slot, !on);
    VIEW_REDRAW(*menu + MENU_LIST);
}

static void pick(uint32_t *menu)
{
    set(menu, !asking());
}

// LEFT unchecks, RIGHT checks.
static void change(uint32_t *menu, int unused, int delta)
{
    (void)unused;
    if (delta)
        set(menu, delta > 0);
}

static void draw(void *function, int unused, void *canvas, int x, int y)
{
    (void)function;
    (void)unused;
    DRAW_BITMAP(canvas, CHECK_GLYPHS + (asking() ? 28 : 0), x + 11, y, 0);
}

const void *const save_kits_row[4] = {
    (const void *)save_kits_label, (const void *)pick, (const void *)draw, (const void *)change,
};
