// SPDX-License-Identifier: GPL-3.0-or-later
// Trig Mute View for the Analog Rytm MKII: the TRIG MUTES window shows which tracks
// have trig mutes, laid out as the pads are, and can clear them all.
//
// FUNC + PLAY there clears the active track's mutes, as on stock. Kept down for about
// a second it clears every track's. FUNC + PLAY again, before anything else changes,
// puts back what the last clear took. All of it is the pattern being edited only.
//
// MUTE in the window turns the pads into switches, as in MUTE mode: a track switched off
// plays all its trigs and keeps its mutes. The switches hold for every pattern until
// power-off. MUTE again, or closing the window, gives the pads back.
//
// The footer's right end says so while something is muted: TRIG MUTE when trig mutes
// hold back trigs of the playing pattern, TRK MUTE when tracks are muted or soloed.
//
// Four words of the window's vtable are replaced: its keys, draw, LEDs and clear. So is
// the pad hit's word in the two keyboard views' (a switch must not sound). The
// mutes are stock's own step bits, written through stock's setter. Where the sequencer
// tests that bit, twice a step, it asks for the track's switch too. Nothing is saved.

#include "ar2-1.74.h"

#define TRACKS 13                       // the twelve voices and FX
#define FX 12
#define STEPS 64
#define VOICES 12
#define LOOK 4                          // UI ticks between looks at the playing pattern
#define HOLD 20                         // UI ticks, about 50 ms each

typedef unsigned word_t;
typedef word_t (*fn0_t)(void);
typedef word_t (*fn1_t)(word_t);
typedef word_t (*fn2_t)(word_t, word_t);
typedef word_t (*fn3_t)(word_t, word_t, word_t);
typedef void (*make_message_t)(word_t *count, int a, int b, word_t *scratch, const char *text);
typedef void (*fillrect_t)(void *bmp, int x0, int y0, int x1, int y1, int colour);
typedef void (*text_draw_t)(void *bmp, word_t font, int x, int y, int centred, int a5, const char *width, const char *fmt, ...);

// state()
#define S_OFF 13
#define S_UNDO (1u << 26)
#define S_SWITCHING (1u << 27)
#define S_FUNC (1u << 28)

#define IS_KEY_HELD(k) ((fn1_t)IS_KEY_HELD_AT)(k)

typedef void (*pad_led_t)(word_t leds, int track, word_t r, word_t g, word_t b, word_t blink);

typedef struct { word_t bits[TRACKS][2]; } mutes_t;

static mutes_t before, after;           // the last clear: what was there, what it left
static word_t cleared_in;               // the pattern it was in, 0 when there is none to undo
static signed char cleared_track;       // the track it was on, -1 for all
static word_t holding;                  // the window whose FUNC + PLAY is still down
static unsigned char held;              // ... for this many ticks
static word_t shown;                    // what the window drew last
static unsigned char switching;         // the pads are switches
static word_t taken;                    // keys whose press was taken: a bit a pad, FX, MUTE
static word_t hushed;                   // pads whose hit was kept from stock, a bit each
static unsigned char mark;              // what the footer should say: MARK_TRIG, MARK_TRACK
static unsigned char beat;

#define MARK_TRIG 1
#define MARK_TRACK 2
#define TAKEN_MUTE 13

// A bit a track whose trig mutes are switched off. The sequencer reads it.
volatile word_t trig_mute_off;

static const char name[TRACKS][3] = { "BD", "SD", "RS", "CP", "BT", "LT", "MT", "HT", "CH", "OH", "CY", "CB", "FX" };

// ---------------------------------------------------------------- the pattern's mutes

static word_t pattern(void)
{
    return ((fn1_t)PATTERN_AT)(((fn0_t)PROJECT_SINGLETON_AT)());
}

static int active_track(void)
{
    return (int)((fn1_t)ACTIVE_TRACK_AT)(((fn1_t)SEQ_EDIT_AT)(((fn0_t)PROJECT_SINGLETON_AT)()));
}

