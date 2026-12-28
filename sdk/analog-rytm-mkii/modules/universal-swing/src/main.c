// SPDX-License-Identifier: GPL-3.0-or-later
// Universal Swing for the Analog Rytm MKII: the SWING window (FUNC + BANK G) as one groove
// of 16 steps, repeated over the pattern and the same for every track. A step can follow
// the knob (stock's even steps do to begin with) and can have a shift of its own; the two
// add up. The knob moves in half percents, late or early. The pads and FX say, and switch,
// which tracks take part.
//
// The groove is kept with the pattern in the base's mod storage. A pattern without one plays,
// untouched, as on stock. Stock's own swing amount and swing trigs are kept at the nearest
// they can play, for a build without this module. UNIVERSAL SWING in SEQUENCER CONFIG turns
// all of it off: the window and the timing are stock's then, and the groove stays stored.

#include "analog-rytm-mk2/store.h"
#include "ar2-1.74.h"

STORE_FIELD(universal_swing_off);       // global, 1 bit: 0 = on, the default
STORE_FIELD(universal_swing_step);      // track, 8 bits: see "as it is kept"
STORE_FIELD(universal_swing_rest);      // pattern, 32 bits

#define TRACKS 13                       // the twelve voices and FX
#define FX 12
#define VOICES 12
#define STEPS 64
#define GROOVE 16                       // steps in a groove
#define OWN_MAX 23                      // 1/384 notes either way, as stock's micro timing
#define KNOB_MAX 60                     // half percents either way
#define OWED 200                        // UI ticks: about 10 s
#define TAP 9                           // UI ticks, about 50 ms each: a TRIG key let go later was held
#define EVEN_STEPS 0xaaaa

typedef unsigned word_t;
typedef word_t (*fn0_t)(void);
typedef word_t (*fn1_t)(word_t);
typedef word_t (*fn2_t)(word_t, word_t);
typedef word_t (*fn3_t)(word_t, word_t, word_t);
typedef word_t (*fn4_t)(word_t, word_t, word_t, word_t);
typedef void (*light_t)(word_t leds, int light, int on, int hue, int level);
typedef void (*send_t)(word_t leds, int light, int mode, int hue, int level);
typedef void (*palette_t)(int entry, int red, int green, int blue);
typedef void (*pad_led_t)(word_t leds, int track, word_t r, word_t g, word_t b, word_t blink);
typedef void (*make_message_t)(word_t *count, int a, int b, word_t *scratch, const char *text);
typedef void (*bitmap_draw_t)(void *canvas, const void *glyph, int x, int y, int mode);
typedef void (*fillrect_t)(void *bmp, int x0, int y0, int x1, int y1, int colour);
typedef void (*text_draw_t)(void *bmp, word_t font, int x, int y, int centred, int a5, const char *width, const char *fmt, ...);

#define IS_KEY_HELD(k) (((fn1_t)IS_KEY_HELD_AT)(k) & 0xff)
#define METHOD(o, at) (*(word_t *)(*(word_t *)(o) + (at)))

typedef struct {
    signed char own[GROOVE];            // 1/384 notes, + is late
    unsigned short follow;              // a bit a step
    unsigned short out;                 // a bit a track: it plays straight
    signed char knob;                   // half percents over 50
    unsigned char stored;               // the pattern has it, 0 when made up from stock's swing
} groove_t;

static volatile unsigned char off;      // the setting, for the sequencer
static word_t window;                   // the open SWING window's view, 0 when it is not open
static word_t taken;                    // pads whose press was taken, a bit each
static word_t hushed;                   // pads whose hit was kept from stock
static groove_t now;                    // the edited pattern's groove, as last seen
static word_t now_in;                   // ... that pattern
static unsigned char owed;              // ticks until stock's swing trigs are set after a repair
static groove_t groove_before, groove_after, clip;
static word_t groove_cleared_in;
static unsigned char clip_full;
static word_t trigs;                    // the TRIG keys that are down
static unsigned char trig_age;          // ... ticks since the last press
static unsigned char trig_used;         // ... a shift was made: letting go is not a tap
static word_t lost;                     // ... seen up once with no release
static signed char trig_last;
static word_t shown;                    // what the screen and the lights showed last
static short fx_shown = -1;             // the FX key's palette entry here, -1 while it is stock's
static unsigned char lent;              // our colours are in the palette
static word_t palette_before[3];

// ---------------------------------------------------------------- the pattern

static word_t project(void)
{
    return ((fn0_t)PROJECT_SINGLETON_AT)();
}

static word_t pattern(void)
{
    return ((fn1_t)PATTERN_AT)(project());
}

static int active_track(void)
{
    return (int)((fn1_t)ACTIVE_TRACK_AT)(((fn1_t)SEQ_EDIT_AT)(project()));
}

static word_t track_at(word_t pat, int t)
{
    return ((fn2_t)PATTERN_TRACK_AT)(pat, (word_t)t);
}

static unsigned char *data_of(word_t track)
{
    return (unsigned char *)((fn1_t)METHOD(track, TRACK_DATA))(track);
}

static void set_flag(word_t track, int step, word_t bit, int on)
{
    ((fn4_t)SET_FLAG_AT)(track, (word_t)step, bit, (word_t)on);
}

// By hand: a plain assignment would call memcpy, which a module does not have.
static void copy(void *to, const void *from, int bytes)
{
    volatile unsigned char *d = to;
    const unsigned char *f = from;

    while (bytes-- > 0)
        *d++ = *f++;
}

