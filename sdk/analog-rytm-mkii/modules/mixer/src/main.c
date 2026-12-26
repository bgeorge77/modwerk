// SPDX-License-Identifier: GPL-3.0-or-later
// Mixer for the Analog Rytm MKII: press PLAY MODE twice for a page that shows the eight
// voices at once, two rows of four under the knobs that move them. The LEVEL knob picks
// what the knobs set: LEV (the track level), AMP (the AMP page's VOL), PAN, DEL, REV and,
// on a set with a send effect, SEND.
//
// The page is drawn over the parameter page that is up and takes the knobs while it
// shows. It selects no track and changes no page: leaving it puts everything back as it
// was. Every value is stock's own, read and written through stock's setters, so the
// mixer keeps no copy and saves nothing of its own. It patches no stock instruction and
// does nothing in the audio block.

#include "ar2-1.74.h"
#include <analog-rytm-mk2/store.h>

typedef unsigned word_t;

#define TRACKS 12
#define SLOTS 8
#define FADER_STEPS 9

enum { ROW_LEV, ROW_AMP, ROW_PAN, ROW_DEL, ROW_REV, ROW_SEND, ROWS };
enum { BOTH, FIRST, SECOND, MODES };

typedef word_t (*fn0_t)(void);
typedef word_t (*fn1_t)(word_t);
typedef word_t (*fn2_t)(word_t, word_t);
typedef word_t (*fn4_t)(word_t, word_t, word_t, word_t);
typedef word_t (*set_value_t)(word_t set, int id, int value, int track, int a, int b);
typedef void (*fillrect_t)(void *bmp, int x0, int y0, int x1, int y1, int colour);
typedef void (*text_draw_t)(void *bmp, word_t font, int x, int y, int centred, int a5, const char *width, const char *fmt, ...);

#define IS_KEY_HELD(k) ((fn1_t)IS_KEY_HELD_AT)(k)

// The base's send bus keeps each sound's send in this field. A set without a send effect
// has no send bus: the name then points at the core's zero bytes (build.json lists it as
// weak), the SEND row is left out and nothing below touches the field.
extern char mw_send_send[];
extern char core_zero[];

static unsigned char open;              // the page is wanted
static unsigned char row;               // what the knobs set
static signed char slip[SLOTS];         // counts held back while a knob is pushed
static short under[SLOTS][ROWS][2];     // a pair on both: its two values, below 0 when run out (turn_both)
static unsigned char mode[SLOTS];       // a pair's knob: both tracks, the first, the second
static unsigned char no_tap;            // NO went down alone over the page: closes it if it comes up alone
static unsigned char swallow;           // PLAY MODE's release belongs to a press taken here
static unsigned char pushed;            // knob presses taken here, a bit each: their releases too
static unsigned char turned;            // ... turned while down: no click
static unsigned char level_down;        // LEVEL's push is down and may yet be a click
static signed char level_slip;          // ... and the counts it has slipped
static unsigned char hinted;            // reminders shown since power on, a bit each
static unsigned char hint;              // the reminder up now (HINT_LEVEL, HINT_PLAY_MODE), 0 none
static unsigned char hint_ticks;        // ... and how long it stays
static unsigned char dirty;             // ask for a redraw at the next tick
static unsigned last_hash;
static unsigned char val[TRACKS];        // the row's values as last read: what is drawn
static signed char lev[TRACKS];         // ... and the meters
static unsigned char fresh;             // val and lev hold the row as it is now
static unsigned char beat;              // ticks, for the meters' pace
static signed char acc_knob = -1;       // the knob whose counts are being gathered
static int acc;                         // ... and its counts short of a step

#define COUNTS 2                        // encoder counts a value step, as the base's SEND page
#define CLICK_SLACK 8                   // counts a pushed knob may slip and still be a click
#define METER_TICKS 2                   // ticks a meter reading: 10 a second
#define HINT_TICKS 20                   // a reminder stays a second
#define ROW_COUNTS 4                    // LEVEL counts a row

