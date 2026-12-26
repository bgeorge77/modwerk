// SPDX-License-Identifier: GPL-3.0-or-later
// Page, Roll, Catch Looping (Roll Repeat) for the Analog Rytm MKII: hold PAGE,
// then hold TRIG 13 to 16 to repeat the last 1/32, 1/16, 1/8 or 1/4 of the whole
// pattern. PAGE and TRIG 9 to 12 set the pattern's SCALE to 1/2X, 3/4X, 1X or 3/2X, and
// the rolls follow it: at 3/2X they are triplets (1/48, 1/24, 1/12, 1/6). In ADVANCED they
// set MASTER SCALE, and every track plays at its own speed times that. Hold FUNC and
// two or more TRIG keys to loop the steps from the first to the last of them. The pads and FX choose which tracks take part, in one choice
// that stock's page loops, the rolls and the catch loops share.
//
// Stock's page playback keeps a list of steps per track and plays
// list[step % count] while the real step counter runs on. A roll is a short
// list there, so the sequencer does the repeating, with its own locks, swing
// and micro timing, and the pattern comes back where it would have been.
//
// A roll whose hits do not fall on the track's own steps (1/32) keeps
// that short list, but its hits are queued here: stock's own step is held back at
// the one call that prepares it (roll_repeat_prepare), and the same stock routine is
// asked for a step whenever a hit is due. Stock's counters never leave their pace.
//
// roll_repeat_block runs at the END of the audio block (ev_render_out), never at
// its start: ev_render_in comes before stock reads how far the codec's receive DMA
// has got (0x4011fb8e), and a frame's delay there (21 us) makes it take the slot
// still being filled, a click in all that is fed from the voices' digital copy.
//
// The keys only say what is wanted. roll_repeat_block, once an audio block,
// is the one place that touches the sequencer, with interrupts masked. It
// takes a new roll or range to every track at once, then only looks at TURN
// tracks a block: the send effects need the time, and stock leaves a whole pulse
// (8 ms at 300 BPM) between a counter that moves and the next step it prepares.
// It rebuilds the player's page loop from stock's own page and track choices, and
// keeps each track's pass and loop counts as if no roll had run, so 1ST and A:B
// trigs land on the right pass during a roll and after it.

#include "ar2-1.74.h"

#define TRACKS 13
#define KEY_FUNC 0x80
#define KEY_PAGE 0x84
#define KEY_PAD 0x90                // BD, to 0x9b for CB
#define KEY_FX 0x10
#define PADS 12
#define FX 12                       // its place after the pads, as a track too
#define KEY_SPEED 8                 // TRIG 9 to 12: 1/2X, 3/4X, 1X, 3/2X, stock's 4 to 1
#define SPEED_KEYS 4
#define SPEED_OF(key) (12 - (key))
#define UNITY 2                     // 1X
#define UNITY_PULSES 6
#define KEY_FIRST 12                // TRIG 13
#define ROLL_KEYS 4
#define FLAG_DOWN 1
#define FLAG_REPEAT 8
#define THIRTYSECOND 3              // pulses
#define PULSE 900000                // stock's clock counts this much a pulse
#define THIRD 300000
#define SLOWEST 6                   // 1/8X: 48 pulses a step
#define SLOWEST_PULSES 48
#define GRID 48                     // pulses after which every roll is back at its start
#define SLOTS 3                     // events stock keeps ready for a track
#define EVENT_BYTES 56
#define MAX_STEPS 64
#define RANGE 16                    // `want` for a loop between two keys
#define EARLY 3                     // pulses a key may come before the one step it
                                    // rolls, 0 to roll the step that sounds
#define PAGE_STEPS 16
#define TURN 2                      // tracks looked at a block: all in 4.7 ms
#define ROOMY 20                    // blocks a pulse (up to 185 BPM) for one job a block: a look
                                    // at one track or one step prepared. Either is mostly the
                                    // fetching of its code, which no other block needs
#define SAY_TICKS 40                // of ev_tick, about a second
#define SHARE 2                     // steps prepared in a block when a roll starts or ends and the
                                    // next pulse is near (about 2000 instructions each), else one
#define PART 3                      // tracks taken to another roll in a block (about 450 each)
#define PARTS ((TRACKS + PART - 1) / PART)

#define DIM 0x5c                    // stock's palette: 0x51 to 0x5f is purple
#define BRIGHT 0x5f
#define TEAL 0x4d                   // TRIG 9 to 12 under PAGE, and
#define TEAL_BRIGHT 0x4e            // the pattern's speed now: two of stock's cyans, ours while these lights are on
#define PAGE_FREE 0x34              // a page key under PAGE: a low yellow (stock's are dim red, 0x08,
#define PAGE_LOOPS 0x1f             // and red, 0x0f); green once the page is in the loop
#define RUNNING 0x65                // the running light, a dim white
#define RUNNING_RANGE 0x6f          // stock's own white, over the keys of a range
#define HINT 0x56                   // all 16 with FUNC held: two of them make a loop
#define TAKES_PART 0x18             // a pad in the loop: the green stock's PAGE screen has
#define LEFT_OUT 0x00

#define U8(at) (*(volatile unsigned char *)(at))
#define S8(at) (*(volatile signed char *)(at))
#define S16(at) (*(volatile short *)(at))
#define U16(at) (*(volatile unsigned short *)(at))
#define U32(at) (*(volatile unsigned *)(at))

typedef unsigned (*singleton_t)(void);
typedef unsigned (*is_key_held_t)(int key);
typedef unsigned char (*recording_t)(void *app);
typedef unsigned (*seq_t)(unsigned project);
typedef int (*selected_t)(unsigned seq);
typedef void (*led_t)(int led, int palette);
typedef unsigned (*chosen_t)(unsigned project);
typedef void (*rebuild_t)(void);
typedef unsigned (*pad_event_t)(void *brain, void *event);
typedef void (*fillrect_t)(void *bmp, int x0, int y0, int x1, int y1, int colour);
typedef void (*prepare_t)(int track, int pattern, int step, int slot);
#define PROJECT ((singleton_t)PROJECT_SINGLETON_AT)
#define APP ((singleton_t)APP_SINGLETON_AT)
#define IS_KEY_HELD ((is_key_held_t)IS_KEY_HELD_AT)
#define GRID_REC ((recording_t)GRID_REC_AT)
#define LIVE_REC ((recording_t)LIVE_REC_AT)
#define LED ((led_t)LED_AT)
#define SET_PALETTE ((void (*)(int entry, int red, int green, int blue))SET_PALETTE_AT)
#define LED_THEME ((int (*)(void))LED_THEME_AT)
#define PROJECT_SEQ ((seq_t)PROJECT_SEQ_AT)
#define SELECTED_TRACK ((selected_t)SELECTED_TRACK_AT)
#define EDITED_CHOICES ((chosen_t)EDITED_CHOICES_AT)
#define SET_SPEED ((void (*)(void *unused, int speed))SET_SPEED_AT)
#define VIEW_REDRAW ((void (*)(unsigned view))VIEW_REDRAW_AT)
#define TEXT_DRAW ((void (*)(void *bmp, unsigned font, int x, int y, int centred, int, int width, const char *fmt, ...))TEXT_DRAW_AT)
#define FILLRECT ((fillrect_t)FILLRECT_AT)
#define FRAME ((fillrect_t)FRAME_AT)
#define REBUILD_LISTS ((rebuild_t)REBUILD_LISTS_AT)
#define PREPARE ((prepare_t)PREPARE_AT)

struct track {
    unsigned char steps;            // the window's length, 0 while not rolling
    unsigned char start;            // its first step
    unsigned char off;              // the place in it played at counter `step`
    unsigned char len;              // the track's length when it was made
    unsigned char step;             // stock's counter when last seen
    unsigned char pass;             // stock's pass and loops without the roll
    unsigned char fill;             // a cued fill that is running
    unsigned char pulses;           // of the track's step when it was made
    unsigned char no_pages;         // page choices stock's list was not following
    unsigned loops;
    unsigned count, cell;           // stock's count and list entry for `step`
    unsigned char hit;              // pulses between hits queued here, 0 if stock plays the list
    unsigned char owed;             // the step below is still to be queued for stock
    unsigned char owed_step;
    unsigned char leaving;          // the pattern changes: hits go on until `ends`
    unsigned next;                  // when the next hit is, or the owed step
    unsigned ends;
};

static struct track tracks[TRACKS];
static volatile int want;           // thirty-seconds (half steps), RANGE, 0 for none
static volatile int asked;          // moves on with every new range, or change of the above
static int answered;
static int done;                    // the `want` every track has been taken to
static int turn;                    // the track to look at next
static int rolling;
static int hurry;                   // steps wait to be queued: 1 a roll has just started or ended, 2 no rush
static int part;                    // the first track still to be taken to `want`, 0 when all are
static int part_remakes;
static unsigned part_at;            // the clock then
static int looks;                   // tracks looked at since the last pulse
static int age, beat;               // blocks since the last pulse, and between the two before
static int hit_turn;                // the track to queue for next
static unsigned grid;               // the clock at a point where all rolls begin
static int pattern;                 // the pattern that rolls
static unsigned project;

static unsigned char taken;         // the keys taken, bit 0 for TRIG 13
static unsigned char speed_taken;   // and bit 0 for TRIG 9

// Where the pattern would be had it stayed at 1X, for TRIG 11: places in pulses of 1X,
// `home_at` the clock they were true at. Below 0 before the pattern begins.
static int home_master, home_track[TRACKS];
static unsigned home_at;
static int put;                     // all tracks were just gone through: work enough for a block
static int home_live;               // it runs at 1X: the places are stock's own
static int home_pattern = -1;       // that pattern
static int home_step;               // the master's counter when last seen
static unsigned home_seen;          // and the clock
static volatile int homing;         // TRIG 11 was pressed at another speed

