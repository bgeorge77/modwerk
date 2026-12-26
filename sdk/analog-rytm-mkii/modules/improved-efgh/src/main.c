// SPDX-License-Identifier: GPL-3.0-or-later
// Improved EFGH for the Analog Rytm MKII: the four windows of FUNC + BANK E..H (TRIG
// MUTES, ACCENT, SWING, SLIDE) work alike, and SWING is a groove for the whole pattern.
//
// In all four the pads and FX say, and switch, which tracks take part: lit in the page's
// colour is in, dark is out. What a track has on its steps is kept while it is out.
// The switches hold for every pattern until power-off. FUNC + PLAY clears the active
// track's marks, as on stock; kept down, CLEAR ALL TRACK MASKS? counts down and clears
// every track's. FUNC + PLAY again puts back what the last clear took.
//
// SWING: 16 steps, repeated over the pattern, the same for every track. A step can
// follow the knob (stock's even steps do to begin with) and can have a shift of its own;
// the two add up. The knob moves in half percents, late or early.
//
// The groove is kept with the pattern, in the retrig LEN, RATE and VEL of the FX track's
// steps, which play no part on a step without a retrig; every one carries a checksum, so
// a pattern without a groove is told apart and plays, untouched, as on stock. Stock's
// own swing amount and swing trigs are kept at the nearest it can play.
//
// The footer's right end says TRIG MUTE, TRK MUTE or MUTES while something is muted.

#include "ar2-1.74.h"

#define TRACKS 13                       // the twelve voices and FX
#define FX 12
#define VOICES 12
#define STEPS 64
#define GROOVE 16                       // steps in a groove
#define OWN_MAX 23                      // 1/384 notes either way, as stock's micro timing
#define KNOB_MAX 60                     // half percents either way
#define OWED 200                        // UI ticks: about 10 s
#define WHOLE 10
#define TAP 9                           // UI ticks, about 50 ms each: a TRIG key let go later was held
#define BOX_AFTER 8                     // ... until the clear all box comes up
#define BOX_SQUARE 9                    // ... for each of its squares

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
typedef void (*fillrect_t)(void *bmp, int x0, int y0, int x1, int y1, int colour);
typedef void (*text_draw_t)(void *bmp, word_t font, int x, int y, int centred, int a5, const char *width, const char *fmt, ...);

#define IS_KEY_HELD(k) (((fn1_t)IS_KEY_HELD_AT)(k) & 0xff)
#define METHOD(o, at) (*(word_t *)(*(word_t *)(o) + (at)))

enum { MUTES, ACCENT, SWING, SLIDE, PAGES, NO_PAGE = -1 };

static const word_t vtables[PAGES] = { MUTE_VTABLE, ACCENT_VTABLE, SWING_VTABLE, SLIDE_VTABLE };
static const unsigned char bits[PAGES] = { STEP_MUTE, STEP_ACCENT, STEP_SWING, STEP_SLIDE };

// A page's tracks that are out, a bit each. The sequencer reads them.
volatile word_t efgh_off[PAGES];

typedef struct { word_t bits[TRACKS][2]; } marks_t;
typedef struct {
    signed char own[GROOVE];            // 1/384 notes, + is late
    unsigned short follow;              // a bit a step
    signed char knob;                   // half percents over 50
    unsigned char stored;               // the pattern has it, 0 when made up from stock's swing
} groove_t;

static signed char page = NO_PAGE;      // the window that is open
static word_t window;                   // ... its view
static word_t taken;                    // pads whose press was taken, a bit each
static word_t hushed;                   // pads whose hit was kept from stock
static marks_t before, after;           // the last clear: what was there, what it left
static word_t cleared_in;               // the pattern it was in, 0 when there is none to undo
static signed char cleared_page, cleared_track;     // its page, its track or -1 for all
static word_t holding;                  // the window whose FUNC + PLAY is still down
static unsigned char held;              // ... for this many ticks
static groove_t now;                    // the edited pattern's groove, as last seen
static word_t now_in;                   // ... that pattern
static word_t now_others;               // ... a sum of the step words of all tracks but FX
static unsigned char owed;              // ticks until stock is told of a groove put back
static unsigned char whole;             // ticks a change can still be of the whole pattern
static groove_t groove_before, groove_after, clip;
static word_t groove_cleared_in;
static unsigned char clip_full;
static word_t trigs;                    // SWING's TRIG keys that are down
static unsigned char trig_age;          // ... ticks since the last press
static unsigned char trig_used;         // ... a shift was made: letting go is not a tap
static word_t lost;                     // ... seen up once with no release
static signed char trig_last;
static word_t shown;                    // what the screen and the lights showed last
static short fx_shown = -1;             // the FX key's palette entry here, -1 while it is stock's
static unsigned char lent;              // our colours are in the palette
static word_t palette_before[6];
static unsigned char glows;             // a bit a page: BANK keys that glow
static unsigned char beat;              // ... the next to look at
static word_t with_marks;               // tracks with a mark of the open page, a bit each
static word_t marks_sum;                // ... all its marks, in one number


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

static void read_marks(word_t pat, int p, marks_t *m)
{
    int t, s;

    for (t = 0; t < TRACKS; t++) {
        word_t track = track_at(pat, t);
        const unsigned short *flags = (const unsigned short *)data_of(track);
        int steps = flags ? (int)((fn1_t)TRACK_STEPS_AT)(track) : 0;
        m->bits[t][0] = m->bits[t][1] = 0;
        for (s = 0; s < steps && s < STEPS; s++)
            if (flags[s] & bits[p])
                m->bits[t][s >> 5] |= 1u << (s & 31);
    }
}

