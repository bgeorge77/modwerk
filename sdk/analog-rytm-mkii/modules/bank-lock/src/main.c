// SPDX-License-Identifier: GPL-3.0-or-later
// Bank Lock for the Analog Rytm MKII: tap a BANK key twice and pattern select
// stays on, as if the key were held, until NO or another double tap. The
// locked bank's key flashes.
//
// Stock stays in pattern select for as long as it takes a BANK key as held:
// PatternSelectionView keeps the held keys in a mask, and only the release of
// the last one (or the CHOOSE PTN window that a tap opens) ends the mode. So a
// lock is a BANK press whose release stock never gets. While locked, every
// later BANK press reaches stock as it is and its release stops here, so the
// bank changes and the mode stays.
//
// The second tap of a double tap would go to the CHOOSE PTN window the first
// one opened, which takes it and closes on its release. The mod plays that
// release at once, so the window is gone when the press arrives, and stock
// takes the press as a new hold.
//
// The second tap decides on its release. Let go soon, it locks; held longer
// than HOLD it was a hold, as stock's: the TRIG keys pick patterns while it is
// down and the release goes back to normal. A double tap while locked ends the
// lock the same way, on the release of its second tap.
//
// NO ends the lock where PatternSelectionView gets it, not in ev_key: stock
// hands a key down its stack of windows, so NO arrives there only when no
// window above wanted it. FIXED VELOCITY, a menu or a message closes on the
// first NO and the lock ends on the next.
//
// Two stock words are replaced, both in the view's vtable: its key handler,
// for NO, and its LED routine, so stock does not relight the flashing key
// while it is dark.
//
// The key handler runs early (order 2, after the base's own two), so every
// other mod sees the BANK keys as stock does: held while locked.
//
// Nothing is saved, and the audio interrupt runs none of this.

#include "ar2-1.74.h"

#define KEY_NO 0x45
#define KEY_CHAIN 0x82
#define KEY_BANK 0xc0               // BANK A, to 0xc7 for H
#define BANKS 8
#define TRIG_KEYS 16                // keys 0 to 15
#define DOWN 1
#define FUNC 2
#define REPEAT 8

#define DOUBLE 10                   // UI ticks (about 50 ms each) from the first press
                                    // to the second, at most, for a double tap
#define HOLD 6                      // a second tap down for longer is a hold, not a lock
#define BLINK 4                     // ticks dark, then as many lit

#define U8(at) (*(volatile unsigned char *)(at))
#define U32(at) (*(volatile unsigned *)(at))

typedef unsigned (*is_key_held_t)(int key);
typedef void (*event_ctor_t)(void *event, int key, int flags, int when, int velocity);
typedef void (*event_dtor_t)(void *event);
typedef unsigned (*view_key_t)(void *view, void *event);
typedef void (*view_leds_t)(void *view, void *what);
typedef void (*set_select_t)(unsigned editor, int on);
typedef unsigned (*led_manager_t)(void);
typedef void (*led_set_t)(unsigned manager, int led, int on, int blink, int level);
#define IS_KEY_HELD ((is_key_held_t)IS_KEY_HELD_AT)
#define EVENT_CTOR ((event_ctor_t)KEY_EVENT_CTOR_AT)
#define EVENT_DTOR ((event_dtor_t)KEY_EVENT_DTOR_AT)
#define VIEW_KEY ((view_key_t)VIEW_KEY_AT)
#define VIEW_LEDS ((view_leds_t)VIEW_LEDS_AT)
#define SET_SELECT ((set_select_t)SET_SELECT_AT)
#define LED_MANAGER ((led_manager_t)LED_MANAGER_AT)
#define LED_SET ((led_set_t)LED_SET_AT)

extern int core_key(void *brain, void *event);
// Improved DIRECT START's: 1 while FUNC + TRIG repeats a pattern. Without that mod the
// name (weak in build.json) points at the core's zero bytes, and is not called.
extern int direct_start_repeats(unsigned view);
extern char core_zero[];