static int is_off(void)
{
    word_t slot = *(volatile word_t *)GLOBAL_SLOT_AT;

    return slot < 4 && core_store_get(STORE(universal_swing_off), 0, (int)slot);
}

// ---------------------------------------------------------------- the groove, as it is kept

// A step is 7 bits: its own shift + 24, never 0, and 64 when it follows the knob. Steps 1 to
// 13 are in the fields of the pattern's 13 tracks, with 128 when that track is out. The
// pattern's own field has steps 14 to 16, the knob + 64, never 0, and a check of 4 bits: a
// track that stock clears or pastes takes one step along, which shows there.
#define OWN_ZERO 24
#define FOLLOWS 64
#define OUT 128
#define KNOB_ZERO 64
#define REST_AT(s) (25 - 7 * ((s) - TRACKS))

static word_t step_field(const unsigned char *data, int t)
{
    return core_store_get(STORE(universal_swing_step), (void *)data, t);
}

static word_t rest_field(const unsigned char *data)
{
    return core_store_get(STORE(universal_swing_rest), (void *)data, 0);
}

static int own_ok(word_t field)
{
    int own = (int)(field & 63) - OWN_ZERO;

    return own >= -OWN_MAX && own <= OWN_MAX;
}

static word_t pack_step(const groove_t *g, int s)
{
    word_t f = (word_t)(g->own[s] + OWN_ZERO) | (g->follow >> s & 1 ? FOLLOWS : 0);

    return s < TRACKS && g->out >> s & 1 ? f | OUT : f;
}

static word_t pack_rest(const groove_t *g)
{
    word_t sum = 9, rest = (word_t)(g->knob + KNOB_ZERO) << 4;
    int s;

    for (s = 0; s < GROOVE; s++) {
        word_t f = pack_step(g, s);
        sum += (f + (f & FOLLOWS ? 5 : 0) + (f & OUT ? 3 : 0)) * (word_t)(2 * s + 1);
        if (s >= TRACKS)
            rest |= f << REST_AT(s);
    }
    return rest | (sum & 15);
}

enum { NONE, WHOLE, HURT };

// Reads the stored groove. HURT: a track's step is not the one it was stored with.
static int unpack(const unsigned char *data, groove_t *g)
{
    word_t rest = rest_field(data);
    int s, any = 0, bad = 0;

    if (!rest)
        return NONE;
    g->follow = g->out = 0;
    g->stored = 1;
    g->knob = (signed char)((int)(rest >> 4 & 127) - KNOB_ZERO);
    for (s = 0; s < GROOVE; s++) {
        word_t f = s < TRACKS ? step_field(data, s) : rest >> REST_AT(s) & 127;
        if (s < TRACKS)
            any |= f != 0;
        if (!own_ok(f)) {
            f = OWN_ZERO | (s & 1 ? FOLLOWS : 0);
            bad = 1;
        }
        g->own[s] = (signed char)((int)(f & 63) - OWN_ZERO);
        if (f & FOLLOWS)
            g->follow |= 1u << s;
        if (f & OUT)
            g->out |= 1u << s;
    }
    if (!any)
        return NONE;                    // every track cleared: the pattern was
    return bad || pack_rest(g) != rest ? HURT : WHOLE;
}

static void pack(unsigned char *data, const groove_t *g)
{
    int t;

    for (t = 0; t < TRACKS; t++)
        core_store_set(STORE(universal_swing_step), data, t, pack_step(g, t));
    core_store_set(STORE(universal_swing_rest), data, 0, pack_rest(g));
}

// Before it was a module of its own, Universal Swing kept the groove in the retrig settings of
// the FX track's steps, four times over. It is still read from there, and never written: a
// change on the page stores it in the fields above. VEL is a step as above, RATE by the
// step's place in four the knob's low and high half, 5, 0, and LEN a check, which no
// pattern without a groove has.
static int check(int vel, int rate, int step)
{
    int c = vel * 37 + rate * 11 + (step & 15) * 5 + 43;

    return (c ^ c >> 7) & 127;
}

// The groove's step from any of its four places: VEL, and RATE << 8. -1 when none is whole.
// A step with a retrig may still hold the groove of before the pattern was rotated.
static int cell(const unsigned char *fx, int step)
{
    int i, old = -1;

    for (i = step & 15; i < STEPS; i += GROOVE) {
        int vel = fx[DATA_VEL + i], rate = fx[DATA_RATE + i], own = vel & 63;
        if (own > OWN_ZERO - OWN_MAX - 1 && own <= OWN_ZERO + OWN_MAX && vel < 128 && rate < 16
            && fx[DATA_LEN + i] == check(vel, rate, i)) {
            if (!(((const unsigned short *)fx)[i] & STEP_RETRIG))
                return vel | rate << 8;
            old = vel | rate << 8;
        }
    }
    return old;
}

// What stock can play of the knob: whole percents, late.
static int stock_amount(int knob)
{
    return knob <= 0 ? 0 : knob >> 1;
}

// The knob from the four steps around this one, with the SWING amount stock has: when
// that was changed there, it counts. 0x80 when there is none.
static int knob_near(const unsigned char *fx, int step, int amount)
{
    int low = cell(fx, step & 12), high = cell(fx, (step & 12) + 1), knob;

    if (low < 0 || high < 0)
        return 0x80;
    knob = (signed char)(low >> 8 | high >> 8 << 4);
    return stock_amount(knob) == amount ? knob : amount * 2;
}