// The knobs A..H and the tracks under them: the pads' layout as far as two rows hold it.
static const signed char slot_track[SLOTS][2] = {
    { 4, -1 }, { 5, -1 }, { 8, 9 }, { 10, 11 },         // BT, LT, CH/OH, CY/CB
    { 0, -1 }, { 1, -1 }, { 2, 3 }, { 6, 7 },           // BD, SD, RS/CP, MT/HT
};
static const char track_name[TRACKS][3] = { "BD", "SD", "RS", "CP", "BT", "LT", "MT", "HT", "CH", "OH", "CY", "CB" };
static const char row_name[ROWS][5] = { "LEV", "AMP", "PAN", "DEL", "REV", "WID" };
static const unsigned char row_id[ROWS] = { 0, ID_VOL, ID_PAN, ID_DEL, ID_REV, 0 };

#ifdef MIXER_DEBUG
#define DBG ((volatile unsigned *)0x47fd0000)
#endif

// ---------------------------------------------------------------- stock's values

static word_t vcall(word_t obj, int off)
{
    return *(word_t *)(*(word_t *)obj + off);
}

static word_t kit(void)
{
    return ((fn0_t)PROJECT_SINGLETON_AT)() + PROJECT_KIT;
}

static int have_send(void)
{
    volatile word_t field = (word_t)mw_send_send, none = (word_t)core_zero;
    return field != none;
}

static int rows(void)
{
    return have_send() ? ROWS : ROW_SEND;
}

static word_t live_sound(int track)
{
    word_t acc = ((fn2_t)KIT_TRACK_SOUND_AT)(kit(), (word_t)track);
    return acc ? ((fn1_t)vcall(acc, ACC_LIVE_SOUND))(acc) : 0;
}

// A track's value on a row, 0..127.
static int value(int r, int track)
{
    int v;
    if (r == ROW_LEV)
        v = (short)((fn2_t)TRACK_LEVEL_GET_AT)(kit(), (word_t)track) >> 8;
    else if (r == ROW_SEND) {
        word_t live = have_send() ? live_sound(track) : 0;
        v = live ? (int)(core_store_get(STORE(mw_send_send), (void *)live, 0) & 127) : 0;
    } else {
        word_t set = ((fn2_t)KIT_PARAM_SET_AT)(kit(), (word_t)track);
        v = set ? (int)((fn2_t)vcall(set, SET_READ))(set, row_id[r]) >> 8 : 0;
    }
    return v < 0 ? 0 : v > 127 ? 127 : v;
}

static void set_value(int r, int track, int now, int v)
{
    v = v < 0 ? 0 : v > 127 ? 127 : v;
    if (v == now)
        return;
    if (r == ROW_LEV)
        ((fn4_t)TRACK_LEVEL_SET_AT)(kit(), (word_t)track, (word_t)(v << 8), 1);
    else if (r == ROW_SEND) {
        word_t acc, live;
        struct { word_t vtable; unsigned char kind; } info = { SOUND_CONFIG_CHANGED_VT, 1 };
        if (!have_send())
            return;
        acc = ((fn2_t)KIT_TRACK_SOUND_AT)(kit(), (word_t)track);
        live = acc ? ((fn1_t)vcall(acc, ACC_LIVE_SOUND))(acc) : 0;
        if (!live)
            return;
        core_store_set(STORE(mw_send_send), (void *)live, 0, (unsigned)v);
        ((fn2_t)vcall(acc, ACC_CONFIG_CHANGED))(acc, (word_t)&info);   // stock's notice: the sound is saved
    } else {
        word_t set = ((fn2_t)KIT_PARAM_SET_AT)(kit(), (word_t)track);
        if (set)
            ((set_value_t)SET_VALUE_AT)(set, row_id[r], v << 8, track, 1, 1);
    }
}

// A voice's level for the meter, 0..FADER_STEPS: stock's own pad light, the running mean of
// the voice's square, by its size in bits.
static int meter(int track)
{
    unsigned v = ((volatile unsigned *)PAD_GLOW_AT)[track], bits = 0;
    int h;
    while (v) {
        bits++;
        v >>= 1;
    }
    h = ((int)bits - METER_FLOOR) / METER_BITS_A_STEP;
    return h < 0 ? 0 : h > FADER_STEPS ? FADER_STEPS : h;
}