static unsigned view;               // PatternSelectionView, once a key has reached it
static unsigned char locked;
static unsigned char replaying;     // the release this mod plays is going round
static unsigned char tapped;        // the BANK key pressed last, 0 for none
static unsigned char second;        // a double tap's second press, still down
static unsigned char leaving;       // it came while locked: its release ends the lock
static unsigned char ended;         // NO's press ended the lock: its release stops here too
static unsigned char flashing;      // the bank whose key flashes, + 1
static unsigned short looping;      // TRIG keys pressed with FUNC under a lock, not shown to stock
static unsigned char dark;          // and it is in the dark half
static unsigned ticks, tapped_at, flashing_at;

static int repeats_pattern(void)
{
    volatile unsigned at = (unsigned)direct_start_repeats, none = (unsigned)core_zero;
    return at != none && direct_start_repeats(view);
}

// The view is where it was last seen: nothing is read or written through a
// pointer that is no longer PatternSelectionView.
static int seen(void)
{
    if (view && U32(view) == VIEW_VTABLE)
        return 1;
    view = 0;
    return 0;
}

// The CHOOSE PTN window is up, and it is this key's.
static int choosing(int key)
{
    unsigned ref;

    if (!seen())
        return 0;
    ref = U32(view + VIEW_WINDOW_REF);
    return ref && U32(ref + 4) && U32(U32(view + VIEW_WINDOW) + WINDOW_KEY) == (unsigned)key;
}

// The locked bank's key flashes once the lock has settled, not while a second
// tap is still down: BLINK ticks dark, BLINK ticks lit, through the routine
// stock lights the BANK keys with, so stock relighting them lasts a tick at
// most. A key that stops flashing goes back to what stock shows: lit for the
// bank the TRIG keys are on.
static void flash(void)
{
    int bank, want;

    if (!seen()) {
        flashing = 0;
        return;
    }
    bank = U32(U32(view + VIEW_EDITOR) + EDITOR_BANK) & (BANKS - 1);
    want = locked && !second ? bank + 1 : 0;
    if (flashing && flashing != want)
        LED_SET(LED_MANAGER(), LED_BANK + flashing - 1, flashing - 1 == bank, 0, 15);
    if (want) {
        if (flashing != want)
            flashing_at = ticks;
        dark = !((ticks - flashing_at) / BLINK & 1);
        LED_SET(LED_MANAGER(), LED_BANK + want - 1, !dark, 0, 15);
    }
    flashing = want;
}

// As stock's own release of the last BANK key, without the CHOOSE PTN window: a
// held TRIG key keeps the mode, and its release ends it, as on stock.
static void unlock(void)
{
    locked = 0;
    leaving = 0;
    if (!seen())
        return;
    U32(view + VIEW_BANKS) = 0;
    U8(view + VIEW_TAP) = 0;
    if (!U32(view + VIEW_TRIGS))
        SET_SELECT(U32(view + VIEW_EDITOR), 0);
    flash();
}

int bank_lock_key(void *brain, void *event)
{
    unsigned key = U32((unsigned)event + EVENT_KEY), flags = U32((unsigned)event + EVENT_FLAGS);
    int twice;

    if (ended && key == KEY_NO && !(flags & DOWN)) {
        ended = 0;
        return 1;                   // no view gets the release of a press it never had
    }
    if (replaying || key < KEY_BANK || key >= KEY_BANK + BANKS)
        return 0;
    if (!(flags & DOWN)) {
        if (!locked)
            return 0;
        if (key == second) {
            second = 0;
            if (leaving || ticks - tapped_at > HOLD)
                unlock();           // a double tap out, or a hold that is over
            else
                flash();
        }
        return !(flags & FUNC);     // stock ends pattern select on a release without FUNC
    }
    if (flags & (FUNC | REPEAT))
        return 0;                   // FUNC + BANK stays stock's
    twice = tapped == key && ticks - tapped_at <= DOUBLE;
    tapped = twice ? 0 : key;
    tapped_at = ticks;              // of a second press too: its hold is timed from here
    if (locked) {
        if (twice) {
            second = key;
            leaving = 1;
            flash();
        }
        return 0;                   // stock changes bank, or keeps it
    }
    if (twice && choosing(key)) {
        long release[KEY_EVENT_BYTES / 4 + 2];

        replaying = 1;
        EVENT_CTOR(release, key, 0, 0, 127);
        core_key(brain, release);   // closes the window, as a second tap does
        EVENT_DTOR(release);
        replaying = 0;
        locked = 1;
        second = key;
    }
    return 0;                       // the press goes on to stock: a hold
}