// The knob and the steps of a groove kept that way. 0 when there is none.
static int read_old(const unsigned char *fx, groove_t *g, int amount)
{
    int s;

    g->follow = g->out = 0;
    for (s = 0; s < GROOVE; s++) {
        int c = cell(fx, s);
        if (c < 0 || ((s & 3) == 2 && c >> 8 != 5))
            return 0;
        g->own[s] = (signed char)((c & 63) - OWN_ZERO);
        if (c & FOLLOWS)
            g->follow |= 1u << s;
    }
    g->knob = (signed char)knob_near(fx, 0, amount);
    return 1;
}

static int has_swing(const unsigned short *flags, int steps)
{
    while (steps-- > 0)
        if (flags[steps] & STEP_SWING)
            return 1;
    return 0;
}

// Without a groove, it is what stock plays: the swing trigs of the active track, or of the
// first that has any. A track without them is out.
static void read_stock(word_t pat, groove_t *g, int amount)
{
    const unsigned short *flags = (const unsigned short *)data_of(track_at(pat, active_track()));
    int s, t;

    for (t = 0; t < TRACKS && !(flags && has_swing(flags, GROOVE)); t++)
        flags = (const unsigned short *)data_of(track_at(pat, t));
    g->follow = g->out = 0;
    for (s = 0; s < GROOVE; s++) {
        g->own[s] = 0;
        if (flags && flags[s] & STEP_SWING)
            g->follow |= 1u << s;
    }
    for (t = 0; t < TRACKS && g->follow; t++) {
        flags = (const unsigned short *)data_of(track_at(pat, t));
        if (flags && !has_swing(flags, STEPS))
            g->out |= 1u << t;
    }
    g->knob = (signed char)(amount * 2);
}

// Reads the pattern's groove, wherever it is.
static int read_groove(word_t pat, groove_t *g)
{
    const unsigned char *data = data_of(track_at(pat, 0));
    int amount = (int)((fn1_t)GET_AMOUNT_AT)(0), is = data ? unpack(data, g) : NONE;

    if (is != NONE) {
        if (stock_amount(g->knob) != amount)
            g->knob = (signed char)(amount * 2);
        return is;
    }
    g->stored = 0;
    if (!data || !read_old(data + FX * DATA_TRACK, g, amount))
        read_stock(pat, g, amount);
    return NONE;
}

// Stock's amount and swing trigs, for stock.
static void tell_stock(word_t pat, const groove_t *g)
{
    int s, t, amount = stock_amount(g->knob);

    if (pat == pattern() && (int)((fn1_t)GET_AMOUNT_AT)(0) != amount)
        ((fn2_t)SET_AMOUNT_AT)(0, (word_t)amount);
    for (t = 0; t < TRACKS; t++) {
        word_t track = track_at(pat, t);
        for (s = 0; s < STEPS; s++) {
            const unsigned short *flags = (const unsigned short *)data_of(track);
            int on = !(g->out >> t & 1) && (g->follow >> (s & 15) & 1);
            if (flags && !(flags[s] & STEP_SWING) != !on)
                set_flag(track, s, STEP_SWING, on);
        }
    }
}

// Are stock's swing trigs not the groove's? CLEAR and PASTE of a track change them.
static int stock_differs(word_t pat, const groove_t *g)
{
    int s, t;

    for (t = 0; t < TRACKS; t++) {
        const unsigned short *flags = (const unsigned short *)data_of(track_at(pat, t));
        word_t follow = g->out >> t & 1 ? 0 : g->follow;
        for (s = 0; flags && s < STEPS; s++)
            if (!(flags[s] & STEP_SWING) != !(follow >> (s & 15) & 1))
                return 1;
    }
    return 0;
}

static int same_groove(const groove_t *a, const groove_t *b)
{
    int s;

    for (s = 0; s < GROOVE; s++)
        if (a->own[s] != b->own[s])
            return 0;
    return a->follow == b->follow && a->knob == b->knob && a->out == b->out;
}

// CLEAR or PASTE of one track takes the step in its field along: put it back from the copy
// here. A whole pattern that is cleared, pasted or reloaded brings a groove of its own, or
// none. Stock's swing trigs follow later: at once, its undo of the clear would be lost.
static void look_after_groove(word_t pat)
{
    groove_t seen;
    unsigned char *data;
    int is;

    if (owed && (now_in != pat || !--owed)) {
        owed = 0;
        if (!off)
            tell_stock(now_in, &now);
    }
    is = read_groove(pat, &seen);
    if (is == HURT && (data = data_of(track_at(pat, 0))) != 0) {
        if (now_in != pat || !now.stored)
            copy(&now, &seen, sizeof now);
        pack(data, &now);
    } else
        copy(&now, &seen, sizeof now);
    now_in = pat;
    if (!owed && !off && now.stored && stock_differs(pat, &now))
        owed = OWED;
}

// The window's screen and lights again.
static void refresh(void)
{
    if (window) {
        ((fn1_t)VIEW_REDRAW_AT)(window);
        ((fn1_t)VIEW_RELIGHT_AT)(window);
    }
}

static void set_groove(const groove_t *g)
{
    word_t pat = pattern();
    unsigned char *data = data_of(track_at(pat, 0));

    if (!data)
        return;
    copy(&now, g, sizeof now);
    now.stored = 1;
    pack(data, &now);
    tell_stock(pat, &now);
    owed = 0;
    now_in = pat;
    refresh();
}

// ---------------------------------------------------------------- the sequencer