// A track's meter column, 0..FADER_STEPS, or -1 for the blink: nothing heard, but the pad
// is in its trig flash (a track turned all the way down that still gets trigs).
static int level(int track)
{
    int h = meter(track);
    char *flash = *(char *volatile *)PAD_FLASH_AT;
#ifdef MIXER_TEST_BLINK
    h = 0;
#endif
    if (!h && flash && *(volatile int *)(flash + PAD_FLASH_COUNTS + 4 * track) > 0)
        return -1;
    return h;
}

// ---------------------------------------------------------------- is the page in sight

// Stock's views over a parameter page that leave it drawn (the machine guide's list), and
// the page views themselves. Anything else on the stack is a menu, a popup or another
// screen: the mixer then neither draws nor takes a knob, and shows again once it is gone.
static const unsigned through[] = { THROUGH_VIEWS };

static int in_sight(void)
{
    word_t brain = *(volatile word_t *)BRAIN_AT, views = brain ? *(word_t *)(brain + BRAIN_VIEWS) : 0, node;
    int n, i, k = 0, edit = 0;
    if (!views)
        return 0;
    for (node = *(word_t *)(views + MANAGER_LAST), n = 0; node && node != views + MANAGER_LIST && n < 32;
         node = *(word_t *)(node + 4), n++) {
        word_t view = *(word_t *)(node + 8), vt;
        if (!view)
            continue;
        vt = *(word_t *)view;
#ifdef MIXER_DEBUG
        if (k < 12) DBG[4 + k] = vt;
#endif
        k++;
        if (vt == SCENE_VIEW || vt == PERFORMANCE_VIEW)
            edit = 1;
        for (i = 0; i < (int)(sizeof through / sizeof *through); i++)
            if (through[i] == vt)
                break;
        if (i == (int)(sizeof through / sizeof *through)
            && vt != PAGE_HELD_VIEW && *(word_t *)(vt + 4) != PAGE_HELD_SECOND)
            return 0;                   // PAGE held keeps the mixer: its knobs ride a roll
    }
#ifdef MIXER_DEBUG
    DBG[3] = (unsigned)k;
    { int j = k; while (j < 12) DBG[4 + j++] = 0; }
#endif
    if (edit)
        for (i = 0; i < TRACKS; i++)
            if (IS_KEY_HELD(KEY_PAD_FIRST + i))
                return 0;               // the knobs are the scene's or the macro's
    return k > 0 && n < 32;             // an empty or endless stack is no page
}

static int up(void)
{
    return open && in_sight();
}

// ---------------------------------------------------------------- keys and knobs

static int is_pair(int slot)
{
    return slot_track[slot][1] >= 0;
}

// A pair on both moves as one fader with the gap between its two tracks kept. Up, it stops
// when the louder is full. Down, the quieter runs out first and the louder goes on to
// nothing; `under` remembers how far below nothing each would be, so that turning back up
// brings the louder in first and the quieter in at its gap. That memory holds only while
// both tracks still read what this left them at: any other change to either starts afresh.
// It is not saved. PAN has no nothing to run to: there the pair stops when either is at an end.
static void turn_both(int slot, int steps)
{
    int a = slot_track[slot][0], b = slot_track[slot][1];
    int now_a = value(row, a), now_b = value(row, b);
    int va = under[slot][row][0], vb = under[slot][row][1], hi, lo;
    if ((va < 0 ? 0 : va) != now_a || (vb < 0 ? 0 : vb) != now_b) {
        va = now_a;
        vb = now_b;
    }
    hi = va > vb ? va : vb;
    lo = va > vb ? vb : va;
    if (steps > 127 - hi)
        steps = 127 - hi;
    if (steps < -(row == ROW_PAN ? lo : hi))
        steps = -(row == ROW_PAN ? lo : hi);
    va += steps;
    vb += steps;
    under[slot][row][0] = (short)va;
    under[slot][row][1] = (short)vb;
    set_value(row, a, now_a, va);
    set_value(row, b, now_b, vb);
}