// PatternSelectionView's key handler, in stock's place.
unsigned bank_lock_view_key(void *at, void *event)
{
    unsigned flags = U32((unsigned)event + EVENT_FLAGS);
    unsigned key = U32((unsigned)event + EVENT_KEY);

    view = (unsigned)at;
    // FUNC + TRIG keys loop steps (Roll Repeat). It lets the first key through,
    // which in DIRECT START and DIRECT JUMP would pick a pattern. Under a lock it
    // does not while playing, as stock's other two modes never do, unless it is
    // Improved DIRECT START's repeat.
    if (key < TRIG_KEYS) {
        if (locked && (flags & (DOWN | FUNC)) == (DOWN | FUNC) && U32(SEQ_PLAYING) == 1
            && !repeats_pattern()) {
            looping |= 1 << key;
            return 1;
        }
        if (looping >> key & 1) {
            if (!(flags & DOWN))
                looping &= ~(1 << key);
            if (!(flags & DOWN) || (flags & REPEAT))
                return 1;
            looping &= ~(1 << key);     // a new press: its release went elsewhere
        }
    }
    if (locked && key == KEY_NO && (flags & (DOWN | FUNC | REPEAT)) == DOWN
        && !IS_KEY_HELD(KEY_CHAIN)) {   // CHAIN + NO is stock's, here
        second = 0;
        unlock();
        ended = 1;
        return 1;
    }
    return VIEW_KEY(at, event);
}

// Its LED routine, in stock's place. In pattern select stock lights the bank's
// key again on every frame. While the key is in its dark half, the LED
// manager's record of it says lit for the length of stock's routine, so stock's
// write changes nothing and sends nothing, and the key stays dark with no
// flicker.
void bank_lock_view_leds(void *at, void *what)
{
    volatile unsigned *mode = 0;

    if (flashing && dark) {
        mode = (volatile unsigned *)(LED_MANAGER() + (LED_BANK + flashing - 1) * 4 + LED_MODE);
        if (*mode == 0)
            *mode = 1;
        else
            mode = 0;
    }
    VIEW_LEDS(at, what);
    if (mode && *mode == 1)
        *mode = 0;
}

// Stock drops a TRIG key from its held list only when that key's release
// reaches PatternSelectionView while pattern select is on. A release that goes
// elsewhere leaves the key listed for good: pattern select then never ends, and
// RECORD, PLAY and STOP stay copy, clear and paste, so the sequencer cannot be
// started or stopped. Stock can get there alone; a lock keeps pattern select on
// long enough to make it likely. So a listed key that is not down is dropped,
// and with it gone the mode ends as it would have on that key's release.
static void stale(void)
{
    unsigned held, now, key, ref;

    if (!seen())
        return;
    held = U32(view + VIEW_TRIGS);
    if (!held)
        return;
    now = held;
    for (key = 0; key < TRIG_KEYS; key++)
        if ((now >> key & 1) && !IS_KEY_HELD(key))
            now &= ~(1u << key);
    if (now == held)
        return;
    U32(view + VIEW_TRIGS) = now;
    ref = U32(view + VIEW_WINDOW_REF);
    if (!now && !U32(view + VIEW_BANKS) && !(ref && U32(ref + 4))
        && U8(U32(view + VIEW_EDITOR) + EDITOR_SELECT))
        SET_SELECT(U32(view + VIEW_EDITOR), 0);
}

// Stock can leave pattern select by itself (a screen that does not allow it):
// the lock ends with it, and no BANK key stays held behind it.
void bank_lock_tick(void *ctrl)
{
    (void)ctrl;
    ticks++;
    if (locked) {
        if (!seen()) {
            locked = second = leaving = 0;
        } else if (!(U8(U32(view + VIEW_EDITOR) + EDITOR_SELECT) && U32(view + VIEW_BANKS))) {
            locked = second = leaving = 0;
            U32(view + VIEW_BANKS) = 0;
            U8(view + VIEW_TAP) = 0;
        }
    }
    stale();
    if (locked || flashing)
        flash();                    // the bank can change under a lock
}