// How far a step is moved, 600 to a step: 25 to 1/384, 6 to half a percent. `data` is the
// pattern's, `flags` the step's word: without a groove, stock's own swing.
int swing_shift(const unsigned char *data, int step, int track, word_t flags)
{
    int amount = (signed char)data[DATA_AMOUNT], stock = flags & STEP_SWING ? 12 * amount : 0, knob, s = step & (GROOVE - 1);
    word_t rest, f;

    if (off)
        return stock;
    rest = rest_field(data);
    if (rest) {
        if (step_field(data, track) & OUT)
            return 0;
        f = s < TRACKS ? step_field(data, s) : rest >> REST_AT(s) & 127;
        if (!own_ok(f))
            return stock;               // just cleared, about to be put back
        knob = (int)(rest >> 4 & 127) - KNOB_ZERO;
        if (stock_amount(knob) != amount)
            knob = amount * 2;          // changed on a build without this
    } else {
        const unsigned char *fx = data + FX * DATA_TRACK;
        int c = cell(fx, step);
        if (c < 0 || (knob = knob_near(fx, step, amount)) == 0x80)
            return stock;
        f = (word_t)c;
    }
    return 25 * ((int)(f & 63) - OWN_ZERO) + (f & FOLLOWS ? 6 * knob : 0);
}

__asm__(
    // Over the test of a step's swing bit: d4 is its micro timing, d6 the speed, d3 the
    // step, a2 the pattern's data. A step is 600 * d6; the sum stays within the earliest and
    // latest stock can have.
    ".globl swing_step\n"
    "swing_step:\n"
    "    move.l %d1,%sp@-\n"
    "    move.l %a1,%sp@-\n"
    "    move.l %d2,%sp@-\n"
    "    move.l %sp@(104),%sp@-\n"
    "    move.l %d3,%sp@-\n"
    "    move.l %a2,%sp@-\n"
    "    jsr swing_shift\n"
    "    lea %sp@(16),%sp\n"
    "    move.l %sp@+,%a1\n"
    "    move.l %sp@+,%d1\n"
    "    mvs.b %d6,%d5\n"
    "    muls.l %d5,%d0\n"
    "    add.l %d0,%d4\n"
    "    move.l %d5,%d0\n"
    "    muls.w #-575,%d0\n"
    "    cmp.l %d0,%d4\n"
    "    jbge 1f\n"
    "    move.l %d0,%d4\n"
    "1:  move.l %d5,%d0\n"
    "    muls.w #935,%d0\n"
    "    cmp.l %d0,%d4\n"
    "    jble 1f\n"
    "    move.l %d0,%d4\n"
    "1:  jmp 0x4009ad98\n"
    // Over the same test for the step a slide runs to: its word in d0, the step in a1, its
    // time in d5. d0 and d1 are free, d6 after this.
    ".globl swing_slide\n"
    "swing_slide:\n"
    "    move.l %a1,%sp@-\n"
    "    move.l %d0,%sp@-\n"
    "    move.l %sp@(100),%sp@-\n"
    "    move.l %a1,%sp@-\n"
    "    move.l %a2,%sp@-\n"
    "    jsr swing_shift\n"
    "    lea %sp@(16),%sp\n"
    "    move.l %sp@+,%a1\n"
    "    mvs.b %d6,%d6\n"
    "    muls.l %d6,%d0\n"
    "    add.l %d0,%d5\n"
    "    jmp 0x4009ae6e\n"
    // Over the two tests where stock places a live recorded hit: how far now is from the
    // step before and the one after, 1200 * d4 to a step. The step's word is in d0, the
    // track in d2, the pattern's data in a0.
    ".globl swing_place_before\n"
    "swing_place_before:\n"
    "    lea 0x42ac13a0,%a5\n"
    "    mvs.b %a5@(0,%d2:l),%d1\n"
    "    jbsr swing_place\n"
    "    add.l %d0,%d3\n"
    "    jmp 0x4009cbf6\n"
    ".globl swing_place_after\n"
    "swing_place_after:\n"
    "    mvs.b %a5@(1,%d2:l),%d1\n"
    "    jbsr swing_place\n"
    "    add.l %d0,%d5\n"
    "    jmp 0x4009cc28\n"
    "swing_place:\n"
    "    move.l %a0,%sp@-\n"
    "    move.l %a1,%sp@-\n"
    "    move.l %d0,%sp@-\n"
    "    move.l %d2,%sp@-\n"
    "    move.l %d1,%sp@-\n"
    "    move.l %a0,%sp@-\n"
    "    jsr swing_shift\n"
    "    lea %sp@(16),%sp\n"
    "    move.l %sp@+,%a1\n"
    "    move.l %sp@+,%a0\n"
    "    muls.l %d4,%d0\n"
    "    add.l %d0,%d0\n"
    "    neg.l %d0\n"
    "    rts\n"
);

// ---------------------------------------------------------------- the window

static void message(word_t view, const char *text)
{
    struct { word_t object, count; } made = { 0, 0 };
    word_t scratch = 0;

    ((make_message_t)MAKE_MESSAGE_AT)(&made.count, 0, 0, &scratch, text);
    if (!made.count)
        return;
    made.object = ((fn2_t)SHARED_OBJECT_AT)((word_t)&made.count, MESSAGE_KIND);
    ((fn3_t)SHOW_MESSAGE_AT)(view, (word_t)&made, 0);
    ((fn1_t)SHARED_DROP_AT)((word_t)&made.count);
}