static void turn(int slot, int steps)
{
    int a = slot_track[slot][0], b = slot_track[slot][1], m = is_pair(slot) ? mode[slot] : FIRST;
    int v;
    if (m == BOTH)
        turn_both(slot, steps);
    else {
        v = value(row, m == SECOND ? b : a);
        set_value(row, m == SECOND ? b : a, v, v + steps);
    }
    fresh = 0;
}

enum { HINT_LEVEL = 1, HINT_PLAY_MODE = 2 };

// The two ways in each remind of themselves once after power on, for a second, the first
// time their control is touched without opening the page.
static void remind(int which)
{
    if (open || (hinted & which))
        return;
    hinted |= (unsigned char)which;
    hint = (unsigned char)which;
    hint_ticks = HINT_TICKS;
    dirty = 1;
}

static void toggle(void)
{
    open = !open;
    hint = 0;
    fresh = 0;
    dirty = 1;
}

// No FUNC, YES, TRIG key or pad is down: a key pressed now is pressed alone.
static int alone(void)
{
    int i;
    if (IS_KEY_HELD(KEY_FUNC) || IS_KEY_HELD(KEY_YES))
        return 0;
    for (i = 0; i < 16; i++)
        if (IS_KEY_HELD(i))
            return 0;
    for (i = 0; i < TRACKS; i++)
        if (IS_KEY_HELD(KEY_PAD_FIRST + i))
            return 0;
    return 1;
}

// ev_key. PLAY MODE pressed twice opens the page; pressed once more it closes. A page key
// or FX closes it and does what it always does.
int mixer_key(void *brain, char *ev)
{
    int key = *(int *)(ev + EV_KEY), flags = *(int *)(ev + EV_FLAGS);
    int down = flags & FLAG_DOWN, repeat = flags & FLAG_REPEAT;
    (void)brain;
    // NO leaves the page, as it leaves stock's windows: a tap of NO alone, with the page in
    // sight (a menu or popup over it takes its own NO first). Stock keeps the key, so NO
    // held with another key stays whatever stock makes of it.
    if (key == KEY_NO) {
        if (down && !repeat)
            no_tap = (unsigned char)(up() && alone());
        else if (!down) {
            if (no_tap && up())
                toggle();
            no_tap = 0;
        }
        return 0;
    }
    if (down && !repeat)
        no_tap = 0;                     // another key under NO: a combination
    if (key == KEY_PLAY_MODE) {
        if (!down || repeat) {
            if (!swallow)
                return 0;
            if (!down)
                swallow = 0;
            return 1;
        }
        if (IS_KEY_HELD(KEY_FUNC) || IS_KEY_HELD(KEY_YES) || IS_KEY_HELD(KEY_NO))
            return 0;                   // stock's kit menu, save and reload
        if (open ? in_sight() : (flags & FLAG_DOUBLE) && in_sight()) {
            hinted |= HINT_PLAY_MODE;   // found: no reminder needed
            toggle();
            swallow = 1;
            return 1;
        }
        if (in_sight())
            remind(HINT_PLAY_MODE);
        return 0;
    }
    // A push of LEVEL with no turn opens and closes the page. Stock keeps the key (a push
    // with a turn is its bigger steps), so the press and release pass through.
    if (key == KEY_PUSH_LEVEL) {
        if (down && !repeat) {
            level_down = !IS_KEY_HELD(KEY_FUNC) && !IS_KEY_HELD(KEY_YES) && !IS_KEY_HELD(KEY_NO) && in_sight();
            level_slip = 0;
        } else if (!down) {
            if (level_down && in_sight()) {
                hinted |= HINT_LEVEL;
                toggle();
            }
            level_down = 0;
        }
        return 0;
    }
    // A knob press taken here keeps its release, whatever has happened to the page since:
    // stock never gets a release without its press. Only on the page in sight is it a click.
    if (key >= KEY_PUSH_A && key < KEY_PUSH_A + SLOTS && (pushed & 1 << (key - KEY_PUSH_A)) && !(down && !repeat)) {
        int slot = key - KEY_PUSH_A, bit = 1 << slot;
        if (!down) {
            pushed &= (unsigned char)~bit;
            if (!(turned & bit) && is_pair(slot) && up()) {     // a click: both, the first, the second
                mode[slot] = (unsigned char)((mode[slot] + 1) % MODES);
                dirty = 1;
            }
        }
        return 1;
    }
    if (!open)
        return 0;
    if ((key >= KEY_PAGE_FIRST && key <= KEY_PAGE_LAST) || key == KEY_FX) {
        if (down && !repeat && in_sight()) {
            open = 0;
            dirty = 1;
        }
        return 0;
    }
    if (key >= KEY_PUSH_A && key < KEY_PUSH_A + SLOTS) {
        int slot = key - KEY_PUSH_A, bit = 1 << slot;
        if (down && !repeat) {
            if (!in_sight())
                return 0;
            pushed |= (unsigned char)bit;
            turned &= (unsigned char)~bit;
            slip[slot] = 0;
            return 1;
        }
        return 0;                       // a release or repeat whose press was stock's
    }
    return 0;
}