static void read_mutes(word_t pat, mutes_t *m)
{
    int t, s;

    for (t = 0; t < TRACKS; t++) {
        word_t track = ((fn2_t)PATTERN_TRACK_AT)(pat, (word_t)t);
        const unsigned short *flags = (const unsigned short *)((fn1_t)*(word_t *)(*(word_t *)track + TRACK_FLAGS))(track);
        int steps = flags ? (int)((fn1_t)TRACK_STEPS_AT)(track) : 0;
        m->bits[t][0] = m->bits[t][1] = 0;
        for (s = 0; s < steps && s < STEPS; s++)
            if (flags[s] & STEP_MUTE)
                m->bits[t][s >> 5] |= 1u << (s & 31);
    }
}

// Every step in `which` gets its mute, or loses it.
static void write_mutes(word_t pat, const mutes_t *which, int on)
{
    int t, s;

    for (t = 0; t < TRACKS; t++)
        for (s = 0; s < STEPS; s++)
            if (which->bits[t][s >> 5] >> (s & 31) & 1)
                ((fn3_t)SET_MUTE_AT)(((fn2_t)PATTERN_TRACK_AT)(pat, (word_t)t), (word_t)s, (word_t)on);
}

// By hand: a plain assignment would call memcpy, which a module does not have.
static void copy(mutes_t *to, const mutes_t *from)
{
    volatile word_t *d = &to->bits[0][0];
    const word_t *f = &from->bits[0][0];
    int i;

    for (i = 0; i < TRACKS * 2; i++)
        d[i] = f[i];
}

static int same(const mutes_t *a, const mutes_t *b)
{
    int t;

    for (t = 0; t < TRACKS; t++)
        if (a->bits[t][0] != b->bits[t][0] || a->bits[t][1] != b->bits[t][1])
            return 0;
    return 1;
}

// A bit a track that has any.
static word_t tracks(const mutes_t *m)
{
    word_t r = 0;
    int t;

    for (t = 0; t < TRACKS; t++)
        if (m->bits[t][0] | m->bits[t][1])
            r |= 1u << t;
    return r;
}

// FUNC + PLAY would put the last clear back: same pattern, not touched since, and for
// one track's clear that track still the active one.
static int can_undo(word_t pat, const mutes_t *now)
{
    return cleared_in && cleared_in == pat && same(now, &after) && !same(&before, &after)
        && (cleared_track < 0 || cleared_track == active_track());
}

// ---------------------------------------------------------------- the sequencer

// In place of its two tests of the step word's mute bit (6 bytes each). The track is at
// 92(sp) there. Only d0 and fp change, as in the code replaced: d0 is the bit, or 0 when
// the track is switched off.
__asm__(
    ".globl trig_mute_test_a\n"
    "trig_mute_test_a:\n"               // moveq #4,d0; and.l d4,d0; movea.l d1,fp
    "    movea.l %d1,%fp\n"
    "    moveq #4,%d0\n"
    "    and.l %d4,%d0\n"
    "    jbne trig_mute_switch\n"
    "    rts\n"
    ".globl trig_mute_test_b\n"
    "trig_mute_test_b:\n"               // moveq #4,d0; movea.w (0,fp,a2.l),fp; d0 is masked after
    "    movea.w %fp@(0,%a2:l),%fp\n"
    "    moveq #4,%d0\n"
    "trig_mute_switch:\n"
    "    move.l %d1,%sp@-\n"
    "    move.l %d2,%sp@-\n"
    "    move.l %sp@(104),%d2\n"
    "    move.l trig_mute_off,%d1\n"
    "    btst %d2,%d1\n"
    "    jbeq 1f\n"
    "    moveq #0,%d0\n"
    "1:  move.l %sp@+,%d2\n"
    "    move.l %sp@+,%d1\n"
    "    rts\n"
);

