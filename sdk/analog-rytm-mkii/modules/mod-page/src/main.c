// SPDX-License-Identifier: GPL-3.0-or-later
// Modulation Page for the Analog Rytm MKII: FUNC + FIX (stock's FIXED VELOCITY box) shows
// the active sound's four velocity mods and sets them; FUNC + FIX again, or RIGHT, does the
// same for its four aftertouch mods; FUNC + FIX once more closes the page, as on stock.
//
// Laid out as stock's MODULATION SETUP: LEVEL is the fixed velocity, as before, and on the
// aftertouch mods the pressure, drawn as an arrow that pushes a pad; knobs A..D
// pick each slot's parameter from stock's own list, E..H set the amounts. The mods are
// stock's, in the sound, written through stock's setters; nothing else is saved.
//
// Three words of the box's vtable are replaced: its key, its draw and its encoder. On the
// FX track, which has no such mods, the box is stock's.

#include "ar2-1.74.h"

#define SLOTS 4
#define SOUND_TRACKS 12
#define KNOB_LEVEL 8
#define ROW_COUNTS 6                    // encoder counts a line of the list
#define MARKED 30                       // UI ticks, about 50 ms each
#define PAD_X 9                         // the pad's middle, and how far it goes to each side
#define PAD_HALF 8
#define ARROW_ROWS 14
#define LIST_X 21
#define LIST_Y 9                        // rows 9..54, six lines. Not 10: that is how Accent Velocity knows its own
#define LIST_ROWS 46

typedef unsigned word_t;
typedef word_t (*fn0_t)(void);
typedef word_t (*fn1_t)(word_t);
typedef word_t (*fn2_t)(word_t, word_t);
typedef word_t (*fn3_t)(word_t, word_t, word_t);
typedef word_t (*picker_ctor_t)(word_t picker, int track, word_t params, int slot, int id, int slot2, int flags, int x, int w, int y, int h);
typedef void (*fillrect_t)(void *bmp, int x0, int y0, int x1, int y1, int colour);
typedef void (*text_t)(void *bmp, word_t font, int x, int y, int how, const char *fmt, ...);
typedef void (*dots_t)(void *bmp, int x, int y0, int y1, int on);
typedef word_t (*sprite_t)(word_t strip, int value, int round);
typedef void (*blit_t)(void *bmp, word_t picture, int x, int y, int centred);

#define METHOD(o, at) (*(word_t *)(*(word_t *)(o) + (at)))
#define SLOT_DEST(s, i) ((int)((fn2_t)METHOD(s, SLOTS_DEST))(s, i))
#define SLOT_AMOUNT(s, i) ((int)((fn2_t)METHOD(s, SLOTS_AMOUNT))(s, i))
#define TEXT ((text_t)TEXT_AT)

typedef struct { word_t object, count; } shared_t;

static signed char turned = -1;         // the slot whose amount turned last
static unsigned char marked;            // ticks its value stays inverted
static unsigned char touch;             // 0 the velocity mods, 1 the aftertouch mods
static unsigned char took_fix;          // FIX went down here, its release is ours too
static signed char list_knob = -1;      // the knob the counts below are of
static int list_counts;
static signed char pressed_track = -1;  // the track whose pressure LEVEL, UP or DOWN set last
static short pressed;                   // ... and to what
static unsigned char armed;             // FIX has been up since the box opened: a press now is a new one
static word_t shown;                    // what the box drew last

static const char name[SOUND_TRACKS][3] = { "BD", "SD", "RS", "CP", "BT", "LT", "MT", "HT", "CH", "OH", "CY", "CB" };

// ---------------------------------------------------------------- the sound

static word_t project(void)
{
    return ((fn0_t)PROJECT_SINGLETON_AT)();
}

static int active_track(void)
{
    return (int)((fn1_t)ACTIVE_TRACK_AT)(((fn1_t)SEQ_EDIT_AT)(project()));
}

static word_t slots_of(int track)
{
    word_t sound = ((fn2_t)KIT_TRACK_AT)(((fn1_t)PROJECT_KIT_AT)(project()), (word_t)track);
    return touch ? ((fn1_t)TOUCH_CONF_AT)(sound) + TOUCH_SET : ((fn1_t)VEL_CONF_AT)(sound) + VEL_SET;
}