// In ADVANCED stock lets no track follow MASTER SCALE, and a track's speed times it is
// often none of stock's seven, nor a whole number of pulses. So the tracks' speeds stay
// as they are set, and each track's end of step is kept here to a third of a pulse:
// the counter gets the nearest pulse (stock's 48 a step, begun late), the event the rest.
static int stretching;              // of `stretched`
static int stretched = -1;          // the pattern
static struct stretch {
    unsigned due;                   // the clock when the track's next step begins
    unsigned char on;               // that is known
    unsigned char first;            // it is on its way to its first step, which stock times
    unsigned char thirds;           // of its own step's length, 3 for 1X
    unsigned char hold;             // pulses the counter still has to wait, of more than 47
    unsigned char ending;           // the pattern starts again within a few pulses
    unsigned char step, pass;       // stock's counters when last seen
} stretches[TRACKS];
static int pace;                    // the speed the rolls were last made for
static int lit;

// A range is counted in the selected track's steps. The others loop what they
// play in the same stretch of time, whatever their length and speed.
static unsigned short span;         // TRIG keys pressed with FUNC held
static unsigned short kept;         // those stock was not told of
static unsigned short pads;         // pads taken while a range is on, bit 12 for FX
static unsigned short struck;       // pads whose strike stock was not told of
static int caught;                  // `ranging` when the tracks last followed it
static int range_track, range_from, range_to;   // steps
static int ranging;                 // caught: the values below are set
static int range_lo, range_pulses;  // the loop's first pulse and its length
static int range_phase;             // pulses into the loop, below 0 before it sounds
static int range_seen;              // that track's position when last seen
static int range_at;                // the counter and pulse it was worked out from
static int origin[TRACKS];          // each track's position at its step 1
static unsigned views;

// Stock's counter is a step ahead of the sound, and what it prepared stays as it
// was when a list changes, so keep the step each track plays and its next one.
static unsigned char counter[TRACKS];   // stock's counter for `coming`
static unsigned char sounding[TRACKS], coming[TRACKS];
static int known;                   // those are filled in
static int watched = -1;            // the running light's track, the selected one
static int running = -1;            // the key it is on

static inline unsigned mask_interrupts(void)
{
    unsigned short sr;
    __asm__ volatile("move.w %%sr,%0\n\tmove.w #0x2700,%%sr" : "=d"(sr) : : "memory");
    return sr;
}

static inline void restore_interrupts(unsigned sr)
{
    __asm__ volatile("move.w %0,%%sr" : : "d"((unsigned short)sr) : "memory");
}

static unsigned pattern_at(void) { return PATTERNS_AT + PATTERN_BYTES * pattern; }
static unsigned track_at(int t) { return pattern_at() + TRACK_BYTES * t; }
static unsigned choices(void) { return project + CHOICES + CHOICES_BYTES * pattern; }

static int length(int t)
{
    if (U8(pattern_at() + PATTERN_PER_TRACK))
        return S8(track_at(t) + TRACK_LENGTH);
    return S16(pattern_at() + PATTERN_LENGTH);
}

// The pages the player loops on this track, 0 for none.
static unsigned pages(int t)
{
    unsigned mask = U8(choices() + CHOSEN_TRACKS + t) ? U8(choices() + CHOSEN_PAGES) & 15 : 0;
    return mask == tracks[t].no_pages ? 0 : mask;
}

// How many steps those pages hold, as stock counts them; writes them if asked.
static int page_list(int t, int len, int write)
{
    unsigned mask = pages(t);
    volatile unsigned char *list = (volatile unsigned char *)(track_at(t) + TRACK_LIST);
    int page, s, count = 0;
    for (page = 0; page < 4 && page * PAGE_STEPS < len; page++)
        if (mask >> page & 1) {
            int end = (page + 1) * PAGE_STEPS < len ? (page + 1) * PAGE_STEPS : len;
            if (write) {            // four steps a store: this runs for all tracks in one block
                unsigned four = 0x00010203 + 0x01010101 * page * PAGE_STEPS;
                for (s = page * PAGE_STEPS; s + 4 <= end; s += 4, four += 0x04040404) {
                    U32(list + count) = four;
                    count += 4;
                }
                for (; s < end; s++)
                    list[count++] = s;
            } else {
                count += end - page * PAGE_STEPS;
            }
        }
    return count;
}

static int pulses_at(int speed) { return U32(STEP_PULSES_AT + 4 * speed); }

// What stock's counter runs to.
static int step_pulses_set(int t) { return pulses_at(S8(TRACK_SPEED_AT + t)); }

// The track's own, before MASTER SCALE.
static int own_speed(int t)
{
    return S8(PATTERNS_AT + PATTERN_BYTES * stretched + TRACK_BYTES * t + TRACK_OWN_SPEED);
}

static int step_pulses(int t)
{
    return stretching && stretches[t].on ? pulses_at(own_speed(t)) : step_pulses_set(t);
}

// How far into its step a track is, in its own pulses; 0 before the next is prepared.
static int phase(int t)
{
    const struct stretch *s = &stretches[t];
    int pulse = S8(TRACK_PULSE_AT + t), pulses;
    if (!stretching || !s->on || !pulse)
        return pulse;
    pulses = step_pulses(t);
    pulse = pulses - (int)(s->due - U32(CLOCK_AT) + THIRD) / (s->thirds * THIRD);
    return pulse < 1 ? 1 : pulse >= pulses ? pulses - 1 : pulse;
}

static int advanced(int in) { return U8(PATTERNS_AT + PATTERN_BYTES * in + PATTERN_PER_TRACK) != 0; }

// The SCALE of a pattern, MASTER SCALE in ADVANCED.
static int scale(int in)
{
    return in < 0 ? UNITY : S8(PATTERNS_AT + PATTERN_BYTES * in + PATTERN_SPEED);
}

static int has_key(int speed) { return speed >= SPEED_OF(KEY_SPEED + SPEED_KEYS - 1) && speed <= SPEED_OF(KEY_SPEED); }

// What a speed does to a step's length, in thirds. In ADVANCED only the four of TRIG 9
// to 12 count: the others are too short or too long for some tracks.
static int thirds(int speed) { return has_key(speed) ? pulses_at(speed) / 2 : 3; }

// Pulses until the first step that can still be changed sounds. Stock prepares a
// step on the first pulse of the one before it: past that, it is the counter's next.
static int until_free(int t)
{
    int pulse = phase(t);
    return (pulse ? 2 : 1) * step_pulses(t) - pulse;
}

// The steps a window takes on this track, rounded up to whole ones. A roll that
// does not fill them at the track's own pace plays them at another, set in *hit.
static int window(int t, int len, int *hit)
{
    int pulses, steps, all, by = 3;
    *hit = 0;
    if (!want || len < 2 || len > MAX_STEPS || !U8(choices() + CHOSEN_TRACKS + t))
        return 0;
    pulses = step_pulses(t);
    if (pulses <= 0)
        return 0;
    // A range takes a track when it gets there, not before.
    if (want == RANGE && (!ranging || (!tracks[t].steps && range_phase + until_free(t) < 0)))
        return 0;
    // The shortest roll is half a step of the pattern's SCALE at the speeds TRIG 9 to 12
    // set, a 1/32 at any other. An ADVANCED track is counted in its own pulses, and its
    // hits then follow the scale.
    if (stretching && stretches[t].on) {
        by = stretches[t].thirds;
        all = want * THIRTYSECOND;
    } else {
        all = want * thirds(S8(MASTER_SPEED_AT));
    }
    if (want == RANGE)
        all = range_pulses;
    steps = (all + pulses - 1) / pulses;
    if (steps > len)
        steps = len;
    if (want != RANGE) {
        while (all % steps)
            steps--;
        if (all / steps != pulses)
            *hit = all / steps * by / 3;
    }
    return steps;
}

static int step_at(const struct track *r, int off)
{
    int step = r->start + off;
    return step >= r->len ? step - r->len : step;
}

static int next_off(const struct track *r) { return r->off + 1 >= r->steps ? 0 : r->off + 1; }

// Stock reads list[step % count], so turn the window to where the counter is.
static void write_list(int t)
{
    struct track *r = &tracks[t];
    unsigned at = track_at(t);
    volatile unsigned char *list = (volatile unsigned char *)(at + TRACK_LIST);
    // In locals: the list's stores would make the compiler read them again each time.
    int steps = r->steps, len = r->len, slot = r->step % steps;
    int step = r->start + r->off, wrap = r->start + steps, i;
    for (i = 0; i < steps; i++) {
        list[slot] = step >= len ? step - len : step;
        if (++slot == steps)
            slot = 0;
        if (++step == wrap)
            step = r->start;
    }
    U8(at + TRACK_COUNT) = steps;
    r->count = at + TRACK_COUNT;
    r->cell = at + TRACK_LIST + slot;           // back where it began
}

// The step stock's list holds for a count.
static int listed(int t, int step)
{
    int playing = S8(PATTERN_PLAYING_AT), count;
    unsigned at = PATTERNS_AT + PATTERN_BYTES * playing + TRACK_BYTES * t;
    if (playing < 0)
        return step;
    count = S8(at + TRACK_COUNT);
    return count > 0 ? U8(at + TRACK_LIST + step % count) : step;
}

static void remember(int t)
{
    int step = U8(TRACK_STEP_AT + t);
    if (!known)
        sounding[t] = listed(t, U8(TRACK_HEARD_AT + t));
    else if (step != counter[t])
        sounding[t] = coming[t];
    else if (U8(TRACK_PULSE_AT + t))
        return;                     // prepared: the list no longer matters to it
    counter[t] = step;
    coming[t] = listed(t, step);
}