// A step of the playing pattern has a trig that its mute holds back.
static int holds_back(void)
{
    word_t project = ((fn0_t)PROJECT_SINGLETON_AT)(), pat;
    unsigned index = *(volatile unsigned char *)PLAYING_PATTERN_AT;
    int t, s;

    pat = index < PATTERNS ? project + PATTERN_FIRST + PATTERN_SIZE * index : pattern();
    for (t = 0; t < TRACKS; t++) {
        word_t track;
        const unsigned short *flags;
        int steps;

        if (trig_mute_off >> t & 1)
            continue;
        track = ((fn2_t)PATTERN_TRACK_AT)(pat, (word_t)t);
        flags = (const unsigned short *)((fn1_t)*(word_t *)(*(word_t *)track + TRACK_FLAGS))(track);
        steps = flags ? (int)((fn1_t)TRACK_STEPS_AT)(track) : 0;
        for (s = 0; s < steps && s < STEPS; s++)
            if ((flags[s] & STEP_MUTE) && (((fn2_t)HAS_TRIG_AT)(track, (word_t)s) & 0xff))
                return 1;
    }
    return 0;
}

// Tracks silenced in MUTE mode: a solo mutes the others.
static int tracks_muted(void)
{
    word_t solo = *(volatile word_t *)SOLO_MASK_AT, mute = *(volatile word_t *)MUTE_MASK_AT;

    return ((solo ? ~solo : mute) & ((1u << VOICES) - 1)) != 0;
}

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

// The window (any, for 0) is on the view stack.
static int is_open(word_t view)
{
    word_t brain = *(volatile word_t *)BRAIN_AT, views = brain ? *(word_t *)(brain + BRAIN_VIEWS) : 0, node;
    int n;

    if (!views)
        return 0;
    for (node = *(word_t *)(views + MANAGER_LAST), n = 0; node && node != views + MANAGER_LIST && n < 32;
         node = *(word_t *)(node + 4), n++) {
        word_t v = *(word_t *)(node + 8);
        if (v && (!view || v == view) && *(word_t *)v == WINDOW_VTABLE)
            return 1;
    }
    return 0;
}

// In stock's place for FUNC + PLAY in the window.
int trig_mute_clear(word_t view)
{
    word_t pat = pattern();
    mutes_t now;

    holding = view;
    held = 0;
    read_mutes(pat, &now);
    if (can_undo(pat, &now)) {
        write_mutes(pat, &before, 1);
        cleared_in = 0;
        if (cleared_track < 0)
            holding = 0;                // kept down, it does not clear them all again
        message(view, "UNDO CLEAR");
        return 1;
    }
    copy(&before, &now);
    ((fn1_t)WINDOW_CLEAR_AT)(view);
    read_mutes(pat, &after);
    cleared_track = (signed char)active_track();
    cleared_in = pat;
    return 1;
}

static void clear_all(word_t view)
{
    word_t pat = pattern();
    mutes_t now;

    read_mutes(pat, &now);
    if (cleared_in != pat || !same(&now, &after))
        copy(&before, &now);            // else the press's own track is in `before` already
    write_mutes(pat, &now, 0);
    read_mutes(pat, &after);
    cleared_track = -1;
    cleared_in = pat;
    message(view, "CLEAR ALL MUTES");
}

// The window's keys. The pads are only switches between MUTE and MUTE; TRK or FUNC with
// one is stock's. A key taken here keeps its release.
int trig_mute_key(word_t view, char *ev)
{
    int key = *(int *)(ev + EV_KEY), flags = *(int *)(ev + EV_FLAGS), t = -1;

    if (key == KEY_MUTE)
        t = TAKEN_MUTE;
    else if (key == KEY_FX)
        t = FX;
    else if (key >= KEY_PAD && key < KEY_PAD + VOICES)
        t = key - KEY_PAD;
    if (t < 0)
        return (int)((fn2_t)WINDOW_KEY_AT)(view, (word_t)ev);
    if (!(flags & FLAG_DOWN) || (flags & FLAG_REPEAT)) {
        if (!(taken >> t & 1))
            return (int)((fn2_t)WINDOW_KEY_AT)(view, (word_t)ev);
        if (!(flags & FLAG_DOWN))
            taken &= ~(1u << t);
        return 1;
    }
    if ((flags & FLAG_FUNC) || IS_KEY_HELD(KEY_TRK) || (t != TAKEN_MUTE && !switching)) {
        taken &= ~(1u << t);
        return (int)((fn2_t)WINDOW_KEY_AT)(view, (word_t)ev);
    }
    taken |= 1u << t;
    if (t == TAKEN_MUTE)
        switching = !switching;
    else
        trig_mute_off ^= 1u << t;
    beat = 0;
    return 1;
}