// Every step in `which` gets its mark, or loses it.
static void write_marks(word_t pat, int p, const marks_t *which, int on)
{
    int t, s;

    for (t = 0; t < TRACKS; t++)
        for (s = 0; s < STEPS; s++)
            if (which->bits[t][s >> 5] >> (s & 31) & 1)
                set_flag(track_at(pat, t), s, bits[p], on);
}

// By hand: a plain assignment would call memcpy, which a module does not have.
static void copy(void *to, const void *from, int bytes)
{
    volatile unsigned char *d = to;
    const unsigned char *f = from;

    while (bytes-- > 0)
        *d++ = *f++;
}

static int same(const marks_t *a, const marks_t *b)
{
    int t;

    for (t = 0; t < TRACKS; t++)
        if (a->bits[t][0] != b->bits[t][0] || a->bits[t][1] != b->bits[t][1])
            return 0;
    return 1;
}

// ---------------------------------------------------------------- the groove, as it is kept

// The 64 steps of the FX track hold it four times over. VEL: the step's own shift + 24,
// never 0, which is what a step without a groove has, and 64 when it follows the knob.
// RATE: by the step's place in four, the knob's low and high half, 5, 0. LEN: a checksum.
#define OWN_ZERO 24
#define FOLLOWS 64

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

// Reads the pattern's groove. Without one, it is what stock plays on the active track.
static void read_groove(word_t pat, groove_t *g)
{
    const unsigned char *fx = data_of(track_at(pat, FX));
    int amount = (int)((fn1_t)GET_AMOUNT_AT)(0), s;

    g->stored = fx != 0;
    g->follow = 0;
    for (s = 0; s < GROOVE && g->stored; s++) {
        int c = cell(fx, s);
        if (c < 0 || ((s & 3) == 2 && c >> 8 != 5))
            g->stored = 0;
        else {
            g->own[s] = (signed char)((c & 63) - OWN_ZERO);
            if (c & FOLLOWS)
                g->follow |= 1u << s;
        }
    }
    if (g->stored) {
        g->knob = (signed char)knob_near(fx, 0, amount);
        return;
    }
    g->follow = 0;
    fx = data_of(track_at(pat, active_track()));
    for (s = 0; s < GROOVE; s++) {
        g->own[s] = 0;
        if (fx ? ((const unsigned short *)fx)[s] & STEP_SWING : s & 1)
            g->follow |= 1u << s;
    }
    g->knob = (signed char)(amount * 2);
}

// Writes its four copies where they differ. 1 when any did.
static int write_copies(word_t pat, const groove_t *g)
{
    unsigned char *fx = data_of(track_at(pat, FX));
    int s, changed = 0;

    for (s = 0; fx && s < STEPS; s++) {
        int place = s & 3, i = s & 15;
        int vel = (g->own[i] + OWN_ZERO) | (g->follow >> i & 1 ? FOLLOWS : 0);
        int rate = place == 0 ? g->knob & 15 : place == 1 ? g->knob >> 4 & 15 : place == 2 ? 5 : 0;
        int len = check(vel, rate, s);

        if ((((const unsigned short *)fx)[s] & STEP_RETRIG)     // a retrig there keeps its settings
            || (fx[DATA_VEL + s] == vel && fx[DATA_RATE + s] == rate && fx[DATA_LEN + s] == len))
            continue;
        fx[DATA_VEL + s] = (unsigned char)vel;
        fx[DATA_RATE + s] = (unsigned char)rate;
        fx[DATA_LEN + s] = (unsigned char)len;
        changed = 1;
    }
    return changed;
}

// Keeps it with the pattern, and has stock save it: stock saves what it is told of.
static void write_groove(word_t pat, groove_t *g, int tell)
{
    word_t track = track_at(pat, FX);
    int s, t, amount = stock_amount(g->knob);

    if (!data_of(track))
        return;
    if (write_copies(pat, g) || tell)
        ((fn2_t)METHOD(track, TRACK_NOTIFY))(track, 0);
    if (pat == pattern() && (int)((fn1_t)GET_AMOUNT_AT)(0) != amount)
        ((fn2_t)SET_AMOUNT_AT)(0, (word_t)amount);
    for (t = 0; t < TRACKS; t++) {      // stock's swing trigs, for stock
        track = track_at(pat, t);
        for (s = 0; s < STEPS; s++) {
            const unsigned short *flags = (const unsigned short *)data_of(track);
            int on = g->follow >> (s & 15) & 1;
            if (flags && !(flags[s] & STEP_SWING) != !on)
                set_flag(track, s, STEP_SWING, on);
        }
    }
    g->stored = 1;
}

static int same_groove(const groove_t *a, const groove_t *b)
{
    int s;

    for (s = 0; s < GROOVE; s++)
        if (a->own[s] != b->own[s])
            return 0;
    return a->follow == b->follow && a->knob == b->knob;
}

// The step words of the tracks from..to in one number.
static word_t sum_of(word_t pat, int from, int to)
{
    word_t sum = 0;
    int t, s;

    for (t = from; t <= to; t++) {
        const unsigned short *flags = (const unsigned short *)data_of(track_at(pat, t));
        for (s = 0; flags && s < STEPS; s++)
            sum = (sum << 1 | sum >> 31) + (flags[s] & ~STEP_SWING);
    }
    return sum;
}

static int any_trigs(word_t pat)
{
    int t, s;

    for (t = 0; t < TRACKS; t++) {
        const unsigned short *flags = (const unsigned short *)data_of(track_at(pat, t));
        for (s = 0; flags && s < STEPS; s++)
            if (flags[s] & STEP_TRIG)
                return 1;
    }
    return 0;
}

// The places were moved a step on, with the FX track's trigs.
static int moved(word_t pat)
{
    const unsigned char *fx = data_of(track_at(pat, FX));
    int s, up = 0, down = 0;

    for (s = 0; fx && s < STEPS; s++) {
        int vel = fx[DATA_VEL + s], rate = fx[DATA_RATE + s], len = fx[DATA_LEN + s];
        if (vel & 63) {
            up += len == check(vel, rate, s - 1);
            down += len == check(vel, rate, s + 1);
        }
    }
    return up >= GROOVE / 2 || down >= GROOVE / 2;
}

