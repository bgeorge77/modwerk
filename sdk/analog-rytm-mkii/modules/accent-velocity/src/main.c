// SPDX-License-Identifier: GPL-3.0-or-later
// Accent Velocity for the Analog Rytm MKII: the ACCENT box (FUNC + BANK F) also shows
// the active sound's four velocity mods and sets them.
//
// Laid out as stock's MODULATION SETUP: LEVEL is the accent amount, as before; knobs
// A..D pick each slot's parameter from stock's own list, E..H set the amounts. The mods
// are stock's, in the sound, written through stock's setters; nothing else is saved.
//
// An accent adds to a trig's velocity, up to 127, and the mods follow the sum. While an
// amount turns, the header says what a plain hit and an accented one get.
//
// Three words of the box's vtable are replaced: its key, its draw and its encoder. On the
// FX track, which has no velocity mods, the box is stock's.

#include "ar2-1.74.h"

#define SLOTS 4
#define SOUND_TRACKS 12
#define KNOB_LEVEL 8
#define ROW_COUNTS 6                    // encoder counts a line of the list
#define READOUT 30                      // UI ticks, about 50 ms each
#define LIST_X 21
#define LIST_Y 10                       // the list covers rows 10..54, six lines
#define LIST_ROWS 45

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
static unsigned char readout;           // ticks its readout stays
static signed char list_knob = -1;      // the knob the counts below are of
static int list_counts;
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
    return ((fn1_t)VEL_CONF_AT)(((fn2_t)KIT_TRACK_AT)(((fn1_t)PROJECT_KIT_AT)(project()), (word_t)track)) + VEL_SET;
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

// The velocity the track's trigs start from.
static int trig_velocity(int track)
{
    word_t t = ((fn2_t)PATTERN_TRACK_AT)(((fn1_t)PATTERN_AT)(project()), (word_t)track);
    const signed char *data = (const signed char *)((fn1_t)METHOD(t, TRACK_FLAGS))(t);
    return data ? data[TRACK_VELOCITY] : 100;
}

// What a hit of this velocity gets of an amount, as the engine scales it: all of it at 127.
static int given(int amount, int velocity)
{
    int v = velocity >= 127 ? 128 : velocity, x = amount * v;
    return x < 0 ? -((-x + 64) >> 7) : (x + 64) >> 7;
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

// Reached through the view's second base, 4 bytes in, as stock's own thunk (0x400421b4) is.
int accent_velocity_enc(word_t base, char *ev)
{
    word_t view = base - 4;
    int knob = *(int *)(ev + ENC_KNOB), track = active_track(), slot = knob & 3;
    word_t slots, p;

    if (knob < 0 || knob >= KNOB_LEVEL || track >= SOUND_TRACKS)
        return (int)((fn2_t)ACCENT_ENC_AT)(view, (word_t)ev);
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
        readout = 0;
    } else {
        int steps = (int)((fn3_t)ENC_STEPS_AT)((word_t)ev, 1, 8);
        int amount = ((fn1_t)IS_KEY_HELD_AT)(KEY_FUNC) ? 0 : ((SLOT_AMOUNT(slots, slot) >> 8) + steps) * 256;
        p = our_list();
        if (p)
            close_list(p, 1);
        ((fn3_t)METHOD(slots, SLOTS_SET_AMOUNT))(slots, (word_t)slot, (word_t)amount);
        turned = (signed char)slot;
        readout = READOUT;
    }
    ((fn1_t)VIEW_CHANGED_AT)(view);
    return 1;
}