// The step nearest to now. A step is heard from the first pulse on.
static int nearest(int t)
{
    int pulses = step_pulses(t);
    int pulse = phase(t), early = pulses / 2;
    if (early > EARLY)
        early = EARLY;
    return pulse && pulses + 1 - pulse <= early ? coming[t] : sounding[t];
}

static int wrapped(int value, int size)
{
    value %= size;
    return value < 0 ? value + size : value;
}

// Where the track sounds, in pulses. The counter is one of its own steps ahead.
static int position(int t)
{
    return (U8(TRACK_STEP_AT + t) - 1) * step_pulses(t) + phase(t);
}

// Keeps the range's own clock. The pattern plays on until the next step that can
// be changed is inside a new range, and is caught there. A range changed while
// it loops goes on where it is if that is still inside, else on its first step.
static void range_clock(void)
{
    int t = range_track, len, pulses, moved, next, from, to, i;
    int at = U8(TRACK_STEP_AT + t) << 8 | U8(TRACK_PULSE_AT + t);
    if (answered == asked && at == range_at)
        return;
    range_at = at;
    len = length(t);
    pulses = step_pulses(t);
    if (pulses <= 0 || len < 2 || len > MAX_STEPS) {
        want = 0;
        return;
    }
    if (ranging) {
        moved = wrapped(position(t) - range_seen, len * pulses);
        range_phase += moved > pulses ? 1 : moved;  // cut off by the master length
        if (range_phase >= 0)
            range_phase = wrapped(range_phase, range_pulses);
    }
    range_seen = position(t);
    if (ranging && answered == asked)
        return;
    from = range_from;
    to = range_to < len ? range_to : len - 1;
    if (from >= to) {
        want = 0;
        return;
    }
    if (ranging) {
        next = (range_lo + wrapped(range_phase + until_free(t), range_pulses)) / pulses;
    } else {
        next = U8(TRACK_STEP_AT + t) + (U8(TRACK_PULSE_AT + t) != 0);
        next = listed(t, next >= len ? 0 : next);
        if (next < from || next > to)
            return;
        for (i = 0; i < TRACKS; i++)
            if (step_pulses(i) > 0 && length(i) > 0)
                origin[i] = wrapped(position(i) - range_seen, length(i) * step_pulses(i));
    }
    range_lo = from * pulses;
    range_pulses = (to - from + 1) * pulses;
    range_phase = (next >= from && next <= to ? next - from : 0) * pulses - until_free(t);
    ranging = 1;
}

// Takes back what waits to sound from then on, in the clock's units from now. What
// stock has begun to play stays.
static void unqueue_from(int t, int from)
{
    unsigned now = U32(CLOCK_AT);
    int slot;
    for (slot = 0; slot < SLOTS; slot++) {
        unsigned event = EVENTS_AT + EVENT_BYTES * (4 * t + slot);
        if ((U8(PENDING_AT + t) >> slot & 1) && U32(event) == 1
                && (int)(U32(EVENT_TIMES_AT + 4 * (SLOTS * t + slot)) - now) >= from) {
            U32(event) = 0;
            U8(PENDING_AT + t) &= ~(1 << slot);
        }
    }
    tracks[t].owed = 0;
}

static void unqueue(int t) { unqueue_from(t, 1); }

// Has stock prepare a step of its list, to sound at `when`. `pace` pulses, 0 for the
// track's own, take the place of its step: swing and micro timing shrink with it. 0 if stock has
// to have a slot free yet: it must always find one itself.
static int queue(int t, int in, int step, unsigned when, int pace)
{
    int slot = 0, busy = U8(PENDING_AT + t), i;
    unsigned event;
    while (slot < SLOTS && (busy >> slot & 1))
        slot++;
    if (slot >= SLOTS || !(~busy & ((1 << SLOTS) - 1) & ~(1 << slot)))
        return 0;
    U32(NEW_EVENT_AT) = 0;
    PREPARE(t, in, step, slot);
    if (!U32(NEW_EVENT_AT))
        return 1;                   // no trig there, or its condition said no
    if (pace)
        when += (int)U32(NEW_EVENT_OFFSET_AT) / step_pulses(t) * pace;
    else
        when += (int)U32(NEW_EVENT_OFFSET_AT) / 3 * (stretching && stretches[t].on ? stretches[t].thirds : 3);
    if (tracks[t].hit || (int)(when - U32(CLOCK_AT)) >= 0) {    // a step owed is not made up for
        event = EVENTS_AT + EVENT_BYTES * (4 * t + slot);
        for (i = 0; i < EVENT_BYTES; i += 4)
            U32(event + i) = U32(NEW_EVENT_AT + i);
        U32(EVENT_TIMES_AT + 4 * (SLOTS * t + slot)) = when;
        U8(PENDING_AT + t) |= 1 << slot;
    }
    U32(NEW_EVENT_AT) = 0;
    return 1;
}

// The roll's hits come from here from now on.
static void take_over(int t, int hit)
{
    struct track *r = &tracks[t];
    unsigned every = hit * PULSE;
    unqueue(t);
    r->hit = hit;
    r->leaving = 0;
    r->next = grid + ((U32(CLOCK_AT) - grid) / every + 1) * every;
    hurry = 1;
}

// Stock plays the track again. The step it was kept from preparing is owed to it.
static void hand_back(int t)
{
    struct track *r = &tracks[t];
    int pulse = phase(t);
    if (!r->hit)
        return;
    unqueue(t);
    r->hit = 0;
    if (!pulse)
        return;                     // it does so on the next pulse
    r->owed = 1;
    r->owed_step = U8(TRACK_STEP_AT + t);
    r->next = stretching && stretches[t].on ? stretches[t].due : U32(CLOCK_AT) + (step_pulses(t) - pulse) * PULSE;
    hurry = 1;
}

// Queues what a track needs now, a hit or the step owed. 1 if there was something.
// Hits are queued one ahead.
static int feed(int t)
{
    struct track *r = &tracks[t];
    unsigned every;
    int place;
    if (r->owed) {
        r->owed = 0;
        queue(t, pattern, r->owed_step, r->next, 0);
        return 1;
    }
    if (!r->hit)
        return 0;
    every = r->hit * PULSE;
    if ((int)(r->next - U32(CLOCK_AT)) > (int)every || (r->leaving && (int)(r->next - r->ends) >= 0))
        return 0;
    // the counter's value that has this place of the window in stock's list
    place = (r->step + r->steps - r->off + (r->next - grid) / every % r->steps) % r->steps;
    if (!queue(t, pattern, place, r->next, r->hit))
        return 0;                   // later, and the other tracks first
    r->next += every;
    return 1;
}

// 1 if a step was prepared. A second one only when the next pulse is near and needs it.
static int hits(void)
{
    int i, fed = 0, most = hurry == 1 && beat - age < TRACKS ? SHARE : 1;
    for (i = 0; i < TRACKS; i++) {
        if ((!fed || (int)(tracks[hit_turn].next - U32(CLOCK_AT)) <= PULSE) && feed(hit_turn) && ++fed >= most)
            return 1;               // the same track again next time: it may need more
        hit_turn = hit_turn + 1 >= TRACKS ? 0 : hit_turn + 1;
    }
    if (!fed)
        hurry = 0;
    return fed;
}

// Sets the counter so that the track's step ends on the pulse nearest to when it is
// due: after `left` more of them.
static void count_down(int t, int left)
{
    struct stretch *s = &stretches[t];
    if (left < 1)
        left = 1;
    s->hold = 0;
    if (left >= SLOWEST_PULSES) {
        s->hold = left - (SLOWEST_PULSES - 1);
        left = SLOWEST_PULSES - 1;
    }
    U8(TRACK_SPEED_AT + t) = SLOWEST;
    U8(TRACK_PULSE_AT + t) = SLOWEST_PULSES - left;
}

static int pulses_until(unsigned when) { return (int)(when - U32(CLOCK_AT) + PULSE / 2) / PULSE; }

// Stock prepares a track's next step, on the first pulse of the one before it.
// 1 with what to add to the event's time, which stock puts a step of its own from there.
static int stretch_step(int t, int in, int *add)
{
    struct stretch *s = &stretches[t];
    int pulses = step_pulses_set(t);
    if (!stretching || in != stretched || !s->on || s->first)
        return 0;
    if (!S8(TRACK_RESTART_AT + t) || (U16(FIRST_STEPS_AT) >> t & 1)) {
        s->on = 0;                  // stock starts the track anew
        return 0;
    }
    s->due += pulses_at(own_speed(t)) * s->thirds * THIRD;
    count_down(t, pulses_until(s->due));
    U8(TRACK_PULSE_AT + t) -= 1;    // stock counts this pulse after the call
    *add = s->due - U32(CLOCK_AT) - (pulses - 1) * PULSE;
    return 1;
}

// In place of stock's call that prepares a track's next step (roll_repeat_site).
void roll_repeat_prepare(int t, int in, int step, int slot)
{
    int add, late = stretch_step(t, in, &add);
    if (tracks[t].hit && in == pattern) {
        U32(NEW_EVENT_AT) = 0;      // nothing for this slot
        U32(NEW_EVENT_OFFSET_AT) = 1;   // stock drops events of the same time: never a hit's
        return;
    }
    PREPARE(t, in, step, slot);
    if (late)
        U32(NEW_EVENT_OFFSET_AT) = (int)U32(NEW_EVENT_OFFSET_AT) / 3 * stretches[t].thirds + add;
}

// The site holds stock's push of the track and its call: put the push under the return.
__asm__(".text\n.even\n.globl roll_repeat_site\nroll_repeat_site:\n"
    "\tmove.l (%sp),%a0\n\tmove.l %d2,(%sp)\n\tmove.l %a0,-(%sp)\n\tjra roll_repeat_prepare\n");