// Pad hits reach stock's keyboard views by a path of their own, not as keys. MUTE mode
// takes them all; here a switch's hit is kept from sounding, recording and selecting its
// track, with all that follows it until the pad is let go.
static int hushed_hit(const char *ev)
{
    word_t t = *(const word_t *)(ev + HIT_TRACK), kind = *(const word_t *)(ev + HIT_KIND), bit;
    int r;

    if (t >= VOICES)
        return 0;
    bit = 1u << t;
    if (kind == HIT_PRESS) {
        hushed &= ~bit;
        if (switching && !IS_KEY_HELD(KEY_FUNC) && !IS_KEY_HELD(KEY_TRK))
            hushed |= bit;
    }
    r = (hushed & bit) != 0;
    if (kind == HIT_RELEASE)
        hushed &= ~bit;
    return r;
}

int trig_mute_pads(word_t pads, char *ev)
{
    return hushed_hit(ev) ? 1 : (int)((fn2_t)KEYBOARD_PADS_AT)(pads, (word_t)ev);
}

int trig_mute_chro_pads(word_t pads, char *ev)
{
    return hushed_hit(ev) ? 1 : (int)((fn2_t)CHROMATIC_PADS_AT)(pads, (word_t)ev);
}

// The window's LEDs. As switches the pads are lit as in MUTE mode: green plays all its
// trigs, dark has trig mutes working.
void trig_mute_leds(word_t view, word_t *todo)
{
    if (switching && (*todo & LEDS_PADS)) {
        word_t leds = ((fn0_t)LED_MANAGER_AT)(), on = shown & ~trig_mute_off;
        const word_t *green = (const word_t *)(PAD_GREEN_AT + 12 * ((int)((fn0_t)LED_THEME_AT)() / 2));
        int t;

        for (t = 0; t < VOICES; t++) {
            int dark = on >> t & 1;
            ((pad_led_t)PAD_LED_AT)(leds, t, dark ? 0 : green[0], dark ? 0 : green[1], dark ? 0 : green[2], 0);
        }
        *todo &= ~LEDS_PADS;
    }
    ((fn2_t)WINDOW_LEDS_AT)(view, (word_t)todo);
}

// What the window shows, in one number: the tracks with mutes, the tracks switched off,
// whether a clear can be undone, whether the pads are switches and whether FUNC is down.
static word_t state(void)
{
    word_t pat = pattern();
    mutes_t now;

    read_mutes(pat, &now);
    return tracks(&now) | trig_mute_off << S_OFF | (can_undo(pat, &now) ? S_UNDO : 0)
        | (switching ? S_SWITCHING : 0) | (IS_KEY_HELD(KEY_FUNC) ? S_FUNC : 0);
}

// ev_tick, about 20 Hz.
void trig_mute_tick(char *ctrl)
{
    if (beat-- == 0) {
        unsigned char now = (unsigned char)((holds_back() ? MARK_TRIG : 0) | (tracks_muted() ? MARK_TRACK : 0));
        beat = LOOK - 1;
        if (now != mark)
            ctrl[0x20] = 1;
        mark = now;
    }
    if (!is_open(0)) {
        switching = 0;
        taken = 0;
        holding = 0;
        cleared_in = 0;
        return;
    }
    if (holding) {
        if (!is_open(holding) || !IS_KEY_HELD(KEY_PLAY) || !IS_KEY_HELD(KEY_FUNC))
            holding = 0;
        else if (++held >= HOLD) {
            word_t view = holding;
            holding = 0;
            clear_all(view);
        }
    }
    if (state() != shown)
        ctrl[0x20] = 1;                 // compose the screen again
}

// ---------------------------------------------------------------- drawing: y counts down from the top row (0) here

static void rect(void *bmp, int x0, int y0, int x1, int y1, int colour)
{
    ((fillrect_t)FILLRECT_AT)(bmp, x0, 63 - y1, x1, 63 - y0, colour);
}