// Finds the SWING window on the view stack.
static void find_window(void)
{
    word_t brain = *(volatile word_t *)BRAIN_AT, views = brain ? *(word_t *)(brain + BRAIN_VIEWS) : 0, node;
    int n;

    window = 0;
    if (!views || off)
        return;
    for (node = *(word_t *)(views + MANAGER_LAST), n = 0; node && node != views + MANAGER_LIST && n < 32;
         node = *(word_t *)(node + 4), n++) {
        word_t v = *(word_t *)(node + 8);
        if (v && *(word_t *)v == SWING_VTABLE) {
            window = v;
            return;
        }
    }
}

// Copy, clear and paste: the whole groove. Clear again undoes.
int swing_copy(word_t view)
{
    if (off)
        return (int)((fn1_t)SWING_COPY_AT)(view);
    look_after_groove(pattern());
    copy(&clip, &now, sizeof clip);
    clip_full = 1;
    message(view, "COPY SWING");
    return 1;
}

int swing_paste(word_t view)
{
    groove_t g;

    if (off)
        return (int)((fn1_t)SWING_PASTE_AT)(view);
    if (clip_full) {
        look_after_groove(pattern());
        copy(&g, &clip, sizeof g);
        g.out = now.out;                // which tracks take part stays
        set_groove(&g);
        message(view, "PASTE SWING");
    }
    return 1;
}

int swing_clear(word_t view)
{
    word_t pat = pattern();
    groove_t g;
    int s;

    if (off)
        return (int)((fn1_t)SWING_CLEAR_AT)(view);
    look_after_groove(pat);
    if (groove_cleared_in == pat && same_groove(&now, &groove_after) && !same_groove(&groove_before, &groove_after)) {
        set_groove(&groove_before);
        groove_cleared_in = 0;
        message(view, "UNDO CLEAR");
        return 1;
    }
    copy(&groove_before, &now, sizeof now);
    copy(&g, &now, sizeof g);
    for (s = 0; s < GROOVE; s++)
        g.own[s] = 0;
    g.follow = EVEN_STEPS;
    g.knob = 0;
    set_groove(&g);
    copy(&groove_after, &now, sizeof now);
    groove_cleared_in = pat;
    message(view, "CLEAR SWING");
    return 1;
}

static int nearest(int n, int by)
{
    return n < 0 ? -((-n + by / 2) / by) : (n + by / 2) / by;
}

static void set_knob(int knob)
{
    groove_t g;

    copy(&g, &now, sizeof g);
    g.knob = (signed char)(knob > KNOB_MAX ? KNOB_MAX : knob < -KNOB_MAX ? -KNOB_MAX : knob);
    if (trigs)
        trig_used = 1;
    if (g.knob != now.knob)
        set_groove(&g);
}

// In half percents.
static void turn_knob(int by)
{
    look_after_groove(pattern());
    set_knob(now.knob + by);
}

// The own shift of the held steps, each up to its end.
static void shift_held(int by)
{
    groove_t g;
    int s;

    trig_used = 1;
    copy(&g, &now, sizeof g);
    for (s = 0; s < GROOVE; s++)
        if (trigs >> s & 1) {
            int own = g.own[s] + by;
            g.own[s] = (signed char)(own > OWN_MAX ? OWN_MAX : own < -OWN_MAX ? -OWN_MAX : own);
        }
    if (!same_groove(&g, &now))
        set_groove(&g);
}

// The fraction on the screen's right, 1/384 a step: the held steps' own shift, else the
// swing, moved to the next whole 1/384.
static void turn_shift(int by)
{
    look_after_groove(pattern());
    if (trigs)
        shift_held(by);
    else
        set_knob(nearest((nearest(now.knob * 6, 25) + by) * 25, 6));
}

// The keys. Tap a TRIG: the step follows the knob or not. Hold TRIG keys + LEFT or
// RIGHT, or knob D: their own shift. FUNC + LEFT or RIGHT: the whole groove a step on, as stock
// moves its swing trigs.
static int groove_key(word_t view, char *ev)
{
    int key = *(int *)(ev + EV_KEY), flags = *(int *)(ev + EV_FLAGS), s;
    groove_t g;

    // The release of a TRIG held since before the window opened is stock's: it holds that step.
    if (key >= 0 && key < GROOVE && ((flags & FLAG_DOWN) || (trigs >> key & 1))) {
        word_t bit = 1u << key;
        if ((flags & FLAG_DOWN) && !(flags & FLAG_REPEAT)) {
            if (!trigs)
                trig_used = 0;
            trigs |= bit;
            trig_last = (signed char)key;
            trig_age = 0;
        } else if (!(flags & FLAG_DOWN)) {
            trigs &= ~bit;
            if (!trig_used && trig_age < TAP) {
                look_after_groove(pattern());
                copy(&g, &now, sizeof g);
                g.follow ^= bit;
                set_groove(&g);
            }
        }
        return 1;
    }
    if (key == KEY_UP || key == KEY_DOWN) {
        if (flags & FLAG_DOWN)
            turn_knob(key == KEY_UP ? 1 : -1);
        return 1;
    }
    if ((key == KEY_LEFT || key == KEY_RIGHT) && (trigs || (flags & FLAG_FUNC))) {
        int by = key == KEY_RIGHT ? 1 : -1;
        if (!(flags & FLAG_DOWN))
            return 1;
        look_after_groove(pattern());
        copy(&g, &now, sizeof g);
        if (trigs) {
            shift_held(by);
            return 1;
        }
        g.follow = 0;
        for (s = 0; s < GROOVE; s++) {
            int to = (s + by) & (GROOVE - 1);
            g.own[to] = now.own[s];
            g.follow |= (now.follow >> s & 1) << to;
        }
        if (!same_groove(&g, &now))
            set_groove(&g);
        return 1;
    }
    return (int)((fn2_t)WINDOW_KEY_AT)(view, (word_t)ev);
}