static void set_window(int t, int len, int steps, int hit)
{
    struct track *r = &tracks[t];
    unsigned at = track_at(t);
    int now, next, first, start, off;
    int prepared = U8(TRACK_PULSE_AT + t) != 0;

    if (r->steps) {
        now = step_at(r, r->off);
        next = step_at(r, next_off(r));
    } else {
        int count = S8(at + TRACK_COUNT);
        r->step = U8(TRACK_STEP_AT + t);
        now = r->step;
        next = now + 1 >= len ? 0 : now + 1;
        r->no_pages = 0;
        if (count > 0) {
            now = U8(at + TRACK_LIST + now % count);
            next = U8(at + TRACK_LIST + next % count);
        } else {
            r->no_pages = pages(t);
        }
        r->pass = U8(TRACK_PASS_AT + t);
        r->loops = U32(TRACK_LOOPS_AT + 4 * t);
        r->fill = U8(FILL_RUNNING_AT + t);
    }
    if (want == RANGE) {
        int pulses = step_pulses(t), begin = origin[t] + range_lo;
        start = begin / pulses % len;
        off = (begin % pulses + wrapped(range_phase + until_free(t), range_pulses)) / pulses % steps;
    } else {
        first = (prepared ? next : now) % len;
        start = steps == 1 ? nearest(t) % len : first;
        // a track at 2X has a step for each half of a 1/16: a 1/32 roll takes the front one
        if (want == 1 && (start & 1) && step_pulses(t) == THIRTYSECOND)
            start = (prepared ? coming[t] % len : start) & ~1;
        start -= start % steps;
        if (start + steps > len)
            start = len - steps;
        off = steps == 1 ? 0 : first - start;
    }
    r->start = start;
    r->steps = steps;
    r->len = len;
    r->pulses = step_pulses(t);
    r->off = !prepared ? off : off ? off - 1 : steps - 1;
    write_list(t);
    if (hit)
        take_over(t, hit);
    else
        hand_back(t);
}

static void release(int t, int len)
{
    struct track *r = &tracks[t];
    U8(track_at(t) + TRACK_COUNT) = page_list(t, len, 1);
    U8(TRACK_PASS_AT + t) = r->pass;
    r->steps = 0;
    hand_back(t);
}

// The counter moved: do what stock would have done to pass and loops.
static void follow(int t, int len)
{
    struct track *r = &tracks[t];
    int step = U8(TRACK_STEP_AT + t), looped = 0;
    int counted = U32(TRACK_LOOPS_AT + 4 * t) != r->loops;
    if (step == r->step && !counted)
        return;
    if (step != r->step) {
        if (step == r->step + 1 || (!step && r->step + 1 >= len)) {
            int limit = page_list(t, len, 0);
            if (++r->pass >= (limit ? limit : len)) {
                r->pass = 0;
                looped = 1;
            }
            if (!step && (!U8(pattern_at() + PATTERN_PER_TRACK) || !U16(MASTER_STEP_AT)))
                r->pass = 0;        // the pattern starts again, page loops with it
        } else {                    // the master length cut the track off
            r->pass = step;
        }
        // list[step % steps] already holds the next place when the counter went
        // on by one; a wrap or a cut can leave the list turned the wrong way.
        if (step == r->step + 1) {
            r->off = next_off(r);
            r->step = step;
            r->cell = track_at(t) + TRACK_LIST + step % r->steps;
        } else {
            r->off = next_off(r);
            r->step = step;
            write_list(t);
        }
    }
    // A counted loop also moves a cued fill on, so that follows the true loop.
    if (counted && !looped) {
        if (U8(FILL_RUNNING_AT + t))
            U8(FILL_CUED_AT + t) = 1;
        U8(FILL_RUNNING_AT + t) = r->fill;
    } else if (looped && !counted) {
        U8(FILL_RUNNING_AT + t) = U8(FILL_CUED_AT + t);
        U8(FILL_CUED_AT + t) = 0;
    }
    r->fill = U8(FILL_RUNNING_AT + t);
    r->loops += looped;
    U32(TRACK_LOOPS_AT + 4 * t) = r->loops;
    U8(TRACK_PASS_AT + t) = 0;
}

// `quick`: nothing was asked since this track was last looked at.
static void one_track(int t, int same, int remake, int quick)
{
    struct track *r = &tracks[t];
    int len, steps, hit;
    if (quick && r->steps && U8(TRACK_STEP_AT + t) == r->step
            && U32(TRACK_LOOPS_AT + 4 * t) == r->loops && U8(choices() + CHOSEN_TRACKS + t)) {
        remember(t);                // nothing moved: its length is looked at on its next step
        return;
    }
    len = length(t);
    if (quick && r->steps && len == r->len && step_pulses(t) == r->pulses && U8(choices() + CHOSEN_TRACKS + t)) {
        steps = r->steps;           // all it depends on is as it was
        hit = r->hit;
    } else {
        steps = window(t, len, &hit);
    }
    if (r->steps && !same) {        // stock has reset the counts for the new one
        if (r->hit) {               // its last step sounds now: the hits go on through it
            if (!r->leaving)
                r->ends = U32(CLOCK_AT) + U32(STEP_PULSES_AT + 4 * S8(MASTER_SPEED_AT)) * PULSE;
            r->leaving = 1;
            if ((int)(r->next - r->ends) < 0 && U32(PLAYING_AT) == 1)
                return;
        }
        U8(track_at(t) + TRACK_COUNT) = page_list(t, len, 1);
        r->steps = 0;
        r->hit = r->leaving = 0;
        return;
    }
    if (r->steps)
        follow(t, len);
    remember(t);
    if (r->steps && !steps)
        release(t, len);
    else if (steps && (steps != r->steps || hit != r->hit || remake
            || (want == RANGE ? len != r->len : r->start + steps > len)))
        set_window(t, len, steps, hit);
    else if (steps && (U8(track_at(t) + TRACK_COUNT) != steps
            || U8(track_at(t) + TRACK_LIST + r->step % steps) != step_at(r, r->off)))
        write_list(t);              // stock rebuilt it: a page or track choice
    else
        return;
    remember(t);
}

static int next_track(void)
{
    int t = turn;
    turn = t + 1 >= TRACKS ? 0 : t + 1;
    return t;
}

// A page or track choice makes stock rebuild every list at once.
static int rebuilt(void)
{
    const struct track *r;
    for (r = tracks; r < tracks + TRACKS; r++)
        if (r->steps && (U8(r->count) != r->steps || U8(r->cell) != step_at(r, r->off)))
            return 1;
    return 0;
}

// The rolls keep to the pattern's beat. While one is on, the grid only moves along
// with the clock, which starts again from 0 after 4772 pulses.
static void start_grid(int anew)
{
    int t, pulses = U32(STEP_PULSES_AT + 4 * S8(MASTER_SPEED_AT));
    for (t = 0; t < TRACKS && !anew; t++)
        if (tracks[t].hit)
            return;
    // the master's counter is a step ahead, as the tracks' are
    grid = U32(CLOCK_AT) - (U16(MASTER_STEP_AT) * pulses + U8(MASTER_PULSE_AT) + GRID - pulses) % GRID * PULSE;
}

static unsigned home_pattern_at(void) { return PATTERNS_AT + PATTERN_BYTES * home_pattern; }

// The pattern's length in steps of its SCALE, 0 if it never starts again.
static int master_length(void)
{
    int len = S16(home_pattern_at() + PATTERN_LENGTH);
    return len > 1 ? len : 0;
}

// A track's step at 1X in pulses, and its length in steps.
static int home_pulses(int t)
{
    return advanced(home_pattern) ? pulses_at(S8(home_pattern_at() + TRACK_BYTES * t + TRACK_OWN_SPEED)) : UNITY_PULSES;
}

static int home_length(int t)
{
    int len = advanced(home_pattern) ? S8(home_pattern_at() + TRACK_BYTES * t + TRACK_LENGTH)
        : S16(home_pattern_at() + PATTERN_LENGTH);
    return len < 1 ? 1 : len;
}

// The places TRIG 11 goes back to, as they are now. A new pattern comes with every
// counter at 0, a step before it begins.
static void take_places(int anew)
{
    int step = U16(MASTER_STEP_AT), pulse = U8(MASTER_PULSE_AT), len = master_length(), t;
    if (anew && !step) {
        home_master = pulse - pulses_at(S8(MASTER_SPEED_AT));
        for (t = 0; t < TRACKS; t++)
            home_track[t] = home_master;
    } else {
        home_master = (step ? step - 1 : len ? len - 1 : 0) * UNITY_PULSES + pulse;
        for (t = 0; t < TRACKS; t++) {
            step = U8(TRACK_STEP_AT + t);
            home_track[t] = (step ? step - 1 : home_length(t) - 1) * home_pulses(t) + U8(TRACK_PULSE_AT + t);
        }
    }
    home_at = home_seen;
    put = 1;
}

// Moves the places on to now, as stock would have at 1X: the pattern's end takes every
// track back to its first step.
static void move_places(void)
{
    int by = (home_seen - home_at) / PULSE, len = master_length() * UNITY_PULSES, t, again = 0;
    home_at += by * PULSE;
    home_master += by;
    if (len && home_master >= len) {
        home_master %= len;
        again = 1;
    }
    for (t = 0; t < TRACKS; t++) {
        home_track[t] = again ? home_master : home_track[t] + by;
        if (home_track[t] >= 0)
            home_track[t] %= home_length(t) * home_pulses(t);
    }
}

