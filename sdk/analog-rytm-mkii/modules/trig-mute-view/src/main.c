// SPDX-License-Identifier: GPL-3.0-or-later
// Trig Mute View for the Analog Rytm MKII: the TRIG MUTES window shows which tracks
// have trig mutes, laid out as the pads are, and can clear them all.
//
// FUNC + PLAY there clears the active track's mutes, as on stock. Kept down for about
// a second it clears every track's. FUNC + PLAY again, before anything else changes,
// puts back what the last clear took. All of it is the pattern being edited only.
//
// Two words of the window's vtable are replaced: its draw and its clear. The mutes are
// stock's own step bits, written through stock's setter. Nothing is saved, and nothing
// runs in the audio block.

#include "ar2-1.74.h"

#define TRACKS 13                       // the twelve voices and FX
#define FX 12
#define STEPS 64
#define HOLD 20                         // UI ticks, about 50 ms each

typedef unsigned word_t;
typedef word_t (*fn0_t)(void);
typedef word_t (*fn1_t)(word_t);
typedef word_t (*fn2_t)(word_t, word_t);
typedef word_t (*fn3_t)(word_t, word_t, word_t);
typedef void (*make_message_t)(word_t *count, int a, int b, word_t *scratch, const char *text);
typedef void (*fillrect_t)(void *bmp, int x0, int y0, int x1, int y1, int colour);
typedef void (*text_draw_t)(void *bmp, word_t font, int x, int y, int centred, int a5, const char *width, const char *fmt, ...);

#define IS_KEY_HELD(k) ((fn1_t)IS_KEY_HELD_AT)(k)

typedef struct { word_t bits[TRACKS][2]; } mutes_t;

static mutes_t before, after;           // the last clear: what was there, what it left
static word_t cleared_in;               // the pattern it was in, 0 when there is none to undo
static signed char cleared_track;       // the track it was on, -1 for all
static word_t holding;                  // the window whose FUNC + PLAY is still down
static unsigned char held;              // ... for this many ticks
static word_t shown;                    // what the window drew last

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

// What the window shows, in one number: the tracks, and whether a clear can be undone.
static word_t state(void)
{
    word_t pat = pattern();
    mutes_t now;

    read_mutes(pat, &now);
    return tracks(&now) | (word_t)can_undo(pat, &now) << TRACKS;
}

// ev_tick, about 20 Hz.
void trig_mute_tick(char *ctrl)
{
    if (!is_open(0)) {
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

// Stock's window first, then its inside again: the title and what FUNC + PLAY does on
// the left, the pads on the right, FX beside them. A track with mutes is turned over.
void trig_mute_draw(word_t view, void *bmp)
{
    word_t font = ((fn1_t)TEXT_FONT_AT)(TEXT_CTX_AT), s = state();
    int t;

    ((fn2_t)WINDOW_DRAW_AT)(view, (word_t)bmp);
    rect(bmp, 3, 16, 124, 47, 0);
    text(bmp, font, 5, 24, 0, "TRIG MUTES");
    if (s) {
        int undo = s >> TRACKS & 1;
        text(bmp, font, 5, 34, 0, undo ? "FUNC+PLAY:" : "FUNC+PLAY: CLR");
        text(bmp, font, 5, 44, 0, undo ? "UNDO CLEAR" : "HOLD: CLR ALL");
    }
    for (t = 0; t < TRACKS; t++) {
        int x = t == FX ? 59 : 73 + (TILE_W + 1) * (t & 3);
        int y = t == FX ? 18 : 18 + (TILE_H + 1) * (2 - (t >> 2));
        text(bmp, font, x + TILE_W / 2, y + 6, 1, name[t]);
        if (s & 1u << t)
            rect(bmp, x, y, x + TILE_W - 1, y + TILE_H - 1, -1);
    }
    shown = s;
}