static word_t params_of(int track)
{
    return ((fn2_t)KIT_PARAM_SET_AT)(((fn1_t)PROJECT_KIT_AT)(project()), (word_t)track);
}

static int dest_id(int track, word_t slots, int slot)
{
    word_t params = params_of(track);
    return (int)((fn2_t)METHOD(params, SET_ID_OF))(params, (word_t)SLOT_DEST(slots, slot));
}

static int fix_on(void)
{
    return ((fn1_t)FIXED_ON_AT)(((fn1_t)SEQ_EDIT_AT)(project())) & 255;
}

// 0 for AUTO.
static int fixed_velocity(void)
{
    return ((fn1_t)FIXED_VELOCITY_AT)(((fn1_t)SEQ_EDIT_AT)(project())) & 255;
}

// The active track's aftertouch, 0..32767.
static int pressure(int track)
{
    return (int)((fn2_t)PRESSURE_AT)(((fn0_t)SOUND_ENGINE_AT)(), (word_t)track);
}

static void press_by_hand(word_t view, int track, int steps)
{
    int value = pressure(track) + steps * 256;

    value = value < 0 || ((fn1_t)IS_KEY_HELD_AT)(KEY_FUNC) ? 0 : value > 32767 ? 32767 : value;
    ((fn3_t)SET_PRESSURE_AT)(((fn0_t)SOUND_ENGINE_AT)(), (word_t)track, (word_t)value);
    pressed_track = (signed char)track;
    pressed = (short)value;
    ((fn1_t)VIEW_CHANGED_AT)(view);
}

// Pressure set by hand ends with the page, unless a pad or MIDI has changed it since.
static void let_go(void)
{
    if (pressed_track >= 0 && pressure(pressed_track) == pressed)
        ((fn3_t)SET_PRESSURE_AT)(((fn0_t)SOUND_ENGINE_AT)(), (word_t)pressed_track, 0);
    pressed_track = -1;
}

// ---------------------------------------------------------------- the list

static word_t find_view(word_t vtable)
{
    word_t brain = *(volatile word_t *)BRAIN_AT, views = brain ? *(word_t *)(brain + BRAIN_VIEWS) : 0, node;
    int n;

    if (!views)
        return 0;
    for (node = *(word_t *)(views + MANAGER_LAST), n = 0; node && node != views + MANAGER_LIST && n < 32;
         node = *(word_t *)(node + 4), n++) {
        word_t v = *(word_t *)(node + 8);
        if (v && *(word_t *)v == vtable)
            return v;
    }
    return 0;
}

// The list, when it is this box's and not on its way out. The LFO page's DST list is the
// same view at the same height, further right (LFO RND's: at the left edge), and MODULATION
// SETUP's is at this x but lower: only the two together are this box's own.
static word_t our_list(void)
{
    word_t p = find_view(PICKER_VTABLE);
    return p && *(int *)(p + PICKER_X) == LIST_X && *(int *)(p + PICKER_Y) == LIST_Y && !*(char *)(p + PICKER_CLOSING) ? p : 0;
}

static void close_list(word_t picker, int keep)
{
    ((fn2_t)PICKER_CLOSE_AT)(picker, (word_t)keep);
}

// As MODULATION SETUP opens it (0x4004b950), above the footer instead of over it.
static void open_list(word_t view, int track, word_t slots, int slot)
{
    word_t p = ((fn1_t)MEM_NEW_AT)(PICKER_BYTES), *block, *kept;
    word_t function[4];
    shared_t shared;

    ((picker_ctor_t)PICKER_CTOR_AT)(p, track, params_of(track), slot, dest_id(track, slots, slot), slot, FLAG_MOD_DEST,
                                    LIST_X, 107, LIST_Y, LIST_ROWS);
    block = (word_t *)((fn1_t)MEM_NEW_AT)(16);
    block[0] = SHARED_BLOCK_VTABLE;
    block[1] = block[2] = 1;
    block[3] = p;
    kept = (word_t *)((fn1_t)MEM_NEW_AT)(8);
    kept[0] = (word_t)slot;
    kept[1] = slots;
    function[0] = (word_t)kept;
    function[1] = 0;
    function[2] = RESTORE_MANAGE_AT;
    function[3] = RESTORE_INVOKE_AT;
    ((fn2_t)PICKER_CALLBACK_AT)(p, (word_t)function);
    ((fn1_t)FUNCTION_DROP_AT)((word_t)function);
    shared.object = p;
    shared.count = (word_t)block;
    ((fn3_t)SHOW_VIEW_AT)(*(word_t *)(view + VIEW_MANAGER), (word_t)&shared, 0);
    ((fn1_t)SHARED_DROP_AT)((word_t)&shared.count);
}