// Each pulse: follows the pattern at 1X, and counts on from there at another speed.
static void keep_home(void)
{
    int in = S8(PATTERN_PLAYING_AT), step = U16(MASTER_STEP_AT), len, live, anew, t;
    home_seen = U32(CLOCK_AT);
    if (in < 0) {
        home_pattern = -1;
        homing = 0;
        return;
    }
    anew = in != home_pattern;
    home_pattern = in;
    len = master_length();          // the second: DIRECT START of the same pattern
    anew |= step < home_step && (!len || home_step + 1 < len);
    home_step = step;
    live = S8(MASTER_SPEED_AT) == UNITY && !homing;
    if (anew) {
        homing = 0;
        for (t = 0; t < TRACKS && step; t++)    // a restart in mid-step: stock has set every track
            stretches[t].on = stretches[t].first = stretches[t].ending = 0;
        take_places(1);
    } else if (!live && home_live) {
        take_places(0);
    } else if (!live && home_seen - home_at >= 1000u * PULSE) {
        move_places();              // long before the clock comes round
    }
    home_live = live;
}

// Sends every track to its place. What waits to sound is taken back and the next step
// is queued here, as after a roll.
static void put_tracks(void)
{
    int t;
    stretching = 0;
    pattern = home_pattern;
    for (t = 0; t < TRACKS; t++) {
        struct track *r = &tracks[t];
        int pulses = home_pulses(t), in = home_track[t] % pulses;
        int heard = home_track[t] / pulses, next = heard + 1 >= home_length(t) ? 0 : heard + 1;
        U8(TRACK_SPEED_AT + t) = advanced(home_pattern) ? U8(track_at(t) + TRACK_OWN_SPEED) : UNITY;
        U8(TRACK_STEP_AT + t) = next;
        U8(TRACK_HEARD_AT + t) = heard;
        U8(TRACK_PULSE_AT + t) = in;
        unqueue_from(t, 0);         // the step beginning now too: it is queued again if it is right
        if (r->steps) {
            r->step = next;
            r->pass = next;
            write_list(t);
        } else if (S8(track_at(t) + TRACK_COUNT) <= 0) {
            U8(TRACK_PASS_AT + t) = next;
        }
        if (!r->hit) {              // at 0 the step begins now, and stock does the next
            r->owed = 1;
            r->owed_step = in ? next : heard;
            r->next = U32(CLOCK_AT) + (in ? pulses - in : 0) * PULSE;
        }
    }
    known = 0;
    hurry = 2;                      // one step a block: they have 15 ms
    put = 1;
}

// PLAY after a pause: stock counts the tracks on from the master's pulses, which at
// another MASTER SCALE are not theirs.
static void go_on(void)
{
    int step = U16(MASTER_STEP_AT), t;
    if (home_pattern < 0 || !advanced(home_pattern) || thirds(S8(MASTER_SPEED_AT)) == 3 || step < 2)
        return;
    home_master = (step - 1) * UNITY_PULSES + U8(MASTER_PULSE_AT);
    for (t = 0; t < TRACKS; t++)
        home_track[t] = home_master % (home_length(t) * home_pulses(t));
    put_tracks();
}

// TRIG 11: every counter goes to where it would be, inside a 1/16.
static void go_home(void)
{
    int len = master_length(), step, pulse, t;
    if (scale(home_pattern) != UNITY) {
        homing = 0;
        return;
    }
    for (t = 0; t < TRACKS; t++)
        if (S8(TRACK_RESTART_AT + t) >= 0)
            return;                 // the pattern starts again, or the next one does
    if (U32(CHANGING_AT))
        return;
    move_places();
    pulse = home_master % UNITY_PULSES;
    step = home_master / UNITY_PULSES;
    // Not near a step. And stock gets a pattern's end ready two steps ahead: then on step 1.
    if (home_master < 0 || pulse < 1 || pulse > UNITY_PULSES - 2 || (len > 4 && step >= len - 2))
        return;
    homing = 0;
    put_tracks();
    U8(MASTER_SPEED_AT) = UNITY;
    U16(MASTER_STEP_AT) = len && step + 1 >= len ? 0 : step + 1;
    U16(MASTER_HEARD_AT) = step;
    U8(MASTER_PULSE_AT) = pulse;
    home_step = U16(MASTER_STEP_AT);
    home_live = 1;
}

// Moves what a track has ahead of it nearer or further, seen from `from`.
static unsigned rescaled(unsigned when, unsigned from, int to, int of)
{
    return from + (int)(when - from) / of * to;
}

static void rescale(int t, unsigned from, int to)
{
    struct stretch *s = &stretches[t];
    int slot, of = s->thirds;
    unsigned now = U32(CLOCK_AT);
    s->thirds = to;
    if (to == of)
        return;
    for (slot = 0; slot < SLOTS; slot++) {
        unsigned at = EVENT_TIMES_AT + 4 * (SLOTS * t + slot);
        if ((U8(PENDING_AT + t) >> slot & 1) && (int)(U32(at) - now) > 0
                && U32(EVENTS_AT + EVENT_BYTES * (4 * t + slot)) == 1)
            U32(at) = rescaled(U32(at), from, to, of);
    }
    if (tracks[t].owed && (int)(tracks[t].next - now) > 0)
        tracks[t].next = rescaled(tracks[t].next, from, to, of);
    s->due = rescaled(s->due, from, to, of);
    if (S8(TRACK_PULSE_AT + t))
        count_down(t, pulses_until(s->due));
}

// Back to stock's counting, from where the track is.
static void let_go(int t)
{
    struct stretch *s = &stretches[t];
    int pulses = pulses_at(own_speed(t)), left;
    if (s->on && S8(TRACK_RESTART_AT + t) < 0) {
        left = pulses_until(s->due);
        U8(TRACK_SPEED_AT + t) = own_speed(t);
        if (S8(TRACK_PULSE_AT + t))
            U8(TRACK_PULSE_AT + t) = left < 1 ? pulses - 1 : left >= pulses ? 1 : pulses - left;
    }
    s->on = 0;
}

// In the master's last step stock sends every track to its first step, as many pulses
// before the end as its step is long, and in mid-step it took ours for 48. A track with
// steps shorter than the master's goes on till then.
static void restart(int t)
{
    struct stretch *s = &stretches[t];
    int wait = pulses_at(S8(MASTER_SPEED_AT)) - pulses_at(own_speed(t)), left;
    if (s->ending || wait <= 0) {
        if (s->ending)
            U8(TRACK_SPEED_AT + t) = own_speed(t);
        s->ending = s->on = 0;
        s->first = 1;
        return;
    }
    left = pulses_until(s->due);
    if (left > 0) {
        count_down(t, left);
    } else if (++s->step >= S8(PATTERNS_AT + PATTERN_BYTES * stretched + TRACK_BYTES * t + TRACK_LENGTH)) {
        s->step = 0;
    }
    U8(TRACK_STEP_AT + t) = s->step;
    U8(TRACK_PASS_AT + t) = s->pass;
    U8(TRACK_RESTART_AT + t) = wait;
    U8(TRACK_BEGIN_AT + t) = 0;
    s->ending = 1;
}

// Each pulse, in ADVANCED: takes MASTER SCALE to the tracks, all at the step of it
// where stock's own master counter took it.
static void stretch(void)
{
    int in = S8(PATTERN_PLAYING_AT), to, t, busy = 0;
    unsigned now = U32(CLOCK_AT), from = now - U8(MASTER_PULSE_AT) * PULSE;
    if (!stretching) {
        if (in < 0 || !advanced(in) || thirds(S8(MASTER_SPEED_AT)) == 3 || scale(in) != S8(MASTER_SPEED_AT))
            return;
        stretched = in;
        stretching = 1;
        for (t = 0; t < TRACKS; t++)
            stretches[t].on = stretches[t].first = stretches[t].ending = 0;
    }
    to = thirds(S8(MASTER_SPEED_AT));
    for (t = 0; t < TRACKS; t++) {
        struct stretch *s = &stretches[t];
        int pulse = S8(TRACK_PULSE_AT + t);
        if (S8(TRACK_RESTART_AT + t) >= 0) {
            busy = 1;
            if (!s->on)
                continue;
            if (!S8(TRACK_RESTART_AT + t))
                restart(t);
            else
                s->ending = 1;      // its step ended with the master's: stock had its own speed
            continue;
        }
        if (in != stretched)
            continue;
        if (!s->on) {
            s->due = now + (pulse ? step_pulses_set(t) - pulse : 0) * PULSE;
            s->thirds = 3;
            s->hold = 0;
            s->on = 1;
        }
        if (s->first) {             // on its way: the scale counts from its first step on
            if (pulse)
                continue;
            s->first = 0;
            s->thirds = to;
        }
        rescale(t, from, to);
        if (s->hold && S8(TRACK_PULSE_AT + t) >= 30) {
            pulse = s->hold < 20 ? s->hold : 20;
            U8(TRACK_PULSE_AT + t) -= pulse;
            s->hold -= pulse;
        }
        U8(TRACK_PULSE_COPY_AT + t) = phase(t);
        s->step = U8(TRACK_STEP_AT + t);
        s->pass = U8(TRACK_PASS_AT + t);
    }
    if (in < 0 || (in != stretched && !busy) || (in == stretched && !advanced(in))) {
        if (in == stretched)
            for (t = 0; t < TRACKS; t++)
                let_go(t);
        stretching = 0;             // another pattern plays: stock has begun it as its own
    }
}