// A new trig on the FX track, or its CLEAR or PASTE, writes over the groove's places.
// The other places keep it, or the copy here does when all are gone and nothing else is:
// put it back. Not when the whole pattern was cleared, which leaves no trigs, or reloaded
// or pasted, which takes NO, YES or a BANK key.
// Shifting every track a step moves the places along, so that is told apart. Stock hears
// of it later: at once, its undo of the clear would be lost.
static void look_after_groove(word_t pat)
{
    groove_t seen;
    word_t others = sum_of(pat, 0, FX - 1);

    if (owed && (now_in != pat || !--owed)) {
        owed = 0;
        write_groove(now_in, &now, 1);
    }
    read_groove(pat, &seen);
    if (now_in != pat || !now.stored || seen.stored
        || ((others != now_others || whole || !any_trigs(pat)) && !moved(pat)))
        copy(&now, &seen, sizeof now);
    if (now.stored && write_copies(pat, &now))
        owed = OWED;
    now_in = pat;
    now_others = others;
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

    copy(&now, g, sizeof now);
    write_groove(pat, &now, 0);
    owed = 0;
    now_in = pat;
    now_others = sum_of(pat, 0, FX - 1);
    refresh();
}

// For a module that rotates the whole pattern, once every track's steps are at their new
// places and the groove's still at the old ones: it turns by as many steps, 0 or less for
// later. It has 16, so tracks of another length come round to another part of it.
void efgh_groove_moved(int earlier)
{
    word_t pat = pattern();
    groove_t old, g;
    int s;

    if (now_in == pat && now.stored)
        copy(&old, &now, sizeof old);
    else
        read_groove(pat, &old);
    if (!old.stored)                // the swing trigs were all there was
        return;
    copy(&g, &old, sizeof g);
    g.follow = 0;
    for (s = 0; s < GROOVE; s++) {
        int from = (s + earlier) & (GROOVE - 1);
        g.own[s] = old.own[from];
        g.follow |= (old.follow >> from & 1) << s;
    }
    set_groove(&g);
}

// ---------------------------------------------------------------- the sequencer

// How far a step is moved, 600 to a step: 25 to 1/384, 6 to half a percent. `data` is the
// pattern's, `flags` the step's word: without a groove, stock's own swing.
int efgh_shift(const unsigned char *data, int step, int track, word_t flags)
{
    const unsigned char *fx = data + FX * DATA_TRACK;
    int amount = (signed char)data[DATA_AMOUNT], c, knob;

    if (efgh_off[SWING] >> track & 1)
        return 0;
    c = cell(fx, step);
    knob = c < 0 ? 0x80 : knob_near(fx, step, amount);
    if (knob == 0x80)
        return flags & STEP_SWING ? 12 * amount : 0;
    return 25 * ((c & 63) - OWN_ZERO) + (c & FOLLOWS ? 6 * knob : 0);
}

__asm__(
    // Over its two tests of the step word's mute bit (6 bytes each). The track is at 92(sp)
    // there. Only d0 and fp change, as in the code replaced: d0 is the bit, or 0 when the
    // track's trig mutes are off.
    ".globl efgh_mute_a\n"
    "efgh_mute_a:\n"                    // moveq #4,d0; and.l d4,d0; movea.l d1,fp
    "    movea.l %d1,%fp\n"
    "    moveq #4,%d0\n"
    "    and.l %d4,%d0\n"
    "    jbne efgh_mute_switch\n"
    "    rts\n"
    ".globl efgh_mute_b\n"
    "efgh_mute_b:\n"                    // moveq #4,d0; movea.w (0,fp,a2.l),fp; d0 is masked after
    "    movea.w %fp@(0,%a2:l),%fp\n"
    "    moveq #4,%d0\n"
    "efgh_mute_switch:\n"
    "    move.l %d1,%sp@-\n"
    "    move.l %d2,%sp@-\n"
    "    move.l %sp@(104),%d2\n"
    "    move.l efgh_off,%d1\n"
    "    btst %d2,%d1\n"
    "    jbeq 1f\n"
    "    moveq #0,%d0\n"
    "1:  move.l %sp@+,%d2\n"
    "    move.l %sp@+,%d1\n"
    "    rts\n"
    // Over move.l d2,d0; andi.l #0x180,d0 where the step's word is whole in d2: a track
    // that is out loses the accent or slide bit from here on.
    ".globl efgh_step\n"
    "efgh_step:\n"
    "    move.l %d1,%sp@-\n"
    "    move.l %sp@(100),%d1\n"
    "    move.l efgh_off+4,%d0\n"
    "    btst %d1,%d0\n"
    "    jbeq 1f\n"
    "    andi.l #0xfffffff7,%d2\n"
    "1:  move.l efgh_off+12,%d0\n"
    "    btst %d1,%d0\n"
    "    jbeq 1f\n"
    "    andi.l #0xffffffdf,%d2\n"
    "1:  move.l %sp@+,%d1\n"
    "    move.l %d2,%d0\n"
    "    andi.l #0x180,%d0\n"
    "    rts\n"
    // Over the test of a step's swing bit: d4 is its micro timing, d6 the speed, d3 the
    // step, a2 the pattern's data. A step is 600 * d6; the sum stays within the earliest and
    // latest stock can have.
    ".globl efgh_swing\n"
    "efgh_swing:\n"
    "    move.l %d1,%sp@-\n"
    "    move.l %a1,%sp@-\n"
    "    move.l %d2,%sp@-\n"
    "    move.l %sp@(104),%sp@-\n"
    "    move.l %d3,%sp@-\n"
    "    move.l %a2,%sp@-\n"
    "    jsr efgh_shift\n"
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
    ".globl efgh_swing_next\n"
    "efgh_swing_next:\n"
    "    move.l %a1,%sp@-\n"
    "    move.l %d0,%sp@-\n"
    "    move.l %sp@(100),%sp@-\n"
    "    move.l %a1,%sp@-\n"
    "    move.l %a2,%sp@-\n"
    "    jsr efgh_shift\n"
    "    lea %sp@(16),%sp\n"
    "    move.l %sp@+,%a1\n"
    "    mvs.b %d6,%d6\n"
    "    muls.l %d6,%d0\n"
    "    add.l %d0,%d5\n"
    "    jmp 0x4009ae6e\n"
    // Over the two tests where stock places a live recorded hit: how far now is from the
    // step before and the one after, 1200 * d4 to a step. The step's word is in d0, the
    // track in d2, the pattern's data in a0.
    ".globl efgh_place_before\n"
    "efgh_place_before:\n"
    "    lea 0x42ac13a0,%a5\n"
    "    mvs.b %a5@(0,%d2:l),%d1\n"
    "    jbsr efgh_place\n"
    "    add.l %d0,%d3\n"
    "    jmp 0x4009cbf6\n"
    ".globl efgh_place_after\n"
    "efgh_place_after:\n"
    "    mvs.b %a5@(1,%d2:l),%d1\n"
    "    jbsr efgh_place\n"
    "    add.l %d0,%d5\n"
    "    jmp 0x4009cc28\n"
    "efgh_place:\n"
    "    move.l %a0,%sp@-\n"
    "    move.l %a1,%sp@-\n"
    "    move.l %d0,%sp@-\n"
    "    move.l %d2,%sp@-\n"
    "    move.l %d1,%sp@-\n"
    "    move.l %a0,%sp@-\n"
    "    jsr efgh_shift\n"
    "    lea %sp@(16),%sp\n"
    "    move.l %sp@+,%a1\n"
    "    move.l %sp@+,%a0\n"
    "    muls.l %d4,%d0\n"
    "    add.l %d0,%d0\n"
    "    neg.l %d0\n"
    "    rts\n"
);