// Stock hands the address of the answer over in a0.
static void destinations(shared_t *to, word_t params)
{
    __asm__ volatile ("move.l %2,-(%%sp)\n\tmove.l %1,-(%%sp)\n\tmove.l %0,%%a0\n\tjsr %c3\n\taddq.l #8,%%sp"
                      : : "d"(to), "d"(params), "d"(FLAG_MOD_DEST), "i"(DESTINATIONS_AT)
                      : "d0", "d1", "a0", "a1", "cc", "memory");
}

static void scroll(word_t picker, int track, word_t slots, int slot, int lines)
{
    word_t params = params_of(track);
    int id = dest_id(track, slots, slot), n, i;
    shared_t ids;

    destinations(&ids, params);
    if (ids.object) {
        const int *first = *(const int **)ids.object;
        n = *(const int **)(ids.object + 4) - first;
        for (i = 0; i < n && first[i] != id; i++)
            ;
        if (i == n)
            i = 0;
        i += lines;
        i = i < 0 ? 0 : i >= n ? n - 1 : i;
        if (n > 0) {
            id = first[i];
            ((fn3_t)METHOD(slots, SLOTS_SET_DEST))(slots, (word_t)slot, (word_t)id);
            ((fn3_t)PICKER_SELECT_AT)(picker, (word_t)id, (word_t)slot);
        }
    }
    ((fn1_t)SHARED_DROP_AT)((word_t)&ids.count);
}

// The list open on this slot; one that was open on another keeps what it showed.
static word_t list_on(word_t view, int track, word_t slots, int slot)
{
    word_t p = our_list();

    if (p && *(int *)(p + PICKER_SLOT) == slot)
        return p;
    if (p)
        close_list(p, 1);
    open_list(view, track, slots, slot);
    return our_list();
}

// ---------------------------------------------------------------- the box

// Reached through the view's second base, 4 bytes in, as stock's own thunk (0x40137edc) is.
int mod_page_enc(word_t base, char *ev)
{
    word_t view = base - 4;
    int knob = *(int *)(ev + ENC_KNOB), track = active_track(), slot = knob & 3;
    word_t slots, p;

    if (knob == KNOB_LEVEL && touch && track < SOUND_TRACKS) {
        press_by_hand(view, track, (int)((fn3_t)ENC_STEPS_AT)((word_t)ev, 1, 8));
        return 1;
    }
    if (knob < 0 || knob >= KNOB_LEVEL || track >= SOUND_TRACKS)
        return (int)((fn2_t)BOX_ENC_AT)(view, (word_t)ev);
    slots = slots_of(track);
    if (knob < SLOTS) {
        int lines;
        if (list_knob != knob) {
            list_knob = (signed char)knob;
            list_counts = 0;
        }
        list_counts += *(int *)(ev + ENC_COUNT);
        lines = list_counts / ROW_COUNTS;
        list_counts -= lines * ROW_COUNTS;
        p = list_on(view, track, slots, slot);
        if (p && lines)
            scroll(p, track, slots, slot, lines);
        marked = 0;
    } else {
        int steps = (int)((fn3_t)ENC_STEPS_AT)((word_t)ev, 1, 8);
        int amount = ((fn1_t)IS_KEY_HELD_AT)(KEY_FUNC) ? 0 : ((SLOT_AMOUNT(slots, slot) >> 8) + steps) * 256;
        p = our_list();
        if (p)
            close_list(p, 1);
        ((fn3_t)METHOD(slots, SLOTS_SET_AMOUNT))(slots, (word_t)slot, (word_t)amount);
        turned = (signed char)slot;
        marked = MARKED;
    }
    ((fn1_t)VIEW_CHANGED_AT)(view);
    return 1;
}

// The other kind of mods. A list left open gives its slot the old parameter back.
static void turn_page(word_t view, int to)
{
    word_t p = our_list();

    if (p)
        close_list(p, 0);
    let_go();
    touch = (unsigned char)to;
    marked = 0;
    ((fn1_t)VIEW_CHANGED_AT)(view);
}