// 1 if it changed tracks: work enough for one block.
static int block(void)
{
    int t, end = TRACKS, remake, leaving = 0, same = S8(PATTERN_PLAYING_AT) == pattern;
    int speed = S8(MASTER_SPEED_AT), paced = speed != pace, playing = U32(PLAYING_AT) == 1;
    int spread = same && playing && beat >= 2 * PARTS, fresh;
    if (paced) {                    // SCALE has changed under a roll: every track anew
        pace = speed;
        asked++;
        ranging = 0;
    }
    // Tracks changed in different pulses would drift apart, and all in one block is a
    // peak: they are changed in a few blocks of one pulse. A late key waits for the next.
    fresh = asked != answered || want != done;
    if (part && (fresh || U32(CLOCK_AT) != part_at))
        spread = 0;
    else if (!part && spread && fresh && beat - age < PARTS)
        return 0;
    if (!same || !playing)
        want = 0;
    if (want == RANGE) {
        int was = ranging;
        range_clock();
        if (ranging && !was && spread && !part)
            return 1;               // it went through all tracks: they change from the next block on
    }
    if (want != RANGE)
        ranging = 0;
    remake = asked != answered || caught != ranging;
    caught = ranging;
    answered = asked;
    if (U32(CLOCK_AT) - grid >= 2u * GRID * PULSE)     // one stays behind: a hit may be before now
        grid += ((U32(CLOCK_AT) - grid) / (GRID * PULSE) - 1) * (GRID * PULSE);
    if (part && !remake && !fresh && same) {
        t = part;
        remake = part_remakes;
    } else {
        if (want && want == done && !remake && !part) {
            if (!rebuilt()) {
                int turns = beat >= ROOMY ? 1 : TURN;
                if (beat >= ROOMY && (looks >= TRACKS || hurry) && hits())
                    return 1;
                looks++;
                for (t = 0; t < turns; t++) {
                    int k = next_track();
                    one_track(k, 1, 0, 1);
                    if (tracks[k].steps)
                        rolling = 1;    // a pad joined a roll no other track was in
                }
                return beat >= ROOMY;
            }
            spread = 0;             // stock would play its own list on the next pulse
        }
        start_grid(paced);
        t = 0;
        rolling = 0;
    }
    if (spread && t + PART < TRACKS)
        end = t + PART;
    for (; t < end; t++) {
        one_track(t, same, remake, 0);
        if (tracks[t].steps)
            rolling = 1;
        leaving |= tracks[t].leaving;
    }
    part = end < TRACKS ? end : 0;
    part_remakes = remake;
    part_at = U32(CLOCK_AT);
    done = want;
    return !leaving;
}

void roll_repeat_block(void)
{
    unsigned sr = mask_interrupts();
    int t, busy = 0, playing = U32(PLAYING_AT) == 1;
    // The audio interrupt can come in the middle of the sequencer's: wait a block.
    if (playing && U32(CLOCK_AT) != U32(CLOCK_DONE_AT)) {
        restore_interrupts(sr);
        return;
    }
    if (!playing)
        for (t = 0; t < TRACKS; t++)
            tracks[t].hit = tracks[t].owed = 0;
    if (playing) {
        age++;
        if (U32(CLOCK_AT) != home_seen || home_pattern < 0) {   // once a pulse
            int first = home_pattern < 0;
            beat = first ? 0 : age;
            age = looks = 0;
            keep_home();
            if (first)
                go_on();
            if (homing)
                go_home();
            stretch();
            put |= stretching;
        }
    } else {
        home_pattern = -1;
        homing = 0;
        stretching = 0;
    }
    if (put) {                      // the rest of it in the next block
        put = 0;
        restore_interrupts(sr);
        return;
    }
    if (want || rolling || done || ranging || part)     // the last two: a roll no track took
        busy = block();
    else if (playing)
        for (t = 0; t < (known ? TURN : TRACKS); t++)
            remember(known ? next_track() : t);
    known = playing;
    if (playing && !busy && (rolling || hurry))
        hits();
    restore_interrupts(sr);
}

static int recording(void)
{
    void *app = (void *)APP();
    return GRID_REC(app) || LIVE_REC(app);
}

static void roll(int thirtyseconds)
{
    unsigned sr = mask_interrupts();
    if (thirtyseconds && !rolling && !want)
        pattern = S8(PATTERN_PLAYING_AT);
    want = U32(PLAYING_AT) == 1 && pattern >= 0 ? thirtyseconds : 0;
    restore_interrupts(sr);
}

// The key without the running light on it.
static int resting(int key)
{
    unsigned at;
    if (key >= KEY_SPEED && key < KEY_SPEED + SPEED_KEYS) {
        return S8(PATTERN_PLAYING_AT) < 0 ? 0 : scale(S8(PATTERN_PLAYING_AT)) == SPEED_OF(key) ? TEAL_BRIGHT : TEAL;
    }
    if (key >= KEY_FIRST)
        return U32(PLAYING_AT) != 1 ? 0 : want == 1 << (key - KEY_FIRST) ? BRIGHT : DIM;
    if (key >= 4 || S8(PATTERN_PLAYING_AT) < 0)
        return key < 4 ? PAGE_FREE : 0;
    at = PROJECT() + CHOICES + CHOICES_BYTES * S8(PATTERN_PLAYING_AT);
    return U8(at + CHOSEN_PAGES) >> key & 1 ? PAGE_LOOPS : PAGE_FREE;
}

// The colour stock's LED routine last gave a key. It keeps four palette entries
// a key and a byte for their order, with a table that says what the order
// becomes when an entry is used: the entry that leaves it as it is came last.
static int led_shown(int led)
{
    int order = U8(LED_ORDER_AT + led), entry;
    for (entry = 0; entry < 4; entry++)
        if (U8(LED_NEXT_ORDER_AT + 16 * order + 4 * entry + 3) == order)
            return S8(LED_ENTRIES_AT + 4 * led + entry);
    return 0;
}

// A key or pad lit in our colour for a while gets back what it showed before:
// in pattern select stock lights the TRIG keys once and does not draw them again.
// The pads keep their own palette entry, whose colour stock goes on changing with
// each hit, so only the entry they show is swapped.
#define LAMPS (PAGE_STEPS + PADS + 1)       // the TRIG keys, the pads, FX
static unsigned ours;               // lamps that show our colour
static signed char before[LAMPS], painted[LAMPS];

static int lamp_led(int lamp)
{
    int pad = lamp - PAGE_STEPS;
    return pad < 0 ? lamp : pad == FX ? LED_FX : LED_PADS + pad;
}

// Colour below 0: back to what it showed.
static void paint(int lamp, int colour)
{
    int led = lamp_led(lamp), shown;
    unsigned bit = 1u << lamp;
    if (colour < 0 && !(ours & bit))
        return;
    shown = led_shown(led);
    if (colour < 0) {
        ours &= ~bit;               // unless stock has lit it anew since
        if (shown == painted[lamp] || shown == RUNNING_RANGE)
            LED(led, before[lamp]);
        return;
    }
    // stock's own running light is not a colour to give back
    if (!(ours & bit))
        before[lamp] = shown < 0 || shown == RUNNING_RANGE ? 0 : shown;
    else if (shown != painted[lamp] && shown != RUNNING_RANGE)
        before[lamp] = shown;
    ours |= bit;
    painted[lamp] = colour;
    if (shown != colour)
        LED(led, colour);
}

// The keys of a range are purple, and the running light moves over them. The
// other keys stay stock's but for its white running light. With FUNC held and no
// range yet all of them are a low purple, as a reminder.
#define SHOW_NONE 0
#define SHOW_RANGE 1
#define SHOW_HINT 2
static void range_lights(int show)
{
    int i, key = -1, to = 0;
    if (!show && !(ours & ((1u << PAGE_STEPS) - 1)))
        return;
    if (show == SHOW_RANGE) {
        key = sounding[range_track] % PAGE_STEPS;
        to = range_from + tracks[range_track].steps - 1;
        if (!tracks[range_track].steps || to > range_to)
            to = range_to;
    } else if (show == SHOW_HINT && watched >= 0 && known) {
        key = sounding[watched] % PAGE_STEPS;
    }
    for (i = 0; i < PAGE_STEPS; i++) {
        int colour = !show ? -1 : i == key ? RUNNING_RANGE : show == SHOW_HINT ? HINT
            : i >= range_from % PAGE_STEPS && i <= to % PAGE_STEPS ? DIM : -1;
        int was = ours >> i & 1;
        paint(i, colour);
        if (show && colour < 0 && !was && led_shown(i) == RUNNING_RANGE)
            LED(i, 0);              // stock's running light, left behind outside the range
    }
}

// The tracks that take part, as stock's PAGE screen shows them.
static void pad_lights(int on)
{
    int i;
    if (!on && !(ours >> PAGE_STEPS))
        return;
    for (i = 0; i <= FX; i++)
        paint(PAGE_STEPS + i, !on ? -1 : U8(choices() + CHOSEN_TRACKS + i) ? TAKES_PART : LEFT_OUT);
}

// TRIG 9 to 12's teal, the hue of TRIG MUTES, follows LED INTENSITY. Stock's two colours come
// back once the keys are dark, unless stock has set its palette anew since.
static void teal(int on)
{
    static const unsigned char rgb[2][3] = { { 0, 13, 9 }, { 0, 26, 18 } }, scale[3] = { 31, 24, 15 };
    static unsigned stock[2], set[2];
    static unsigned char lent;
    int theme = LED_THEME(), i;

    if (!on && !lent)
        return;
    theme = theme < 0 || theme > 5 ? 0 : theme >> 1;
    for (i = 0; i < 2; i++) {
        unsigned now = U32(PALETTE_AT + 4 * (TEAL + i)) & 0xffffff;
        if (on) {
            if (!lent || now != set[i])
                stock[i] = now;
            set[i] = rgb[i][1] * scale[theme] / 31 << 8 | rgb[i][2] * scale[theme] / 31;
            now = set[i];
        } else if (now == set[i])
            now = stock[i];
        SET_PALETTE(TEAL + i, now >> 16 & 31, now >> 8 & 31, now & 31);
    }
    lent = on;
}