// A pad switches its track, and FX, the thirteenth, its own; TRK or FUNC with one is stock's.
// A pad taken here keeps its release.
int swing_key(word_t view, char *ev)
{
    int key = *(int *)(ev + EV_KEY), flags = *(int *)(ev + EV_FLAGS), t = key == KEY_FX ? FX : key - KEY_PAD;

    if (off)
        return (int)((fn2_t)WINDOW_KEY_AT)(view, (word_t)ev);
    if (t >= 0 && (t < VOICES || key == KEY_FX)) {
        if (!(flags & FLAG_DOWN) || (flags & FLAG_REPEAT)) {
            if (taken >> t & 1) {
                if (!(flags & FLAG_DOWN))
                    taken &= ~(1u << t);
                return 1;
            }
        } else {
            taken &= ~(1u << t);
            if (!(flags & FLAG_FUNC) && !IS_KEY_HELD(KEY_TRK)) {
                groove_t g;
                taken |= 1u << t;
                look_after_groove(pattern());
                copy(&g, &now, sizeof g);
                g.out ^= 1u << t;
                set_groove(&g);
                return 1;
            }
        }
    }
    return groove_key(view, ev);
}

// The knobs, through the view's encoder part. A and D stand under what they turn: the
// percent, as LEVEL does, and the fraction.
int swing_enc(word_t part, word_t ev)
{
    int knob = *(int *)(ev + ENC_KNOB);

    if (off)
        return (int)((fn2_t)SWING_ENC_AT)(part, ev);
    if (knob == KNOB_LEVEL || knob == KNOB_A)
        turn_knob((int)((fn3_t)ENC_COUNT_AT)(ev, 1, 8));
    else if (knob == KNOB_D)
        turn_shift((int)((fn3_t)ENC_COUNT_AT)(ev, 1, 4));
    return 1;
}

// Pad hits reach stock's keyboard views by a path of their own, not as keys. As in MUTE
// mode, a switch's hit is kept from sounding, recording and selecting its track, with
// all that follows it until the pad is let go.
static int hushed_hit(const char *ev)
{
    word_t t = *(const word_t *)(ev + HIT_TRACK), kind = *(const word_t *)(ev + HIT_KIND), bit;
    int r;

    if (t >= VOICES)
        return 0;
    bit = 1u << t;
    if (kind == HIT_PRESS) {
        hushed &= ~bit;
        if (window && !IS_KEY_HELD(KEY_FUNC) && !IS_KEY_HELD(KEY_TRK))
            hushed |= bit;
    }
    r = (hushed & bit) != 0;
    if (kind == HIT_RELEASE)
        hushed &= ~bit;
    return r;
}

int swing_pads(word_t pads, char *ev)
{
    return hushed_hit(ev) ? 1 : (int)((fn2_t)KEYBOARD_PADS_AT)(pads, (word_t)ev);
}

int swing_chro_pads(word_t pads, char *ev)
{
    return hushed_hit(ev) ? 1 : (int)((fn2_t)CHROMATIC_PADS_AT)(pads, (word_t)ev);
}

// ---------------------------------------------------------------- lights

// TRIG keys take their colour from a palette. While the window is open, three of its entries
// are ours: low cyans that stock does not use.
#define OUR_HUE 4
#define OUR_LEVEL 8
enum { LATE_FAINT, EARLY_PINK, AMBER, COLOURS };
#define HUE_SWING 3
#define FULL 15
#define PAD_MOST 10

static int theme(void)
{
    int th = (int)((fn0_t)LED_THEME_AT)();

    return th < 0 || th > 5 ? 0 : th >> 1;
}

static void lend_palette(void)
{
    static const unsigned char rgb[COLOURS][3] = { { 8, 7, 0 }, { 28, 9, 12 }, { 31, 9, 0 } };
    static const unsigned char scale[3] = { 31, 24, 15 };
    int i, k = scale[theme()];

    for (i = 0; i < COLOURS; i++) {
        int entry = 16 * OUR_HUE + OUR_LEVEL + i;
        if (!lent)
            palette_before[i] = ((const word_t *)PALETTE_AT)[entry];
        ((palette_t)SET_PALETTE_AT)(entry, rgb[i][0] * k / 31, rgb[i][1] * k / 31, rgb[i][2] * k / 31);
    }
    lent = 1;
}

static void return_palette(void)
{
    int i;

    for (i = 0; i < COLOURS && lent; i++) {
        word_t c = palette_before[i];
        ((palette_t)SET_PALETTE_AT)(16 * OUR_HUE + OUR_LEVEL + i, (int)(c >> 16 & 31), (int)(c >> 8 & 31), (int)(c & 31));
    }
    lent = 0;
}

// Over the call that lights a TRIG key in the windows of BANK E to H. `a` is that call's
// arguments, `first` the page's first step.
void swing_trig_light(word_t view, int first, const word_t *a)
{
    int light = (int)a[1], on = (int)(a[2] & 0xff), hue = (int)a[3], level = (int)a[4];

    if (*(word_t *)view == SWING_VTABLE && !off) {
        int s = (first + light) & (GROOVE - 1), own = now.own[s], follow = now.follow >> s & 1;
        on = follow || own;
        hue = follow && !own ? HUE_SWING : OUR_HUE;
        level = follow ? (own ? OUR_LEVEL + AMBER : FULL) : OUR_LEVEL + (own < 0 ? EARLY_PINK : LATE_FAINT);
        if (on)
            lend_palette();
    }
    ((light_t)LED_AT)(a[0], light, on, hue, level);
}