// A push on A..D opens the list, and keeps its choice when it is open on that slot.
int mod_page_key(word_t view, char *ev)
{
    int key = *(int *)(ev + EV_KEY), slot = key - KEY_PUSH_A, flags = *(int *)(ev + EV_FLAGS), track = active_track();
    int press = (flags & FLAG_DOWN) && !(flags & FLAG_REPEAT);
    word_t p;

    if (key == KEY_FIX && took_fix && !press) {
        if (!(flags & FLAG_DOWN))
            took_fix = 0;
        return 1;
    }
    if (track >= SOUND_TRACKS)
        return (int)((fn2_t)BOX_KEY_AT)(view, (word_t)ev);
    if (key == KEY_LEFT || key == KEY_RIGHT) {
        if (press && touch != (key == KEY_RIGHT))
            turn_page(view, key == KEY_RIGHT);
        return 1;
    }
    if (touch && (key == KEY_UP || key == KEY_DOWN)) {
        if (flags & FLAG_DOWN)          // held, it goes on, as stock's fixed velocity does
            press_by_hand(view, track, key == KEY_UP ? 1 : -1);
        return 1;
    }
    if (key == KEY_FIX && press && !touch && !armed && ((fn1_t)IS_KEY_HELD_AT)(KEY_FUNC))
        return 1;                       // the press that opened the box
    if (key == KEY_FIX && press && !touch && ((fn1_t)IS_KEY_HELD_AT)(KEY_FUNC)) {
        turn_page(view, 1);
        took_fix = 1;
        return 1;
    }
    if (slot < 0 || slot >= SLOTS)
        return (int)((fn2_t)BOX_KEY_AT)(view, (word_t)ev);
    if (press) {
        p = our_list();
        if (p && *(int *)(p + PICKER_SLOT) == slot)
            close_list(p, 1);
        else
            list_on(view, track, slots_of(track), slot);
        ((fn1_t)VIEW_CHANGED_AT)(view);
    }
    return 1;
}

static void rect(void *bmp, int x0, int y0, int x1, int y1, int colour)
{
    ((fillrect_t)FILLRECT_AT)(bmp, x0, y0, x1, y1, colour);
}

// What the box shows, in one number.
static word_t state(int track)
{
    word_t s = (word_t)track * 2 + touch, slots;
    int i;

    if (track >= SOUND_TRACKS)
        return s;
    slots = slots_of(track);
    for (i = 0; i < SLOTS; i++)
        s = s * 31 + (word_t)SLOT_DEST(slots, i) * 257 + (word_t)SLOT_AMOUNT(slots, i);
    if (touch)
        return s * 31 + (word_t)(pressure(track) >> 8) * 2 + (marked != 0);
    s = s * 31 + (word_t)fixed_velocity();
    return s * 31 + (word_t)(fix_on() ? 2 : 0) + (marked != 0);
}

// A pad seen from above one corner, and an arrow over it, or pushing it down. Rows from the
// top here, turned over for rect().
static void row(void *bmp, int half, int y, int colour)
{
    rect(bmp, PAD_X - half, 63 - y, PAD_X + half, 63 - y, colour);
}

static void upright(void *bmp, int x, int y, int rows, int colour)
{
    rect(bmp, x, 63 - y - rows, x, 63 - y, colour);
}

static void draw_pad(void *bmp, int down)
{
    int top = down ? 34 : 32, thick = down ? 4 : 6, tip = down ? 36 : 29, x, y;

    for (y = 0; y < 9; y++)
        row(bmp, 2 * (y <= 4 ? y : 8 - y), top + y, 1);
    for (x = -PAD_HALF; x <= PAD_HALF; x++) {   // the lower edge of the two sides
        y = top + 8 - ((x < 0 ? -x : x) + 1) / 2 + thick;
        rect(bmp, PAD_X + x, 63 - y, PAD_X + x, 63 - y, 1);
    }
    upright(bmp, PAD_X - PAD_HALF, top + 4, thick, 1);
    upright(bmp, PAD_X, top + 8, thick, 1);
    upright(bmp, PAD_X + PAD_HALF, top + 4, thick, 1);
    for (y = 0; y < ARROW_ROWS; y++)            // a black rim, so it stands clear of the pad
        rect(bmp, PAD_X - (y < 4 ? y : 1) - 1, 63 - (tip - y) - 1, PAD_X + (y < 4 ? y : 1) + 1, 63 - (tip - y) + 1, 0);
    for (y = 0; y < ARROW_ROWS; y++)
        row(bmp, y < 4 ? y : 1, tip - y, 1);
}