static void lights(int on)
{
    int i, key = -1;
    if (!on && !lit)
        return;
    if (on)
        teal(1);
    if (on && watched >= 0 && known && U32(PLAYING_AT) == 1) {
        key = sounding[watched] % PAGE_STEPS;
        if ((key >= KEY_FIRST && want == 1 << (key - KEY_FIRST)) || resting(key) == TEAL_BRIGHT)
            key = -1;               // a held key and the speed keep their colour
    }
    if (running >= 0 && running != key)
        LED(running, (on || running < 4) ? resting(running) : 0);    // a page key keeps its colour till stock's screen closes
    for (i = KEY_SPEED; i < KEY_FIRST + ROLL_KEYS; i++)
        if (i != key)
            LED(i, on ? resting(i) : 0);
    if (key >= 0)
        LED(key, RUNNING);
    running = key;
    lit = on;
    if (!on)
        teal(0);
}

// Loop from the lowest to the highest key held, on the page that is heard.
static void range(void)
{
    int from = 0, to = PAGE_STEPS - 1, page;
    unsigned sr;
    while (from < PAGE_STEPS && !(span >> from & 1))
        from++;
    while (to > from && !(span >> to & 1))
        to--;
    if (from >= to) {
        if (want == RANGE)
            roll(0);
        return;
    }
    sr = mask_interrupts();
    if (want != RANGE) {
        range_track = watched >= 0 ? watched : 0;
        page = known ? sounding[range_track] / PAGE_STEPS : 0;
    } else {
        page = range_from / PAGE_STEPS;
    }
    range_from = page * PAGE_STEPS + from;
    range_to = page * PAGE_STEPS + to;
    asked++;
    restore_interrupts(sr);
    roll(RANGE);
}

// The top of stock's stack of windows.
static unsigned top_view(void)
{
    unsigned node = views ? U32(views + MANAGER_TOP) : 0;
    unsigned view = node ? U32(node + NODE_VIEW) : 0;
    return view ? U32(view) : 0;
}

// TRIG MUTES, ACCENT, SWING, SLIDE and SCALE give FUNC + TRIG a job of their own.
static int keys_taken(void)
{
    unsigned top = top_view();
    return top == TRIG_MUTES_VTABLE || top == ACCENT_VTABLE || top == SWING_VTABLE
        || top == SLIDE_VTABLE || top == SCALE_VTABLE;
}

// Pattern select is on: the TRIG keys show the bank's patterns.
static int selecting(void)
{
    unsigned node = views ? U32(views + MANAGER_TOP) : 0;
    int depth;
    for (depth = 0; node && depth < 16; depth++, node = U32(node + NODE_BELOW)) {
        unsigned view = U32(node + NODE_VIEW);
        if (view && U32(view) == SELECT_VTABLE)
            return U8(U32(view + SELECT_EDITOR) + EDITOR_SELECTING);
    }
    return 0;
}

// FUNC is held where two TRIG keys would make a loop and show nothing of their own:
// a parameter page, alone or in MUTE, CHRO, SCNE or PERF mode.
static int hinting(void)
{
    unsigned top;
    if (want || taken || !IS_KEY_HELD(KEY_FUNC) || IS_KEY_HELD(KEY_PAGE) || U32(PLAYING_AT) != 1)
        return 0;
    top = top_view();
    return (top == PAGES_VTABLE || top == MUTE_VTABLE || top == CHRO_VTABLE || top == SCNE_VTABLE
        || top == PERF_VTABLE) && !recording() && !selecting();
}

static int range_key(int key, unsigned flags)
{
    int bit = 1 << key;
    if (!(flags & FLAG_DOWN)) {
        if (span & bit) {
            span &= ~bit;
            if (want == RANGE)
                range();
        }
        if (!(kept & bit))
            return 0;
        kept &= ~bit;
        return 1;
    }
    if (kept & bit)
        return 1;
    if ((flags & FLAG_REPEAT) || (span & bit) || taken || !IS_KEY_HELD(KEY_FUNC)
            || IS_KEY_HELD(KEY_PAGE) || U32(PLAYING_AT) != 1 || keys_taken() || recording())
        return 0;
    span |= bit;
    if (!(span & (span - 1)))
        return 0;                   // one key alone stays stock's
    kept |= bit;
    project = PROJECT();
    range();
    return 1;
}

// With a range on, a pad or FX takes its track in or out, as under stock's PAGE
// screen, and plays nothing. The choice is the pattern's own, the one stock keeps.
static int pad_key(int key, unsigned flags)
{
    int track = key == KEY_FX ? FX : key - KEY_PAD, bit;
    unsigned at;
    if (track < 0 || track > FX || (track == FX && key != KEY_FX))
        return 0;
    bit = 1 << track;
    if (!(flags & FLAG_DOWN)) {
        if (!(pads & bit))
            return 0;
        pads &= ~bit;
        return 1;
    }
    if (pads & bit)
        return 1;
    if ((flags & FLAG_REPEAT) || want != RANGE || IS_KEY_HELD(KEY_PAGE))
        return 0;
    pads |= bit;
    at = choices();
    U8(at + CHOSEN_TRACKS + track) ^= 1;
    if (EDITED_CHOICES(project) == at)      // page loops: stock's lists follow the choice
        REBUILD_LISTS();
    pad_lights(1);
    return 1;
}

// The panel tells of a pad twice: as a key (above), and as a strike with its force,
// then its pressure, which play the sound and select the track. These three stand in
// stock's message loop where it hands the second kind to its windows.
static int struck_pad(void *event)
{
    unsigned pad = *(unsigned *)((char *)event + PAD_EVENT_PAD);
    return pad < PADS ? 1 << pad : 0;
}

unsigned roll_repeat_strike(void *brain, void *event)
{
    int bit = struck_pad(event);
    if (want == RANGE && !IS_KEY_HELD(KEY_PAGE)) {
        struck |= bit;
        return 1;
    }
    struck &= ~bit;
    return ((pad_event_t)PAD_STRIKE_AT)(brain, event);
}

unsigned roll_repeat_lift(void *brain, void *event)
{
    int bit = struck_pad(event);
    if (struck & bit) {
        struck &= ~bit;
        return 1;
    }
    return ((pad_event_t)PAD_STRIKE_AT)(brain, event);
}

unsigned roll_repeat_press(void *brain, void *event)
{
    if (struck & struck_pad(event))
        return 1;
    return ((pad_event_t)PAD_PRESS_AT)(brain, event);
}

// The rolling key went up: another one still held takes over.
static void hand_over(void)
{
    int i;
    for (i = 0; i < ROLL_KEYS && !(taken >> i & 1); i++)
        ;
    roll(i < ROLL_KEYS ? 1 << i : 0);
}

// The word on the screen after a tap, drawn in the PAGE screen's place.
static const char *said;
static int said_ticks;              // how long it still shows
static unsigned page_view;          // stock's PAGE screen while it is up

static void say(const char *text)
{
    said = text;
    said_ticks = SAY_TICKS;
    if (page_view)
        VIEW_REDRAW(page_view);
}

// TRIG 9 to 12 under PAGE, or with a roll on, set the pattern's SCALE as its window
// does (MASTER SCALE in ADVANCED). All tracks take it on the pattern's next step.
static int speed_key(int key, unsigned flags)
{
    static const char *const name[SPEED_KEYS] = { "SCALE 1/2X", "SCALE 3/4X", "SCALE 1X", "SCALE 3/2X" };
    int bit = 1 << (key - KEY_SPEED), speed = SPEED_OF(key), in;
    if (!(flags & FLAG_DOWN)) {
        if (!(speed_taken & bit))
            return 0;
        speed_taken &= ~bit;
        return 1;
    }
    if (speed_taken & bit)
        return 1;
    if ((flags & FLAG_REPEAT) || span || !(taken || IS_KEY_HELD(KEY_PAGE)) || IS_KEY_HELD(KEY_FUNC)
            || recording())
        return 0;
    speed_taken |= bit;
    in = S8(PATTERN_PLAYING_AT);
    project = PROJECT();
    if (in < 0 || EDITED_CHOICES(project) != project + CHOICES + CHOICES_BYTES * in)
        return 1;                   // another pattern is being edited than plays
    SET_SPEED(0, speed);
    homing = speed == UNITY && U32(PLAYING_AT) == 1 && S8(MASTER_SPEED_AT) != UNITY;
    say(name[key - KEY_SPEED]);
    return 1;
}

int roll_repeat_key(void *brain, void *event)
{
    int key = *(int *)((char *)event + 12);
    unsigned flags = *(unsigned *)((char *)event + 16);
    int i, bit;
    views = *(unsigned *)((char *)brain + 32);
    if (key == KEY_PAGE) {          // before stock draws the keys again
        range_lights(SHOW_NONE);
        pad_lights(0);
        if (!(flags & FLAG_DOWN))
            lights(0);
    }
    if (key >= 0 && key < PAGE_STEPS && range_key(key, flags))
        return 1;
    if (pad_key(key, flags))
        return 1;
    if (key >= KEY_SPEED && key < KEY_SPEED + SPEED_KEYS && speed_key(key, flags))
        return 1;
    i = key - KEY_FIRST;
    if (i < 0 || i >= ROLL_KEYS)
        return 0;
    bit = 1 << i;
    if (!(flags & FLAG_DOWN)) {
        if (!(taken & bit))
            return 0;
        taken &= ~bit;
        if (want == bit)
            hand_over();
        return 1;
    }
    if (taken & bit)
        return 1;
    if ((flags & FLAG_REPEAT) || span || !IS_KEY_HELD(KEY_PAGE) || IS_KEY_HELD(KEY_FUNC) || recording())
        return 0;
    taken |= bit;
    project = PROJECT();
    roll(bit);
    return 1;
}