__asm__(
    ".globl swing_trig_light_site\n"
    "swing_trig_light_site:\n"
    "    pea %sp@(4)\n"
    "    move.l %d7,%sp@-\n"
    "    move.l %a2,%sp@-\n"
    "    jsr swing_trig_light\n"
    "    lea %sp@(12),%sp\n"
    "    rts\n"
);

static int selecting(void)
{
    return IS_KEY_HELD(KEY_TRK) || IS_KEY_HELD(KEY_FUNC);
}

// A palette's 0..31 on a pad, `most` for its 31. The colour's stronger parts never go dark.
static word_t pad_part(int part, int strongest, int most)
{
    int x = (part * most + 15) / 31;

    return (word_t)(!x && most && part * 2 >= strongest ? 1 : x);
}

// The window's LEDs: the pads yellow, dark when the track is out. With TRK or FUNC held the
// selected track is red, as in stock, and the others are dimmed. A pad's red, green and blue
// go to 15, not 31 (stock's own pad colours are 15, 10 or 6 by LED INTENSITY): above that
// the colour washes out to white on a unit.
void swing_leds(word_t view, word_t *todo)
{
    static const unsigned char red[3] = { 15, 10, 6 };
    int t;

    if (!off && (*todo & LEDS_PADS)) {
        word_t leds = ((fn0_t)LED_MANAGER_AT)(), c = ((const word_t *)PALETTE_AT)[16 * HUE_SWING + FULL];
        int selected = selecting() ? active_track() : -1, r = (int)(c >> 16 & 31), g = (int)(c >> 8 & 31), b = (int)(c & 31);
        int top = r > g ? r : g;

        if (b > top)
            top = b;
        for (t = 0; t < VOICES; t++) {
            int k = now.out >> t & 1 ? 0 : selected >= 0 ? PAD_MOST / 2 : PAD_MOST;
            if (t == selected)
                ((pad_led_t)PAD_LED_AT)(leds, t, red[theme()], 0, 0, 0);
            else
                ((pad_led_t)PAD_LED_AT)(leds, t, pad_part(r, top, k), pad_part(g, top, k), pad_part(b, top, k), 0);
        }
        *todo &= ~LEDS_PADS;
    }
    ((fn2_t)WINDOW_LEDS_AT)(view, (word_t)todo);
}

// The FX key's palette entry in the window: as a pad. 0 is dark, -1 is for stock to light: no
// window, or PAGE held, whose screen uses the key itself.
static int fx_light(void)
{
    if (!window || IS_KEY_HELD(KEY_PAGE))
        return -1;
    if (selecting() && active_track() == FX)
        return FULL;                    // red
    if (now.out >> FX & 1)
        return 0;
    return 16 * HUE_SWING + (selecting() ? PAD_MOST / 2 : PAD_MOST);
}

// Stock lights the FX key only when its track is picked, so a change is sent here.
static void look_at_fx(void)
{
    int entry = fx_light();
    word_t leds;

    if (entry == fx_shown)
        return;
    fx_shown = (short)entry;
    if (entry >= 0) {
        ((fn2_t)SEND_LIGHT_AT)(LED_FX, (word_t)entry);
        return;
    }
    leds = ((fn0_t)LED_MANAGER_AT)();   // back to what stock has it at
    ((send_t)SEND_RECORD_AT)(leds, LED_FX, *(int *)(leds + LED_MODES + 4 * LED_FX),
                             *(int *)(leds + LED_HUES + 4 * LED_FX), *(signed char *)(leds + LED_LEVELS + LED_FX));
}

// Over the start of the routine that sends a light, for the FX key while the window has it.
// Stock's record of the light, which other code reads, stays as stock has it. 1 when it was
// sent here.
int swing_send_light(int light)
{
    if (light != LED_FX || fx_shown < 0)
        return 0;
    ((fn2_t)SEND_LIGHT_AT)(LED_FX, (word_t)fx_shown);
    return 1;
}

__asm__(
    ".globl swing_send_light_site\n"
    "swing_send_light_site:\n"
    "    move.l %sp@(8),%sp@-\n"
    "    jsr swing_send_light\n"
    "    addq.l #4,%sp\n"
    "    tst.l %d0\n"
    "    jbeq 1f\n"
    "    rts\n"
    "1:  lea %sp@(-12),%sp\n"
    "    moveq #3,%d1\n"
    "    jmp 0x400a0444\n"
);

// ---------------------------------------------------------------- the UI tick

// All that is shown, in one number.
static word_t state(void)
{
    word_t h = 1, s;

    if (!window)
        return 0;
    h = h * 31 + now.out;
    h = h * 31 + (selecting() ? (word_t)active_track() + 1 : 0);
    h = h * 31 + trigs;
    h = h * 31 + now.follow;
    h = h * 31 + (word_t)now.knob;
    for (s = 0; s < GROOVE; s++)
        h = h * 31 + (word_t)now.own[s];
    return h;
}