static int accent_amount(int t)
{
    word_t part = ((fn3_t)TRACK_PART_AT)(project(), (word_t)t, PART_ACCENT);

    return part ? (int)((fn2_t)METHOD(part, PART_GET))(part, ACCENT_AMOUNT) : 0;
}

// Does a page's feature do anything in the playing pattern? A trig held back, an accented
// one, one moved in time, one that slides (a trig of locks alone does too).
static int page_acts(int p)
{
    unsigned index = *(volatile unsigned char *)PLAYING_PATTERN_AT;
    word_t pat = index < PATTERNS ? project() + PATTERN_FIRST + PATTERN_SIZE * index : pattern();
    const unsigned char *data = data_of(track_at(pat, 0));
    int t, s;

    for (t = 0; data && t < (p == ACCENT ? VOICES : TRACKS); t++) {
        word_t track;
        const unsigned short *flags;
        int steps;

        if (efgh_off[p] >> t & 1)
            continue;
        track = track_at(pat, t);
        flags = (const unsigned short *)data_of(track);
        steps = flags ? (int)((fn1_t)TRACK_STEPS_AT)(track) : 0;
        for (s = 0; s < steps && s < STEPS; s++) {
            if (p == SWING ? !efgh_shift(data, s, t, flags[s]) : !(flags[s] & bits[p]))
                continue;
            if (p != MUTES && (flags[s] & STEP_MUTE) && !(efgh_off[MUTES] >> t & 1))
                continue;
            if (!((p <= ACCENT ? ((fn2_t)HAS_TRIG_AT)(track, (word_t)s) : ((fn3_t)GET_FLAG_AT)(track, (word_t)s, STEP_TRIG)) & 0xff))
                continue;
            if (p != ACCENT || accent_amount(t))
                return 1;
            break;
        }
    }
    return 0;
}

// Tracks silenced in MUTE mode: a solo mutes the others.
static int tracks_muted(void)
{
    word_t solo = *(volatile word_t *)SOLO_MASK_AT, mute = *(volatile word_t *)MUTE_MASK_AT;

    return ((solo ? ~solo : mute) & ((1u << VOICES) - 1)) != 0;
}

// ---------------------------------------------------------------- the windows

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

static int page_of(word_t view)
{
    int p;

    for (p = 0; p < PAGES; p++)
        if (*(word_t *)view == vtables[p])
            return p;
    return NO_PAGE;
}

// Finds which of the four is on the view stack.
static void find_window(void)
{
    word_t brain = *(volatile word_t *)BRAIN_AT, views = brain ? *(word_t *)(brain + BRAIN_VIEWS) : 0, node;
    int n;

    page = NO_PAGE;
    window = 0;
    if (!views)
        return;
    for (node = *(word_t *)(views + MANAGER_LAST), n = 0; node && node != views + MANAGER_LIST && n < 32;
         node = *(word_t *)(node + 4), n++) {
        word_t v = *(word_t *)(node + 8);
        if (v && page_of(v) != NO_PAGE) {
            page = (signed char)page_of(v);
            window = v;
            return;
        }
    }
}

// In stock's place for FUNC + PLAY in TRIG MUTES, ACCENT and SLIDE.
int efgh_clear(word_t view)
{
    static const word_t clears[PAGES] = { MUTE_CLEAR_AT, ACCENT_CLEAR_AT, 0, SLIDE_CLEAR_AT };
    word_t pat = pattern();
    int p = page_of(view);
    marks_t here;

    if (p == NO_PAGE || p == SWING)
        return 1;
    holding = view;
    held = 0;
    read_marks(pat, p, &here);
    if (cleared_in == pat && cleared_page == p && same(&here, &after) && !same(&before, &after)
        && (cleared_track < 0 || cleared_track == active_track())) {
        write_marks(pat, p, &before, 1);
        cleared_in = 0;
        if (cleared_track < 0)
            holding = 0;                // kept down, it does not clear them all again
        message(view, "UNDO CLEAR");
        return 1;
    }
    copy(&before, &here, sizeof before);
    ((fn1_t)clears[p])(view);
    read_marks(pat, p, &after);
    cleared_page = (signed char)p;
    cleared_track = (signed char)active_track();
    cleared_in = pat;
    return 1;
}