// Rows are counted from the bottom, as stock's: the footer is 0..8, the header 55..63.
void mod_page_draw(word_t view, void *bmp)
{
    int track = active_track(), fixed = fixed_velocity(), i, x;
    word_t slots;

    shown = state(track);
    if (track >= SOUND_TRACKS) {
        ((fn2_t)BOX_DRAW_AT)(view, (word_t)bmp);
        return;
    }
    slots = slots_of(track);

    rect(bmp, 0, 55, 69, 63, 0);
    TEXT(bmp, TEXT_FONT, 2, 57, 0, "%s %s", name[track], touch ? "AFTERTOUCH" : "VELOCITY");
    for (i = 0; i < 3; i++) {           // an arrow to the other page
        int half = touch ? i : 2 - i, left = touch ? 66 : 65;
        rect(bmp, left + i, 59 - half, left + i, 59 + half, 1);
    }
    rect(bmp, 0, 55, 69, 63, -1);

    rect(bmp, 0, 9, 127, 54, 0);
    if (touch) {
        int now = pressure(track) >> 8;
        draw_pad(bmp, now > 0);
        TEXT(bmp, TEXT_FONT, now > 99 ? 9 : 8, 11, TEXT_CENTRED, "%d", now);
    } else {
        TEXT(bmp, TEXT_FONT, 9, 39, TEXT_CENTRED, "%s", "FIX");
        if (fix_on())
            rect(bmp, 1, 37, 17, 45, -1);
        ((blit_t)BLIT_AT)(bmp, ((sprite_t)SPRITE_AT)(FADER_STRIP, fixed << 8, 1), 1, 18, 0);
        if (fixed)
            TEXT(bmp, TEXT_FONT, 8, 11, TEXT_CENTRED, "%d", fixed);
        else
            TEXT(bmp, TEXT_FONT, 9, 11, TEXT_CENTRED, "%s", "AUTO");
    }
    for (i = 0; i <= SLOTS; i++)
        ((dots_t)DOTS_AT)(bmp, 20 + 26 * i, 10, 54, 1);
    for (i = 0, x = 33; i < SLOTS; i++, x += 26) {
        int amount = SLOT_AMOUNT(slots, i), id = dest_id(track, slots, i);
        word_t row = PARAM_TABLE + PARAM_ROW_BYTES * (word_t)(id >= 0 && id < PARAM_ROWS ? id : 0);
        TEXT(bmp, TEXT_FONT, x, 45, TEXT_CENTRED, "%s", (const char *)((fn1_t)CATEGORY_LABEL_AT)(*(word_t *)(row + ROW_CATEGORY)));
        TEXT(bmp, TEXT_FONT, x, 39, TEXT_CENTRED, "%s", *(const char **)(row + ROW_LABEL));
        ((blit_t)BLIT_AT)(bmp, ((sprite_t)SPRITE_AT)(DIAL_STRIP, ((amount / 2 + 16384) * 72 + 16256) / 32512 + 12, 0), x, 26, 1);
        TEXT(bmp, TEXT_FONT, x, 11, TEXT_CENTRED, "%d", amount / 256);
        if (marked && turned == i)
            rect(bmp, x - 8, 10, x + 8, 16, -1);
    }
}

// ev_tick, about 20 Hz: the marked's time, and a box that shows something old.
void mod_page_tick(char *ctrl)
{
    word_t view = find_view(BOX_VTABLE), p;

    if (!view) {
        let_go();
        marked = touch = took_fix = armed = 0;
        p = our_list();
        if (p)
            close_list(p, 0);           // the box went from under its list
        return;
    }
    if (!((fn1_t)IS_KEY_HELD_AT)(KEY_FIX))
        armed = 1;
    if (pressed_track >= 0 && pressed_track != active_track())
        let_go();
    if (marked)
        marked--;
    if (state(active_track()) != shown)
        ctrl[0x20] = 1;                 // compose the screen again
}