// A push on A..D opens the list, and keeps its choice when it is open on that slot.
int accent_velocity_key(word_t view, char *ev)
{
    int slot = *(int *)(ev + EV_KEY) - KEY_PUSH_A, flags = *(int *)(ev + EV_FLAGS), track = active_track();
    word_t p;

    if (slot < 0 || slot >= SLOTS || track >= SOUND_TRACKS)
        return (int)((fn2_t)ACCENT_KEY_AT)(view, (word_t)ev);
    if ((flags & FLAG_DOWN) && !(flags & FLAG_REPEAT)) {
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
static word_t state(word_t view, int track)
{
    word_t s = (word_t)track, slots;
    int i;

    if (track >= SOUND_TRACKS)
        return s;
    slots = slots_of(track);
    for (i = 0; i < SLOTS; i++)
        s = s * 31 + (word_t)SLOT_DEST(slots, i) * 257 + (word_t)SLOT_AMOUNT(slots, i);
    s = s * 31 + ((fn1_t)ACCENT_GET_AT)(view);
    return s * 31 + (readout ? (word_t)trig_velocity(track) + 1 : 0);
}

// Rows are counted from the bottom, as stock's: the footer is 0..8, the header 55..63.
void accent_velocity_draw(word_t view, void *bmp)
{
    int track = active_track(), accent, i, x;
    word_t slots;

    shown = state(view, track);
    if (track >= SOUND_TRACKS) {
        ((fn2_t)ACCENT_DRAW_AT)(view, (word_t)bmp);
        return;
    }
    slots = slots_of(track);
    accent = (int)((fn1_t)ACCENT_GET_AT)(view);

    rect(bmp, 0, 55, 69, 63, 0);
    if (readout) {
        int amount = SLOT_AMOUNT(slots, turned) / 256, velocity = trig_velocity(track);
        int accented = given(amount, velocity + (accent >> 8));
        TEXT(bmp, TEXT_FONT, 2, 57, 0, accented <= -100 ? "HIT%d ACC%d" : "HIT %d ACC %d", given(amount, velocity), accented);
    } else {
        TEXT(bmp, TEXT_FONT, 2, 57, 0, "%s ACCENT", name[track]);
    }
    rect(bmp, 0, 55, 69, 63, -1);

    rect(bmp, 0, 9, 127, 54, 0);
    TEXT(bmp, TEXT_FONT, 9, 39, TEXT_CENTRED, "%s", "ACC");
    ((blit_t)BLIT_AT)(bmp, ((sprite_t)SPRITE_AT)(FADER_STRIP, accent, 1), 1, 18, 0);
    TEXT(bmp, TEXT_FONT, 8, 11, TEXT_CENTRED, "%d", accent >> 8);
    for (i = 0; i <= SLOTS; i++)
        ((dots_t)DOTS_AT)(bmp, 20 + 26 * i, 10, 54, 1);
    for (i = 0, x = 33; i < SLOTS; i++, x += 26) {
        int amount = SLOT_AMOUNT(slots, i), id = dest_id(track, slots, i);
        word_t row = PARAM_TABLE + PARAM_ROW_BYTES * (word_t)(id >= 0 && id < PARAM_ROWS ? id : 0);
        TEXT(bmp, TEXT_FONT, x, 45, TEXT_CENTRED, "%s", (const char *)((fn1_t)CATEGORY_LABEL_AT)(*(word_t *)(row + ROW_CATEGORY)));
        TEXT(bmp, TEXT_FONT, x, 39, TEXT_CENTRED, "%s", *(const char **)(row + ROW_LABEL));
        ((blit_t)BLIT_AT)(bmp, ((sprite_t)SPRITE_AT)(DIAL_STRIP, ((amount / 2 + 16384) * 72 + 16256) / 32512 + 12, 0), x, 26, 1);
        TEXT(bmp, TEXT_FONT, x, 11, TEXT_CENTRED, "%d", amount / 256);
        if (readout && turned == i)
            rect(bmp, x - 8, 10, x + 8, 16, -1);
    }
}

// ev_tick, about 20 Hz: the readout's time, and a box that shows something old.
void accent_velocity_tick(char *ctrl)
{
    word_t view = find_view(ACCENT_VTABLE), p;

    if (!view) {
        readout = 0;
        p = our_list();
        if (p)
            close_list(p, 0);           // the box went from under its list
        return;
    }
    if (readout)
        readout--;
    if (state(view, active_track()) != shown)
        ctrl[0x20] = 1;                 // compose the screen again
}