static void text(void *bmp, word_t font, int x, int y, int centred, const char *t)
{
    ((text_draw_t)TEXT_DRAW_AT)(bmp, font, x, 63 - y, centred, 0, t, "%s", t);
}

#define TILE_W 12
#define TILE_H 9

// Stock's window first, then its inside again: the title and what the keys do on the
// left, the pads on the right, FX beside them. A track with mutes is a white box, a track
// switched off an outline.
void trig_mute_draw(word_t view, void *bmp)
{
    word_t font = ((fn1_t)TEXT_FONT_AT)(TEXT_CTX_AT), s = state(), any = s & ((1u << TRACKS) - 1);
    const char *a = any ? "FUNC+PLAY: CLR" : "", *b = "MUTE: ON/OFF";
    int t;

    ((fn2_t)WINDOW_DRAW_AT)(view, (word_t)bmp);
    rect(bmp, 3, 16, 124, 47, 0);
    text(bmp, font, 5, 24, 0, "TRIG MUTES");
    if (s & S_SWITCHING) {
        rect(bmp, 3, 18, 50, 26, -1);
        a = "PADS: ON/OFF";
        b = "MUTE: EXIT";
    }
    if (s & S_UNDO) {
        a = "FUNC+PLAY:";
        b = "UNDO CLEAR";
    } else if ((s & S_FUNC) && any) {
        a = "FUNC+PLAY: CLR";
        b = "HOLD: CLR ALL";
    }
    text(bmp, font, 5, 34, 0, a);
    text(bmp, font, 5, 44, 0, b);
    for (t = 0; t < TRACKS; t++) {
        int x = t == FX ? 59 : 73 + (TILE_W + 1) * (t & 3);
        int y = t == FX ? 18 : 18 + (TILE_H + 1) * (2 - (t >> 2));
        int r = x + TILE_W - 1, e = y + TILE_H - 1;
        text(bmp, font, x + TILE_W / 2 - 1, y + 6, 1, name[t]);
        if (s >> (S_OFF + t) & 1) {
            int l = x - 1;              // one wider, so that it keeps clear of the name
            rect(bmp, l, y, r, y, 1);
            rect(bmp, l, e, r, e, 1);
            rect(bmp, l, y, l, e, 1);
            rect(bmp, r, y, r, e, 1);
        } else if (s >> t & 1)
            rect(bmp, x, y, r - 1, e, -1);
    }
    shown = s;
}

// Every pixel of a row, or every one of a block, is lit.
static int lit(const char *bmp, int x0, int y0, int x1, int y1)
{
    int stride = *(const int *)(bmp + 12), x, y;
    const word_t *words = *(const word_t *const *)(bmp + 16);

    for (x = x0; x <= x1; x++)
        for (y = y0; y <= y1; y++)
            if (!(words[x * stride + ((63 - y) >> 5)] & 0x80000000u >> ((63 - y) & 31)))
                return 0;
    return 1;
}

// ev_draw, after each compose: the footer's mark. Stock's footer is known by its white
// band and the line after its first box; a chain there leaves room for the short word.
// The mark fills its whole box, rows 56 to 62 out to the right edge.
void trig_mute_mark(char *bmp, void *ctrl)
{
    const char *t;
    int x;

    (void)ctrl;
    if (!mark || *(int *)(bmp + 4) < 128 || *(int *)(bmp + 8) < 64)
        return;
    if (!lit(bmp, 50, 55, 127, 55) || !lit(bmp, 50, 63, 127, 63) || lit(bmp, 48, 55, 48, 55)
        || lit(bmp, 107, 54, 127, 54) || !lit(bmp, 107, 56, 115, 62))
        return;
    if (!lit(bmp, 86, 56, 106, 62)) {
        t = "MUTE";
        x = 107;
    } else if (mark == (MARK_TRIG | MARK_TRACK)) {
        t = "MUTES";
        x = 102;
    } else if (mark == MARK_TRIG) {
        t = "TRIG MUTE";
        x = 88;
    } else {
        t = "TRK MUTE";
        x = 90;
    }
    rect(bmp, x, 56, 127, 62, 0);
    text(bmp, ((fn1_t)TEXT_FONT_AT)(TEXT_CTX_AT), x + 1, 61, 0, t);
}