// ev_enc. A..H move their voices; LEVEL steps through the rows.
int mixer_enc(void *brain, char *ev)
{
    int knob = *(int *)(ev + ENC_KNOB), count = *(int *)(ev + ENC_COUNT), steps;
    (void)brain;
    // LEVEL pushed: a few slipped counts are dropped so that the push stays a click; a real
    // turn ends the click and goes where it always does.
    if (knob == ENC_LEVEL && level_down) {
        level_slip = (signed char)(level_slip + count);
        if (level_slip > -CLICK_SLACK && level_slip < CLICK_SLACK)
            return 1;
        level_down = 0;
    }
    if (!up()) {
        if (knob == ENC_LEVEL && !open && in_sight())
            remind(HINT_LEVEL);
        return 0;
    }
    if (knob != ENC_LEVEL && (knob < 0 || knob >= SLOTS))
        return 0;
    // A finger pushing a knob also nudges it. Up to CLICK_SLACK counts are held back while
    // it is down: dropped if it comes up (a click), played once it has clearly turned.
    if (knob != ENC_LEVEL && (pushed & 1 << knob) && !(turned & 1 << knob)) {
        slip[knob] = (signed char)(slip[knob] + count);
        if (slip[knob] > -CLICK_SLACK && slip[knob] < CLICK_SLACK)
            return 1;
        turned |= (unsigned char)(1 << knob);
        count = slip[knob];
    }
    if (knob != acc_knob) {
        acc_knob = (signed char)knob;
        acc = 0;
    }
    acc += count;
    steps = acc / (knob == ENC_LEVEL ? ROW_COUNTS : COUNTS);
    acc -= steps * (knob == ENC_LEVEL ? ROW_COUNTS : COUNTS);
    if (knob == ENC_LEVEL) {
        int r = row + (steps > 0) - (steps < 0);
        row = (unsigned char)(r < 0 ? 0 : r >= rows() ? rows() - 1 : r);
        fresh = 0;
    } else {
        if (steps)
            turn(knob, steps);
    }
    if (steps)
        dirty = 1;
    return 1;
}

// Reads the row once for the tick's compare and the draw. The meters only when asked: they
// move all the time while a pattern plays, and each move is a whole screen composed again.
static void read_row(int meters)
{
    int t;
    for (t = 0; t < TRACKS; t++) {
        val[t] = (unsigned char)value(row, t);
        if (row > ROW_AMP)
            lev[t] = 0;
        else if (meters || !fresh)
            lev[t] = (signed char)level(t);
    }
    fresh = 1;
}

// What the page shows, in one number: a redraw only when it changes, as stock's pages do.
static unsigned shown(void)
{
    unsigned h = row;
    int s, t;
    for (s = 0; s < SLOTS; s++)
        h = h * 31 + mode[s];
    for (t = 0; t < TRACKS; t++)
        h = (h * 131 + val[t]) * 11 + (unsigned)(lev[t] + 1);
    return h;
}