// ev_tick, about 20 Hz.
void swing_tick(char *ctrl)
{
    word_t s;

    off = (unsigned char)is_off();
    find_window();
    look_after_groove(pattern());
    if (!window) {
        taken = 0;
        groove_cleared_in = 0;
        trigs = 0;
        return_palette();
    }
    if (trig_age < 255)
        trig_age++;
    for (s = 0; s < GROOVE; s++)        // a release that went elsewhere
        if (!(trigs >> s & 1) || IS_KEY_HELD(s))
            lost &= ~(1u << s);
        else if (lost >> s & 1)
            trigs &= ~(1u << s);
        else
            lost |= 1u << s;
    look_at_fx();
    s = state();
    if (s != shown) {
        ctrl[0x20] = 1;                 // compose the screen again
        refresh();
    }
    shown = s;
}

// ---------------------------------------------------------------- drawing: y counts down from the top row (0) here

static void rect(void *bmp, int x0, int y0, int x1, int y1, int colour)
{
    ((fillrect_t)FILLRECT_AT)(bmp, x0, 63 - y1, x1, 63 - y0, colour);
}

static word_t font(void)
{
    return ((fn1_t)TEXT_FONT_AT)(TEXT_CTX_AT);
}

static void text(void *bmp, word_t f, int x, int y, const char *t)
{
    ((text_draw_t)TEXT_DRAW_AT)(bmp, f, x, 63 - y, 0, 0, t, "%s", t);
}

static int width(word_t f, const char *t)
{
    const signed char *widths = *(const signed char *const *)(f + FONT_WIDTHS);
    int w = -1;

    while (*t)
        w += (widths ? widths[(unsigned char)*t] : *(const int *)f) + 1, t++;
    return w;
}

static char *put(char *to, const char *from)
{
    while (*from)
        *to++ = *from++;
    *to = 0;
    return to;
}

static char *number(char *to, int n)
{
    char d[4];
    int i = 0;

    do
        d[i++] = (char)('0' + n % 10);
    while ((n /= 10) && i < 4);
    while (i)
        *to++ = d[--i];
    *to = 0;
    return to;
}

// 1/384 notes as stock's micro timing window writes them.
static void fraction(char *to, int ticks)
{
    int a = ticks < 0 ? -ticks : ticks, b = 384, x = a, y = b;

    *to++ = ticks < 0 ? '-' : '+';
    if (!a) {
        put(to, "0");
        return;
    }
    while (y) {
        int r = x % y;
        x = y;
        y = r;
    }
    to = number(to, a / x);
    *to++ = '/';
    number(to, b / x);
}

#define MID 35                          // the row of a step on the grid
#define UP 10                           // a bar's longest, up and down
#define DOWN 8

// Stock's window, and in it the knob, and a bar a step: up is late, down early.
// Under them a mark for each held step. The fraction is what knob D and the arrows turn:
// the last held step's whole shift, else the swing.
void swing_draw(word_t view, void *bmp)
{
    char left[16], right[16], *p;
    int s, knob = now.knob * 6, tenths = 500 + now.knob * 5, shift = knob;

    ((fn2_t)SWING_DRAW_AT)(view, (word_t)bmp);
    if (off)
        return;
    rect(bmp, 2, 15, 125, 46, 0);
    p = number(put(left, "SWING "), tenths / 10);
    *p++ = '.';
    p = number(p, tenths % 10);
    put(p, "%");
    if (trigs && trig_last >= 0)
        shift = now.own[(int)trig_last] * 25 + (now.follow >> trig_last & 1 ? knob : 0);
    fraction(right, nearest(shift, 25));
    text(bmp, font(), 6, 22, left);
    text(bmp, font(), 122 - width(font(), right), 22, right);
    for (s = 8; s < 120; s += 2)
        rect(bmp, s, MID, s, MID, 1);
    for (s = 0; s < GROOVE; s++) {
        int u = now.own[s] * 25 + (now.follow >> s & 1 ? knob : 0), h = nearest(u * 7, 125), x = 8 + 7 * s;
        if (!h && u)
            h = u < 0 ? -1 : 1;
        if (h > UP)
            h = UP;
        if (h < -DOWN)
            h = -DOWN;
        rect(bmp, x, h > 0 ? MID - h : MID, x + 3, h > 0 ? MID : MID - h, 1);
        if (trigs >> s & 1)
            rect(bmp, x, 45, x + 3, 46, 1);
    }
}

// ---------------------------------------------------------------- the SEQUENCER CONFIG row

extern void swing_label(void);

// The row, a checkbox as stock's. The text comes back as an integer, in d0, where hooks.s reads
// it (gcc returns pointers in a0).
word_t swing_text(void)
{
    return (word_t)"UNIVERSAL SWING";
}

static void set_on(void **menu, int on)
{
    word_t slot = *(volatile word_t *)GLOBAL_SLOT_AT;

    if (slot < 4)
        core_store_set(STORE(universal_swing_off), 0, (int)slot, !on);
    off = (unsigned char)is_off();
    ((fn1_t)VIEW_REDRAW_AT)((word_t)*menu + 56);
}

static void row_pick(void **menu)
{
    set_on(menu, is_off());
}

// LEFT unchecks, RIGHT checks.
static void row_turn(void **menu, int unused, int delta)
{
    (void)unused;
    if (delta)
        set_on(menu, delta > 0);
}

static void row_draw(void *function, int unused, void *canvas, int x, int y)
{
    (void)function;
    (void)unused;
    ((bitmap_draw_t)BITMAP_DRAW_AT)(canvas, *(const unsigned char *const *)CHECK_GLYPHS_AT + (is_off() ? 0 : 28), x + 11, y, 0);
}

const void *const swing_row[4] = {
    (const void *)swing_label, (const void *)row_pick, (const void *)row_draw, (const void *)row_turn,
};