static void clear_all(word_t view)
{
    word_t pat = pattern();
    int p = page_of(view);
    marks_t here;

    if (p == NO_PAGE)
        return;
    read_marks(pat, p, &here);
    if (cleared_in != pat || cleared_page != p || !same(&here, &after))
        copy(&before, &here, sizeof before);    // else the press's own track is in `before` already
    write_marks(pat, p, &here, 0);
    read_marks(pat, p, &after);
    cleared_page = (signed char)p;
    cleared_track = -1;
    cleared_in = pat;
    message(view, "ALL TRACKS CLEARED");
}

// Squares left in the clear all box, 0 while it is not up.
static int box(void)
{
    if (!holding || held < BOX_AFTER)
        return 0;
    return 4 - (held - BOX_AFTER) / BOX_SQUARE;
}

// SWING's own copy, clear and paste: the whole groove. Clear again undoes.
int efgh_swing_copy(word_t view)
{
    look_after_groove(pattern());
    copy(&clip, &now, sizeof clip);
    clip_full = 1;
    message(view, "COPY SWING");
    return 1;
}

int efgh_swing_paste(word_t view)
{
    if (clip_full) {
        set_groove(&clip);
        message(view, "PASTE SWING");
    }
    return 1;
}

int efgh_swing_clear(word_t view)
{
    word_t pat = pattern();
    groove_t g;
    int s;

    look_after_groove(pat);
    if (groove_cleared_in == pat && same_groove(&now, &groove_after) && !same_groove(&groove_before, &groove_after)) {
        set_groove(&groove_before);
        groove_cleared_in = 0;
        message(view, "UNDO CLEAR");
        return 1;
    }
    copy(&groove_before, &now, sizeof now);
    for (s = 0; s < GROOVE; s++)
        g.own[s] = 0;
    g.follow = 0xaaaa;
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

// SWING's keys. Tap a TRIG: the step follows the knob or not. Hold TRIG keys + LEFT or
// RIGHT, or knob D: their own shift. FUNC + LEFT or RIGHT: the whole groove a step on, as stock
// moves its swing trigs.
static int swing_key(word_t view, char *ev)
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

static void choose_light(word_t view, int by);

// All four windows' keys. A pad switches its track, and FX, the thirteenth, its own; TRK or
// FUNC with one is stock's. A pad taken here keeps its release. ACCENT does nothing to the
// FX track, so FX does nothing there.
int efgh_key(word_t view, char *ev)
{
    int key = *(int *)(ev + EV_KEY), flags = *(int *)(ev + EV_FLAGS), t = key == KEY_FX ? FX : key - KEY_PAD, p = page_of(view);

    if (p != NO_PAGE && t >= 0 && (t < VOICES || key == KEY_FX)) {
        if (!(flags & FLAG_DOWN) || (flags & FLAG_REPEAT)) {
            if (taken >> t & 1) {
                if (!(flags & FLAG_DOWN))
                    taken &= ~(1u << t);
                return 1;
            }
        } else {
            taken &= ~(1u << t);
            if (!(flags & FLAG_FUNC) && !IS_KEY_HELD(KEY_TRK)) {
                taken |= 1u << t;
                if (t != FX || p != ACCENT)
                    efgh_off[p] ^= 1u << t;
                beat = 0;
                return 1;
            }
        }
    }
    if (p == SWING)
        return swing_key(view, ev);
    if (p == ACCENT && (key == KEY_LEFT || key == KEY_RIGHT) && !(flags & FLAG_FUNC) && !IS_KEY_HELD(KEY_TRK)) {
        if ((flags & FLAG_DOWN) && !(flags & FLAG_REPEAT))
            choose_light(view, key == KEY_RIGHT ? 1 : -1);
        return 1;
    }
    return (int)((fn2_t)WINDOW_KEY_AT)(view, (word_t)ev);
}

// SWING's knobs, through the view's encoder part. A and D stand under what they turn: the
// percent, as LEVEL does, and the fraction.
int efgh_swing_enc(word_t part, word_t ev)
{
    int knob = *(int *)(ev + ENC_KNOB);

    (void)part;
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
        if (page != NO_PAGE && !IS_KEY_HELD(KEY_FUNC) && !IS_KEY_HELD(KEY_TRK))
            hushed |= bit;
    }
    r = (hushed & bit) != 0;
    if (kind == HIT_RELEASE)
        hushed &= ~bit;
    return r;
}

int efgh_pads(word_t pads, char *ev)
{
    return hushed_hit(ev) ? 1 : (int)((fn2_t)KEYBOARD_PADS_AT)(pads, (word_t)ev);
}

int efgh_chro_pads(word_t pads, char *ev)
{
    return hushed_hit(ev) ? 1 : (int)((fn2_t)CHROMATIC_PADS_AT)(pads, (word_t)ev);
}

// ---------------------------------------------------------------- lights

// TRIG keys and BANK keys take their colour from a palette. While a window is open, six of
// its entries are ours: more of the low cyans that stock does not use (see GLOW_ENTRY).
#define OUR_HUE 4
#define OUR_LEVEL 6
enum { TEAL, TEAL_FAINT, LATE_FAINT, EARLY_PINK, AMBER, TEAL_HALF, COLOURS };
#define HUE_ACCENT 5
#define HUE_SWING 3
#define HUE_SLIDE 2
#define HUE_MUTE 1
#define FULL 15