// ev_tick, about 20 Hz. The meters are read every METER_TICKS-th.
void mixer_tick(char *ctrl)
{
    if (hint && !--hint_ticks) {
        hint = 0;
        dirty = 1;
    }
    if (!open) {
        if (dirty)
            ctrl[0x20] = 1;             // closed: stock's page, drawn clean
        dirty = 0;
#ifdef MIXER_DEBUG
        DBG[1] = (unsigned)row << 16 | (unsigned)have_send() << 8 | (unsigned)in_sight();
        DBG[2] = (unsigned)mode[2] << 24 | (unsigned)mode[3] << 16 | (unsigned)mode[6] << 8 | mode[7];
        DBG[3] = pushed;
#endif
        return;
    }
    if (row >= rows())
        row = 0;
    if (in_sight()) {
        unsigned h;
        read_row(++beat % METER_TICKS == 0);
        h = shown();
        if (h != last_hash || dirty)
            ctrl[0x20] = 1;
        last_hash = h;
    }
    dirty = 0;
#ifdef MIXER_DEBUG
    DBG[0] = 0x4d495831;
    DBG[1] = (unsigned)open << 24 | (unsigned)row << 16 | (unsigned)have_send() << 8 | (unsigned)in_sight();
    DBG[2] = (unsigned)mode[2] << 24 | (unsigned)mode[3] << 16 | (unsigned)mode[6] << 8 | mode[7];
    { int t; for (t = 0; t < TRACKS; t++) { DBG[16 + t] = val[t]; DBG[32 + t] = ((volatile unsigned *)PAD_GLOW_AT)[t]; DBG[48 + t] = (unsigned)level(t); }
    { char *f = *(char *volatile *)PAD_FLASH_AT; int t; DBG[60] = (unsigned)f; for (t = 0; f && t < TRACKS; t++) DBG[64 + t] = *(volatile unsigned *)(f + PAD_FLASH_COUNTS + 4 * t); } }
#endif
}

// ---------------------------------------------------------------- drawing: y counts down from the top row (0) here

static void *g_bmp;
static unsigned *g_words;
static int g_w, g_h, g_stride;

static void px(int x, int y, int on)
{
    int r = 63 - y;
    unsigned *w, b;
    if (x < 0 || x >= g_w || x >= 128 || r < 0 || r >= g_h || y < 0)
        return;
    w = g_words + x * g_stride + (r >> 5);
    b = 0x80000000u >> (r & 31);
    if (on) *w |= b;
    else *w &= ~b;
}

static void rect(int x0, int y0, int x1, int y1, int on)
{
    ((fillrect_t)FILLRECT_AT)(g_bmp, x0, 63 - y1, x1, 63 - y0, on);
}

// Stock's fill with a colour below 0 turns each pixel over.
static void flip(int x0, int y0, int x1, int y1)
{
    rect(x0, y0, x1, y1, -1);
}

// Stock's label font, white: t's bottom row at y, centred on x or starting there.
static void text(int x, int y, int centred, const char *t)
{
    word_t font = ((fn1_t)TEXT_FONT_AT)(TEXT_CTX_AT);
    ((text_draw_t)TEXT_DRAW_AT)(g_bmp, font, x, 63 - y, centred, 0, t, "%s", t);
}

// Stock's VOL fader, 13 high and w wide (9, or 7 for a pair's two), its top left corner at
// x, top: filled from the bottom, a meter on its right, or the blink at the meter's foot.
static void fader(int x, int top, int w, int v, int level)
{
    int n = (v * FADER_STEPS + 63) / 127, k, r = x + w - 1, mx = r + 2, mw = w > 7 ? 1 : 0;
    rect(x, top, r, top, 1);
    rect(x, top + 12, r, top + 12, 1);
    rect(x, top, x, top + 12, 1);
    rect(r, top, r, top + 12, 1);
    if (n)
        rect(x + 2, top + 11 - n, r - 2, top + 10, 1);
    for (k = n + (n & 1); k < FADER_STEPS; k += 2) {
        px(x + 2, top + 10 - k, 1);
        px(r - 2, top + 10 - k, 1);
    }
    if (level > 0)
        rect(mx, top + 11 - level, mx + mw, top + 10, 1);
    else if (level < 0)                 // the blink
        rect(mx, top + 9, mx + mw, top + 10, 1);
}