// Stock's PAGE screen draws a banner over the page. The header shows the same
// (roll_repeat_draw), so its view gets a copy of its class's table whose draw
// shows only a speed key's word, whose lights routine puts our colours on after stock's, and
// whose key routine leaves the parameter page keys to the page underneath (stock
// closes the PAGE screen on them and changes no page). The table has 18 entries
// on OS 1.74; the view's life stays stock's.
#define VTABLE_HEAD 2               // offset to top and type, before the table
#define VTABLE_SLOTS 18
#define VTABLE_DRAW 4
static unsigned quiet[VTABLE_HEAD + VTABLE_SLOTS];
#define VTABLE_KEY 2                // (view, event): 1 if the view took the key
#define VTABLE_LIGHTS 5
#define KEY_PAGE_FIRST 0x30          // TRIG, SRC, SMPL, FLTR, AMP, LFO
#define KEY_PAGE_LAST 0x35
// Nothing but the word a speed key says, in a box as stock's messages have.
static void word_draw(void *view, void *bmp)
{
    const signed char *widths = *(const signed char *const *)(POPUP_FONT_AT + FONT_WIDTHS);
    const char *c;
    int wide = 0, left;
    (void)view;
    if (!said_ticks)
        return;
    for (c = said; *c; c++)
        wide += widths[(unsigned char)*c] + 1;
    left = 64 - wide / 2;
    FILLRECT(bmp, left - 7, 22, left + wide + 5, 40, 0);
    FRAME(bmp, left - 6, 23, left + wide + 4, 39, 1);
    TEXT_DRAW(bmp, POPUP_FONT_AT, left, 29, 0, 0, wide + 8, "%s", said);
}

// Stock lights the page keys red: ours go over them, each tick and straight after
// the view has set its lights, so a press never shows stock's red.
typedef void (*view_lights_t)(void *view, void *dirty);
typedef int (*view_key_t)(void *view, void *event);
static void page_lights(void)
{
    int key;
    for (key = 0; key < 4; key++)
        if (key != running)
            LED(key, resting(key));
}
#define QUIET_VTABLE ((unsigned)&quiet[VTABLE_HEAD])
static int page_view_open(void);
static void view_lights(void *view, void *dirty)
{
    ((view_lights_t)U32(PAGE_VIEW_VTABLE + 4 * VTABLE_LIGHTS))(view, dirty);
    if (page_view_open())           // not once the view has closed
        page_lights();
}
static int view_key(void *view, void *event)
{
    int key = *(int *)((char *)event + 12);
    if (key >= KEY_PAGE_FIRST && key <= KEY_PAGE_LAST)
        return 0;                   // on to the page under the PAGE screen
    return ((view_key_t)U32(PAGE_VIEW_VTABLE + 4 * VTABLE_KEY))(view, event);
}

static int page_view_open(void)
{
    unsigned node = views ? U32(views + MANAGER_TOP) : 0;
    int depth;
    for (depth = 0; node && depth < 16; depth++, node = U32(node + NODE_BELOW)) {
        unsigned view = U32(node + NODE_VIEW);
        if (view && U32(view) == PAGE_VIEW_VTABLE) {
            int i;
            if (!quiet[VTABLE_HEAD + VTABLE_DRAW]) {
                for (i = 0; i < VTABLE_HEAD + VTABLE_SLOTS; i++)
                    quiet[i] = U32(PAGE_VIEW_VTABLE - 4 * VTABLE_HEAD + 4 * i);
                quiet[VTABLE_HEAD + VTABLE_DRAW] = (unsigned)word_draw;
                quiet[VTABLE_HEAD + VTABLE_LIGHTS] = (unsigned)view_lights;
                quiet[VTABLE_HEAD + VTABLE_KEY] = (unsigned)view_key;
            }
            U32(view) = QUIET_VTABLE;
        }
        if (view && U32(view) == QUIET_VTABLE) {
            page_view = view;
            return 1;
        }
    }
    page_view = 0;
    return 0;
}

static int page_open;               // stock's PAGE screen is up, as of the last tick

void roll_repeat_tick(void *ctrl)
{
    int i;
    (void)ctrl;
    if (taken) {
        for (i = 0; i < ROLL_KEYS; i++)     // a release we never saw
            if ((taken >> i & 1) && !IS_KEY_HELD(KEY_FIRST + i)) {
                taken &= ~(1 << i);
                if (want == 1 << i)
                    hand_over();
            }
        if (want && recording())
            roll(0);
    }
    for (i = 0; speed_taken && i < SPEED_KEYS; i++)
        if ((speed_taken >> i & 1) && !IS_KEY_HELD(KEY_SPEED + i))
            speed_taken &= ~(1 << i);
    if (span) {
        unsigned was = span;
        for (i = 0; i < PAGE_STEPS; i++)
            if ((span >> i & 1) && !IS_KEY_HELD(i))
                span &= ~(1 << i);
        kept &= span;
        if (want == RANGE && recording())
            roll(0);
        else if (want == RANGE && span != was)
            range();
    }
    for (i = 0; pads && i <= FX; i++)       // and of a pad
        if ((pads >> i & 1) && !IS_KEY_HELD(i == FX ? KEY_FX : KEY_PAD + i))
            pads &= ~(1 << i);
    watched = SELECTED_TRACK(PROJECT_SEQ(PROJECT()));
    if (watched >= TRACKS)
        watched = -1;
    i = want == RANGE && !IS_KEY_HELD(KEY_PAGE);
    range_lights(i ? SHOW_RANGE : hinting() ? SHOW_HINT : SHOW_NONE);
    pad_lights(i);
    i = page_view_open();               // every tick: the banner goes before it is drawn
    page_open = i;
    if (i)
        page_lights();
    if (said_ticks && !--said_ticks && i)
        VIEW_REDRAW(page_view);
    lights(IS_KEY_HELD(KEY_PAGE) && i);
}

// A loaded project comes with empty lists.
void roll_repeat_project(int how, unsigned dropped)
{
    unsigned sr = mask_interrupts();
    int t;
    (void)how;
    (void)dropped;
    want = 0;
    done = 0;
    rolling = 0;
    ranging = 0;
    caught = 0;
    answered = asked;
    known = 0;
    for (t = 0; t < TRACKS; t++)
        tracks[t].steps = tracks[t].hit = tracks[t].owed = tracks[t].leaving = 0;
    restore_interrupts(sr);
}

// The header in place of stock's banner: a black strip takes the play arrow's
// place right of the tempo, with a tiny 1 2 3 4 in white and one white pixel
// under each page that loops. It shows while PAGE is held, with no pixels if
// no page loops, and stays for as long as pages loop, playing or stopped.
// A white row stays above and below the strip. Nothing else in the header moves.
// Rows count from the top here; the screen's own count up from the bottom.
#define HEAD_ROWS 9
#define TEXT_TOP 2                  // the header's text starts two rows down
#define TEXT_ROWS 5
#define DIVIDER 70                  // between the title and the tempo
#define TEMPO_END 111               // first column after the tempo's text
#define MARK_LEFT 120               // stock's play, stop and pause marks sit from here
#define STRIP 112                   // black to the right edge, a white column after the tempo,
#define STRIP_TOP 1                 // rows 1 to 7
#define STRIP_ROWS 7
#define DIGITS 113
#define DIGIT_TOP 2
#define DIGIT_SIZE 3
#define DIGIT_STEP 4
#define MARK_ROW 6                  // the pixel under a looping page's digit


static int shown(void *bmp, int x, int row)
{
    int y = 63 - row;
    unsigned *data = *(unsigned **)((char *)bmp + 16);
    return data[x * *(int *)((char *)bmp + 12) + (y >> 5)] >> (31 - (y & 31)) & 1;
}

static void white(void *bmp, int x, int row)
{
    int y = 63 - row;
    unsigned *data = *(unsigned **)((char *)bmp + 16);
    data[x * *(int *)((char *)bmp + 12) + (y >> 5)] |= 0x80000000u >> (y & 31);
}

void roll_repeat_draw(void *bmp, void *ctrl)
{
    // a digit's rows, the left pixel bit 2
    static const unsigned char digit[4][DIGIT_SIZE] = {
        { 2, 2, 2 }, { 6, 2, 3 }, { 7, 3, 7 }, { 5, 7, 1 } };
    unsigned mask;
    int row, x, page;
    (void)ctrl;
    mask = S8(PATTERN_PLAYING_AT) < 0 ? 0
        : U8(PROJECT() + CHOICES + CHOICES_BYTES * S8(PATTERN_PLAYING_AT) + CHOSEN_PAGES) & 15;
    if (!page_open && !mask)
        return;
    // Only stock's own header: the divider, and white round the play, stop or
    // pause mark, which the strip covers.
    for (row = 0; row < HEAD_ROWS; row++) {
        if (shown(bmp, DIVIDER, row) || !shown(bmp, DIVIDER + 1, row))
            return;
        for (x = TEMPO_END; x < 128; x++) {
            int mark = x >= MARK_LEFT && row >= TEXT_TOP && row < TEXT_TOP + TEXT_ROWS;
            if (!mark && !shown(bmp, x, row))
                return;
        }
    }
    FILLRECT(bmp, STRIP, 63 - (STRIP_TOP + STRIP_ROWS - 1), 127, 63 - STRIP_TOP, 0);
    for (page = 0; page < 4; page++) {
        int left = DIGITS + DIGIT_STEP * page;
        for (row = 0; row < DIGIT_SIZE; row++)
            for (x = 0; x < DIGIT_SIZE; x++)
                if (digit[page][row] >> (DIGIT_SIZE - 1 - x) & 1)
                    white(bmp, left + x, DIGIT_TOP + row);
        if (mask >> page & 1)
            white(bmp, left + 1, MARK_ROW);
    }
}