static int theme(void)
{
    int th = (int)((fn0_t)LED_THEME_AT)();

    return th < 0 || th > 5 ? 0 : th >> 1;
}

// ACCENT's TRIG lights, for bg to choose from with LEFT and RIGHT: a plain trig, an accented
// one; one on every track is always 31. Stock's own magenta is pale in half of its colour
// sets, and its plain trig was hardly apart from an unlit key's faint white. They take three
// entries that ACCENT does not use otherwise.
#define ACCENT_PLAIN LATE_FAINT
#define ACCENT_OWN EARLY_PINK
#define ACCENT_ALL AMBER
#define CHOICES 5
static const unsigned char accent_light[CHOICES][2] = { { 4, 18 }, { 6, 20 }, { 6, 24 }, { 9, 24 }, { 12, 26 } };
static unsigned char choice = 1;

static void lend_palette(int p)
{
    static const unsigned char rgb[COLOURS][3] = { { 0, 26, 18 }, { 0, 6, 4 }, { 8, 7, 0 }, { 28, 9, 12 }, { 31, 9, 0 }, { 0, 14, 10 } };
    static const unsigned char scale[3] = { 31, 24, 15 };
    int i, k = scale[theme()];

    for (i = 0; i < COLOURS; i++) {
        int entry = 16 * OUR_HUE + OUR_LEVEL + i;
        if (!lent)
            palette_before[i] = ((const word_t *)PALETTE_AT)[entry];
        if (p == ACCENT && i >= ACCENT_PLAIN && i <= ACCENT_ALL) {
            int m = i == ACCENT_ALL ? 31 : accent_light[choice][i == ACCENT_OWN];
            m = (m * k + 15) / 31;
            ((palette_t)SET_PALETTE_AT)(entry, m, 0, m);
        } else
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

// Does every voice that has this step have the page's mark there?
static int on_all_tracks(int p, int step)
{
    word_t pat = pattern();
    int t;

    for (t = 0; t < VOICES; t++) {
        word_t track = track_at(pat, t);
        const unsigned short *flags = (const unsigned short *)data_of(track);
        if (flags && step < (int)((fn1_t)TRACK_STEPS_AT)(track) && !(flags[step & (STEPS - 1)] & bits[p]))
            return 0;
    }
    return 1;
}

// Over the call that lights a TRIG key in these windows. `a` is that call's arguments,
// `marked` whether the step has the page's mark, `first` the page's first step.
void efgh_trig_light(word_t view, int marked, int first, const word_t *a)
{
    int p = page_of(view), light = (int)a[1], on = (int)(a[2] & 0xff), hue = (int)a[3], level = (int)a[4];

    if (p == MUTES) {
        hue = OUR_HUE;
        level = OUR_LEVEL + (!(marked & 0xff) ? TEAL_FAINT : on_all_tracks(p, first + light) ? TEAL : TEAL_HALF);
    } else if (p == SWING) {
        int s = (first + light) & (GROOVE - 1), own = now.own[s], follow = now.follow >> s & 1;
        on = follow || own;
        hue = follow && !own ? HUE_SWING : OUR_HUE;
        level = follow ? (own ? OUR_LEVEL + AMBER : FULL) : OUR_LEVEL + (own < 0 ? EARLY_PINK : LATE_FAINT);
    } else if (p == ACCENT) {
        if (!on) {                      // stock's unlit keys glow a faint white, which hides a faint trig
            ((send_t)SET_RECORD_AT)(a[0], light, LIGHT_BLACK, 0, 0);
            return;
        }
        hue = OUR_HUE;
        level = OUR_LEVEL + (!(marked & 0xff) ? ACCENT_PLAIN : on_all_tracks(p, first + light) ? ACCENT_ALL : ACCENT_OWN);
    } else if (p != NO_PAGE && (marked & 0xff) && !on_all_tracks(p, first + light))
        level = level / 2 + 1;          // stock's bright is for a mark on every track
    if (on && p != SLIDE && p != NO_PAGE)
        lend_palette(p);
    ((light_t)LED_AT)(a[0], light, on, hue, level);
}

__asm__(
    ".globl efgh_trig_light_site\n"
    "efgh_trig_light_site:\n"
    "    pea %sp@(4)\n"
    "    move.l %d7,%sp@-\n"
    "    move.l %d1,%sp@-\n"
    "    move.l %a2,%sp@-\n"
    "    jsr efgh_trig_light\n"
    "    lea %sp@(16),%sp\n"
    "    rts\n"
);

// Over the routine that lights BANK E..H there: E in teal.
void efgh_bank_light(word_t leds, int light, int on, int hue, int level)
{
    if (light == LED_BANK_E && on) {
        lend_palette(page);
        hue = OUR_HUE;
        level = OUR_LEVEL + TEAL;
    }
    ((light_t)LED_AT)(leds, light, on, hue, level);
}

static void choose_light(word_t view, int by)
{
    static char name[] = "TRIG LIGHTS 1 OF 5";

    choice = (unsigned char)((choice + CHOICES + by) % CHOICES);
    name[12] = (char)('1' + choice);
    lend_palette(ACCENT);
    message(view, name);
}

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

// The windows' LEDs: the pads in the page's own colour, bright with a mark on the track,
// faint without, dark when it is out. With TRK or FUNC held the selected track is red, as
// in stock, and the others are dimmed. A pad's red, green and blue go to 15, not 31
// (stock's own pad colours are 15, 10 or 6 by LED INTENSITY): above that the colour washes
// out to white on a unit.
void efgh_leds(word_t view, word_t *todo)
{
    static const unsigned char entry[PAGES] = {
        16 * OUR_HUE + OUR_LEVEL + TEAL, 16 * HUE_ACCENT + FULL, 16 * HUE_SWING + FULL, 16 * HUE_SLIDE + FULL
    };
    static const unsigned char most[PAGES] = { 7, 12, 10, 11 };     // a palette's 31 on a pad: teal is the loudest
    static const unsigned char faint[PAGES] = { 2, 3, 10, 3 };      // ... of a track that is in and has no mark
    static const unsigned char red[3] = { 15, 10, 6 };
    int p = page_of(view), t;

    if (p != NO_PAGE && (*todo & LEDS_PADS)) {
        word_t leds = ((fn0_t)LED_MANAGER_AT)(), c, off = efgh_off[p];
        int selected = selecting() ? active_track() : -1, r, g, b, top;

        lend_palette(p);
        c = ((const word_t *)PALETTE_AT)[entry[p]];
        r = (int)(c >> 16 & 31);
        g = (int)(c >> 8 & 31);
        b = (int)(c & 31);
        top = r > g ? r : g;
        if (b > top)
            top = b;
        for (t = 0; t < VOICES; t++) {
            int k = off >> t & 1 ? 0 : with_marks >> t & 1 ? most[p] : faint[p];
            if (selected >= 0)
                k = (k + 1) / 2;
            if (t == selected)
                ((pad_led_t)PAD_LED_AT)(leds, t, red[theme()], 0, 0, 0);
            else
                ((pad_led_t)PAD_LED_AT)(leds, t, pad_part(r, top, k), pad_part(g, top, k), pad_part(b, top, k), 0);
        }
        *todo &= ~LEDS_PADS;
    }
    ((fn2_t)WINDOW_LEDS_AT)(view, (word_t)todo);
}

// BANK E..H glow in their page's colour while it acts, wherever stock leaves the key dark.
// MUTE: stock lights it at its low level while tracks are muted outside MUTE mode, in the
// colour it has in there; that light turns green. Five of stock's low cyans, which it does
// not use, hold the colours.
#define GLOW_ENTRY 0x41

static void glow_palette(void)
{
    static const unsigned char entry[PAGES + 1] = {
        0, 16 * HUE_ACCENT + FULL, 16 * HUE_SWING + FULL, 16 * HUE_SLIDE + FULL, 16 * HUE_MUTE + FULL
    };
    static const word_t teal[3] = { 0x001a12, 0x00140e, 0x000d09 };     // by brightness
    int i;

    for (i = 0; i <= PAGES; i++) {
        word_t c = i == MUTES ? teal[theme()] : ((const word_t *)PALETTE_AT)[entry[i]];
        int k = i < PAGES ? 5 : 8;          // sixteenths; MUTE as bright as stock's low level
        ((palette_t)SET_PALETTE_AT)(GLOW_ENTRY + i, ((c >> 16 & 31) * k + 8) >> 4, ((c >> 8 & 31) * k + 8) >> 4, ((c & 31) * k + 8) >> 4);
    }
}

// The FX key's palette entry in a window: as a pad, with levels to match. 0 is dark, -1 is
// for stock to light: no window, or PAGE held, whose screen uses the key itself.
static int fx_light(void)
{
    static const unsigned char bright[PAGES] = { 16 * OUR_HUE + OUR_LEVEL + TEAL_HALF, 0, 16 * HUE_SWING + 10, 16 * HUE_SLIDE + 11 };
    static const unsigned char faint[PAGES] = { 16 * OUR_HUE + OUR_LEVEL + TEAL_FAINT, 0, 16 * HUE_SWING + 10, 16 * HUE_SLIDE + 4 };
    static const unsigned char dimmed[PAGES][2] = {
        { 16 * OUR_HUE + OUR_LEVEL + TEAL_FAINT, 16 * OUR_HUE + OUR_LEVEL + TEAL_FAINT }, { 0, 0 },
        { 16 * HUE_SWING + 5, 16 * HUE_SWING + 5 }, { 16 * HUE_SLIDE + 2, 16 * HUE_SLIDE + 5 }
    };
    int p = page, marked = with_marks >> FX & 1;

    if (p == NO_PAGE || IS_KEY_HELD(KEY_PAGE))
        return -1;
    if (selecting() && active_track() == FX)
        return FULL;                    // red
    if (efgh_off[p] >> FX & 1)
        return 0;
    if (selecting())
        return dimmed[p][marked];
    return marked ? bright[p] : faint[p];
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
        if (page == MUTES)
            lend_palette(page);
        ((fn2_t)SEND_LIGHT_AT)(LED_FX, (word_t)entry);
        return;
    }
    leds = ((fn0_t)LED_MANAGER_AT)();   // back to what stock has it at
    ((send_t)SEND_RECORD_AT)(leds, LED_FX, *(int *)(leds + LED_MODES + 4 * LED_FX),
                             *(int *)(leds + LED_HUES + 4 * LED_FX), *(signed char *)(leds + LED_LEVELS + LED_FX));
}

// Over the start of the routine that sends a light. Stock's record of the light, which other
// code reads, stays as stock has it. 1 when it was sent here.
int efgh_send_light(int light, int mode, int hue, int level)
{
    int entry = 0;

    if (light == LED_FX && fx_shown >= 0) {
        ((fn2_t)SEND_LIGHT_AT)(LED_FX, (word_t)fx_shown);
        return 1;
    }
    if (light == LED_MUTE) {
        if (mode == 1 && hue != HUE_SLIDE && level == (int)((fn0_t)LOW_LEVEL_AT)() && tracks_muted())
            entry = GLOW_ENTRY + PAGES;
    } else if (!mode && light >= LED_BANK_E && light < LED_BANK_E + PAGES && glows >> (light - LED_BANK_E) & 1)
        entry = GLOW_ENTRY + light - LED_BANK_E;
    if (entry)
        ((fn2_t)SEND_LIGHT_AT)((word_t)light, (word_t)entry);
    return entry != 0;
}

__asm__(
    ".globl efgh_send_light_site\n"
    "efgh_send_light_site:\n"
    "    move.l %sp@(20),%sp@-\n"
    "    move.l %sp@(20),%sp@-\n"
    "    move.l %sp@(20),%sp@-\n"
    "    move.l %sp@(20),%sp@-\n"
    "    jsr efgh_send_light\n"
    "    lea %sp@(16),%sp\n"
    "    tst.l %d0\n"
    "    jbeq 1f\n"
    "    rts\n"
    "1:  lea %sp@(-12),%sp\n"
    "    moveq #3,%d1\n"
    "    jmp 0x400a0444\n"
);

// One page a tick is looked at again.
static void look_at_glows(void)
{
    int i = beat, on = page_acts(i);
    word_t light = LED_BANK_E + i, leds;

    beat = (unsigned char)((i + 1) & (PAGES - 1));
    glow_palette();
    if ((glows >> i & 1) == on)
        return;
    glows ^= 1u << i;
    leds = ((fn0_t)LED_MANAGER_AT)();
    if (!*(word_t *)(leds + LED_MODES + 4 * light))
        ((fn2_t)SEND_LIGHT_AT)(light, on ? GLOW_ENTRY + i : 0);
}

static void look_at_marks(void)
{
    word_t pat = pattern();
    int t, s;

    with_marks = 0;
    marks_sum = 0;
    if (page == NO_PAGE || page == SWING)
        return;
    for (t = 0; t < TRACKS; t++) {
        word_t track = track_at(pat, t);
        const unsigned short *flags = (const unsigned short *)data_of(track);
        int steps = flags ? (int)((fn1_t)TRACK_STEPS_AT)(track) : 0;
        for (s = 0; s < steps && s < STEPS; s++)
            if (flags[s] & bits[(int)page]) {
                with_marks |= 1u << t;
                marks_sum = marks_sum * 31 + (word_t)(t * STEPS + s + 1);
            }
    }
}

// ---------------------------------------------------------------- the UI tick

// All that is shown, in one number.
static word_t state(void)
{
    word_t h = (word_t)(page + 1), s;

    if (page == NO_PAGE)
        return 0;
    h = h * 31 + efgh_off[(int)page];
    h = h * 31 + marks_sum;
    h = h * 31 + (selecting() ? (word_t)active_track() + 1 : 0);
    h = h * 31 + (word_t)box();
    if (page == SWING) {
        h = h * 31 + trigs;
        h = h * 31 + now.follow;
        h = h * 31 + (word_t)now.knob;
        for (s = 0; s < GROOVE; s++)
            h = h * 31 + (word_t)now.own[s];
    }
    return h;
}

// ev_tick, about 20 Hz.
void efgh_tick(char *ctrl)
{
    word_t s;

    find_window();
    if (whole)
        whole--;
    if (IS_KEY_HELD(KEY_NO) || IS_KEY_HELD(KEY_YES))
        whole = WHOLE;
    for (s = KEY_BANK; s < KEY_BANK + 8; s++)
        if (IS_KEY_HELD(s))
            whole = WHOLE;
    look_after_groove(pattern());
    look_at_glows();
    if (page == NO_PAGE) {
        taken = 0;
        holding = 0;
        cleared_in = 0;
        groove_cleared_in = 0;
        trigs = 0;
        return_palette();
    } else if (page != SWING)
        trigs = 0;
    if (trig_age < 255)
        trig_age++;
    for (s = 0; s < GROOVE; s++)        // a release that went elsewhere
        if (!(trigs >> s & 1) || IS_KEY_HELD(s))
            lost &= ~(1u << s);
        else if (lost >> s & 1)
            trigs &= ~(1u << s);
        else
            lost |= 1u << s;
    if (holding) {
        if (holding != window || !IS_KEY_HELD(KEY_PLAY) || !IS_KEY_HELD(KEY_FUNC))
            holding = 0;
        else {
            held++;
            if (held >= BOX_AFTER && box() <= 0) {
                word_t view = holding;
                holding = 0;
                clear_all(view);
            }
        }
    }
    look_at_marks();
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

// SWING: stock's window, and in it the knob, and a bar a step: up is late, down early.
// Under them a mark for each held step. The fraction is what knob D and the arrows turn:
// the last held step's whole shift, else the swing.
void efgh_swing_draw(word_t view, void *bmp)
{
    char left[16], right[16], *p;
    int s, knob = now.knob * 6, tenths = 500 + now.knob * 5, shift = knob;

    ((fn2_t)SWING_DRAW_AT)(view, (word_t)bmp);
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

// As stock's CLEAR PATTERN? box: its squares empty one by one, from the right.
static void draw_box(void *bmp, int left)
{
    int i;

    rect(bmp, 13, 18, 114, 45, 0);
    rect(bmp, 14, 19, 113, 19, 1);
    rect(bmp, 14, 44, 113, 44, 1);
    rect(bmp, 14, 19, 14, 44, 1);
    rect(bmp, 113, 19, 113, 44, 1);
    text(bmp, POPUP_FONT_AT, 64 - width(POPUP_FONT_AT, "CLEAR ALL TRACK MASKS?") / 2, 30, "CLEAR ALL TRACK MASKS?");
    for (i = 0; i < 4; i++) {
        int x = 48 + 8 * i;
        rect(bmp, x, 35, x + 4, 39, 1);
        if (i >= left)
            rect(bmp, x + 1, 36, x + 3, 38, 0);
    }
}

// ev_draw, after each compose: the box.
void efgh_overlay(char *bmp, void *ctrl)
{
    (void)ctrl;
    if (*(int *)(bmp + 4) >= 128 && *(int *)(bmp + 8) >= 64 && box() > 0)
        draw_box(bmp, box());
}