// Stock's PAN picture, 17 x 11: the marker where the knob's track sits, a tick under the
// line for a pair's other track.
static void pan(int x, int top, int v, int other)
{
    int i, m = x + 8 + (v - 64) * 8 / 64;
    rect(x, top + 5, x + 16, top + 5, 1);
    for (i = 0; i <= 16; i += 2) {
        px(x + i, top + 1, 1);
        px(x + i, top + 9, 1);
    }
    rect(m, top, m, top + 10, 1);
    if (other >= 0) {
        m = x + 8 + (other - 64) * 8 / 64;
        rect(m, top + 7, m, top + 8, 1);
    }
}

static void draw_page(void *bmp)
{
    char *b = (char *)bmp, name[8];
    int s, i, n = rows(), r = row < n ? row : 0, x;

    g_bmp = bmp;
    g_w = *(int *)(b + 4);
    g_h = *(int *)(b + 8);
    g_stride = *(int *)(b + 12);
    g_words = *(unsigned **)(b + 16);
    rect(0, 9, 127, 54, 0);                     // stock's header and footer stay
    for (s = 0; s < SLOTS; s++) {
        int col = s & 3, top = s < 4 ? 11 : 33, label = s < 4 ? 30 : 52;
        int a = slot_track[s][0], c = slot_track[s][1], m = c < 0 ? FIRST : mode[s];
        char *p = name;
        if (r == ROW_PAN)
            pan(32 * col + 8, top + 1, val[m == SECOND ? c : a], c < 0 ? -1 : val[m == SECOND ? a : c]);
        else if (c >= 0) {              // a pair always shows both; the label says which the knob moves
            fader(32 * col + 7, top, 7, val[a], lev[a]);
            fader(32 * col + 20, top, 7, val[c], lev[c]);
        } else
            fader(32 * col + 12, top, 9, val[a], lev[a]);
        // A pair's label keeps its place: CH/OH, CH/--, --/OH.
        if (m == SECOND) { *p++ = '-'; *p++ = '-'; }
        else { *p++ = track_name[a][0]; *p++ = track_name[a][1]; }
        if (c >= 0) {
            *p++ = '/';
            if (m == FIRST) { *p++ = '-'; *p++ = '-'; }
            else { *p++ = track_name[c][0]; *p++ = track_name[c][1]; }
        }
        *p = 0;
        text(32 * col + 16, label, 1, name);
    }
    // The footer's left box, where stock shows the active track's level: the row's name
    // and a dot a row, the row's own filled.
    rect(0, 55, 47, 63, 0);
    text(2, 61, 0, row_name[r]);
    x = row_name[r][3] ? 22 : 19;
    for (i = 0; i < n; i++, x += n > 5 ? 4 : 5) {
        if (i == r)
            rect(x, 58, x + 2, 60, 1);
        else
            px(x + 1, 59, 1);
    }
    flip(0, 55, 47, 63);
}

// A reminder: stock's label font in a framed box over the middle of the page.
static void draw_hint(void *bmp)
{
    char *b = bmp;
    int top = hint == HINT_LEVEL ? 22 : 18, bottom = hint == HINT_LEVEL ? 42 : 46;
    g_bmp = bmp;
    g_w = *(int *)(b + 4);
    g_h = *(int *)(b + 8);
    g_stride = *(int *)(b + 12);
    g_words = *(unsigned **)(b + 16);
    rect(14, top, 113, bottom, 0);
    rect(15, top + 1, 112, top + 1, 1);
    rect(15, bottom - 1, 112, bottom - 1, 1);
    rect(15, top + 1, 15, bottom - 1, 1);
    rect(112, top + 1, 112, bottom - 1, 1);
    if (hint == HINT_LEVEL) {
        text(64, 31, 1, "PUSH LEVEL");
        text(64, 38, 1, "FOR MIXER");
    } else {
        text(64, 27, 1, "DOUBLE-TAP");
        text(64, 34, 1, "PLAY MODE");
        text(64, 41, 1, "FOR MIXER");
    }
}

// ev_draw, after each compose.
void mixer_draw(void *bmp, void *ctrl)
{
    (void)ctrl;
    if (up()) {
        if (!fresh)
            read_row(1);
        draw_page(bmp);
    } else if (hint && !open && in_sight())
        draw_hint(bmp);
}
