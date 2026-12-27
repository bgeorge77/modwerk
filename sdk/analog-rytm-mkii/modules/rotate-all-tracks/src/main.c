// SPDX-License-Identifier: GPL-3.0-or-later
// Rotate All Tracks, Analog Rytm MKII OS 1.74.
//
// In GRID RECORDING, FUNC + UP moves every track's trigs one step later and FUNC + DOWN
// one step earlier, with everything stock's own FUNC + RIGHT and LEFT take along. The swing
// trigs stay on their steps, as there. A track wraps within its own length. A key kept down repeats.
//
// While the pattern plays, FUNC + DOWN is hit on the ONE and held: four boxes count the
// beats, and on FOUR the step that played at the hit becomes step 1 of every track. The
// playing position moves by the same number of steps, so nothing jumps; a hit that came
// from a step with swing to one without, or back, takes the swing of its new step. Let go before FOUR
// and nothing changes; a tap moves everything one step earlier, on its release.
//
// Two things stock's shift leaves out are added:
// - A track in Euclidean mode has its TRO turned, so its pulses come along.
// - On the FX track the retrig settings of steps without a retrig stay in place. Stock
//   plays nothing from them, and another module may keep data of a step there.
//
// In a page loop the count turns only the steps in the loop: the ONE becomes its first.
//
// A menu or window that uses UP and DOWN takes them before the sequencer's main view does.
// A held TRIG (its retrig window), STEP RECORDING and CHROMATIC mode, where FUNC + UP and
// DOWN move the pads an octave, are left to stock here.

typedef unsigned word_t;
typedef word_t (*fn0_t)(void);
typedef word_t (*fn1_t)(word_t);
typedef word_t (*fn2_t)(word_t, word_t);
typedef word_t (*fn3_t)(word_t, word_t, word_t);
typedef void (*make_message_t)(word_t *count, int a, int b, word_t *scratch, const char *text);

#define VIEW_KEY_AT 0x4003cc94              // (view, event) -> taken: the main view's slot 2
#define VIEW_EDITOR 108                     // ... its editor state
#define IN_GRID_REC_AT 0x4003625c           // (editor state)
#define IN_STEP_REC_AT 0x400363bc           // (editor state): true together with the one above
#define TRIG_HELD_AT 0x400367c6             // (editor state)

#define EV_KEY 12
#define EV_FLAGS 16
#define FLAG_DOWN 1
#define FLAG_FUNC 2
#define FLAG_REPEAT 8
#define KEY_UP 0x42
#define KEY_DOWN 0x43
#define KEY_NO 0x45
#define IS_KEY_HELD_AT 0x40081c28

// The view stack: brain + 32 the manager, + 20 its list's sentinel, + 24 the top node; a
// node's next at + 4, its view at + 8.
#define BRAIN_AT 0x419f28f8
#define BRAIN_VIEWS 32
#define MANAGER_LIST 20
#define MANAGER_TOP 24
#define NODE_NEXT 4
#define NODE_VIEW 8
#define CHROMATIC_VTABLE 0x401e1394

#define PROJECT_SINGLETON_AT 0x4017fa0a     // () -> the project
#define PATTERN_AT 0x400af0ac               // (project) -> the pattern being edited
#define PATTERN_TRACK_AT 0x400ab29e         // (pattern, track) -> the track's accessor
#define PATTERN_STEPS_AT 0x400ab2c4         // (pattern, track) -> its steps
#define TRACK_NOTIFY 16                     // track method: (track, what changed), 0 is all
#define TRACK_DATA 40                       // track method: (track) -> its live data
#define TRACK_LOCKS 44                      // the locks' accessor, with the same methods,
#define TRACK_INDEX 64                      // and the track's place in them
#define LOCKS_TRACK 5674                    // a track's locks: 88 bytes a step, then flags
#define LOCKS_STEP 88

#define IS_EUCLIDEAN_AT 0x400c0e6e          // (track)
#define SET_TRO_AT 0x400c11aa               // (track, value), 63 is no rotation
#define PLACE_PULSES_AT 0x400c1a04          // (track, 1): as after a turn of the EUCLIDEAN page's knobs
#define DATA_TRO 719
#define TRO_ZERO 63

#define DATA_BYTES 128                      // nine bytes a step from here, 64 of each;
#define BYTE_FIELDS 9                       // before them the step's flags, a word
#define DATA_RETRIG 384                     // LEN, RATE and VEL, a byte a step each
#define DATA_LOOP 852                       // PAGE loop: how many steps, 0 is off, and which
#define RETRIG_FIELDS 3
#define STEP_RETRIG 2
#define STEP_SWING 16                       // stays on its step
#define TRACKS 13
#define FX 12
#define STEPS 64

// Stock's short message: a shared object of kind MESSAGE_KIND with a text.
#define MAKE_MESSAGE_AT 0x40185958          // (&shared.count, 0, 0, &scratch, text)
#define SHARED_OBJECT_AT 0x40170c76         // (&shared.count, kind) -> the object
#define MESSAGE_KIND 0x401c5de0
#define SHOW_MESSAGE_AT 0x40078684          // (view, &shared, 0)
#define SHARED_DROP_AT 0x40170bd8           // (&shared.count)

#define METHOD(o, at) (*(word_t *)(*(word_t *)(o) + (at)))

// The sequencer. Its pulse interrupt, 24 a beat, moves all of these.
#define PATTERNS_AT 0x407dd8e3              // the live patterns
#define PATTERN_SIZE 85760
#define MASTER_LENGTH 0x14eb3               // in the pattern, a word; 1 is INF
#define PLAYING_AT 0x405c8cf8               // 1 while playing
#define PLAYING_PATTERN_AT 0x405c8d04
#define CLOCK_AT 0x405c8b20
#define CLOCK_DONE_AT 0x42ac13e4            // equal while no pulse is half done
#define NOW_AT 0x8000fe54                   // the time CLOCK_AT, of the next pulse, is compared with,
#define PULSE_HALF 450000                   // half a pulse in it, on the internal and an external clock
#define WAIT_READS 400000                   // at most this long for a pulse
#define MASTER_NEXT_AT 0x405c8c94           // the master's next step and the one playing, words
#define MASTER_STEP_AT 0x405c8c98
#define MASTER_PULSE_AT 0x405c8c96          // pulses into it
#define MASTER_SPEED_AT 0x405c8d24
#define TRACK_NEXT_AT 0x405c8cd0            // the same a track, bytes
#define TRACK_PULSE_AT 0x405c8cdd
#define TRACK_STEP_AT 0x405c8cea
#define TRACK_SPEED_AT 0x405c8d25
#define TRACK_PASS_AT 0x405c8de0            // steps into its loop
#define TRACK_LOOPS_AT 0x4193c024           // loops played, words: 1ST and A:B count them
#define RESTART_AT 0x405c8dd8               // the master is on its last step, and then:
#define TRACK_RESTART_AT 0x405c8d6a         // pulses until the track starts over, or below 0
#define STEP_PULSES_AT 0x401db6f8           // (speed) pulses a step
#define BEAT 24
#define BYTE(a) (*(volatile unsigned char *)(a))
#define HALF(a) (*(volatile unsigned short *)(a))
#define WORD(a) (*(volatile word_t *)(a))

#define FILLRECT_AT 0x40070726              // (bmp, x0, y0, x1, y1, colour), rows from the bottom
#define TEXT_DRAW_AT 0x4007154c             // (bmp, font, x, y, centred, 0, width, fmt, ...)
#define POPUP_FONT_AT 0x40278ea0            // the font of stock's short messages
#define FONT_WIDTHS 8                       // in a font: a table of letter widths
#define CTRL_REDRAW 0x20

// Another module may keep a position that must turn along, or a groove in the FX track's
// steps that must stay: 0 has it put that right.
extern void roll_repeat_moved(int master, const int *earlier);
extern void efgh_groove_moved(int earlier);
extern char core_zero[];
#define LINKED(f) ((volatile word_t)(word_t)(f) != (volatile word_t)(word_t)core_zero)

static unsigned short new_flags[STEPS];
static unsigned char new_bytes[BYTE_FIELDS][STEPS];
static unsigned char new_locks[STEPS][LOCKS_STEP];

enum { IDLE, HELD, SET, OVER };             // the DOWN key: a count runs, it is made, wait for the release
#define TAP_TICKS 6                         // a release within these is a tap,
#define SHOW_TICKS 3                        // and the boxes come up after these. 20 a second
#define FOUR_TICKS 6                        // the full boxes stay this long
static struct {
    int state, ticks, up, beats, shown;
    word_t view, pattern;
    int master, last, pulses;               // the ONE's step; the position last seen; since the ONE
    int one[TRACKS], length[TRACKS];
} count;

static void banner(word_t view, const char *text)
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

static unsigned char *data_of(word_t track)
{
    return (unsigned char *)((fn1_t)METHOD(track, TRACK_DATA))(track);
}

// TRO past either end of its range starts over: a whole turn is none.
static void turn_pulses(word_t track, int by, int steps)
{
    int tro = (data_of(track)[DATA_TRO] - TRO_ZERO + by) % steps;

    ((fn2_t)SET_TRO_AT)(track, (word_t)(tro + TRO_ZERO));
    ((fn2_t)PLACE_PULSES_AT)(track, 1);
}

static void copy(void *to, const void *from, int bytes)
{
    word_t *t = to;
    const word_t *f = from;

    for (; bytes > 0; bytes -= 4)
        *t++ = *f++;
}

static inline word_t mask(void)
{
    word_t sr;

    __asm__ volatile ("move.w %%sr,%0\n\tmove.w #0x2700,%%sr" : "=d"(sr) : : "memory", "cc");
    return sr;
}

static inline void unmask(word_t sr)
{
    __asm__ volatile ("move.w %0,%%sr" : : "d"(sr) : "memory", "cc");
}

// The step that plays at place `at` of a track: a page loop plays its own list of steps.
static int ring_step(const unsigned char *data, int at, int loop)
{
    return loop ? data[DATA_LOOP + 1 + at] & 63 : at;
}

static int less(int at, int earlier, int length)
{
    at -= earlier;
    return at < 0 ? at + length : at;
}

// A track's playing position, with interrupts masked. A place before the ONE belongs to
// the loop before.
static void move_position(int t, int earlier, int ring, int steps)
{
    int next = BYTE(TRACK_NEXT_AT + t), step = BYTE(TRACK_STEP_AT + t), whole = next / ring * ring;

    if (next % ring < earlier && WORD(TRACK_LOOPS_AT + 4 * t))
        WORD(TRACK_LOOPS_AT + 4 * t)--;
    next = less(next % ring, earlier, ring);
    BYTE(TRACK_PASS_AT + t) = (unsigned char)next;
    BYTE(TRACK_NEXT_AT + t) = (unsigned char)(whole + next < steps ? whole + next : next);
    BYTE(TRACK_STEP_AT + t) = (unsigned char)less(step % ring, earlier, ring);
}

// Turns a track's steps `earlier` places, 0 to ring - 1: with its position the steps of a
// page loop, else the whole track. The new steps are made aside and
// put in place in one go with the position, so the sequencer never builds a step from half
// of each. FX retrigs take their settings along, its other steps keep theirs: a step that a
// retrig left gets the settings of the step the retrigs moved onto, so that turning back
// restores everything.
static void turn_track(word_t track, int t, int earlier, int ring, int steps, int playing)
{
    unsigned char *data = data_of(track);
    word_t locks = *(word_t *)(track + TRACK_LOCKS), sr;
    unsigned char *lock = locks ? data_of(locks) : 0;
    const unsigned short *flags = (const unsigned short *)data;
    int i, f, loop = playing && data[DATA_LOOP];

    if (!lock || (int)*(word_t *)(track + TRACK_INDEX) < 0)
        return;
    lock += LOCKS_TRACK * *(int *)(track + TRACK_INDEX);
    copy(new_flags, data, sizeof new_flags);
    copy(new_bytes, data + DATA_BYTES, sizeof new_bytes);
    copy(new_locks, lock, sizeof new_locks);
    for (i = 0; i < ring; i++) {
        int from = ring_step(data, (i + earlier) % ring, loop), to = ring_step(data, i, loop);
        new_flags[to] = (unsigned short)((flags[from] & ~STEP_SWING) | (flags[to] & STEP_SWING));
        copy(new_locks[to], lock + LOCKS_STEP * from, LOCKS_STEP);
        for (f = 0; f < BYTE_FIELDS; f++)
            new_bytes[f][to] = data[DATA_BYTES + STEPS * f + from];
    }
    if (t == FX)
        for (i = 0; i < ring; i++) {
            int to = ring_step(data, i, loop), at = i;
            if (new_flags[to] & STEP_RETRIG)
                continue;
            while (flags[ring_step(data, at, loop)] & STEP_RETRIG)
                at = less(at, earlier, ring);
            for (f = 0; f < RETRIG_FIELDS; f++)
                new_bytes[(DATA_RETRIG - DATA_BYTES) / STEPS + f][to] = data[DATA_RETRIG + STEPS * f + ring_step(data, at, loop)];
        }
    sr = mask();
    copy(data, new_flags, sizeof new_flags);
    copy(data + DATA_BYTES, new_bytes, sizeof new_bytes);
    copy(lock, new_locks, sizeof new_locks);
    if (playing)
        move_position(t, earlier, ring, loop ? steps : ring);
    unmask(sr);
    if (((fn1_t)IS_EUCLIDEAN_AT)(track) & 0xff)
        turn_pulses(track, -earlier, steps);
    ((fn2_t)METHOD(track, TRACK_NOTIFY))(track, 0);     // stock saves what it is told of
    ((fn2_t)METHOD(locks, TRACK_NOTIFY))(locks, 0);
}

static word_t edited(void)
{
    return ((fn1_t)PATTERN_AT)(((fn0_t)PROJECT_SINGLETON_AT)());
}

static int steps_of(word_t pattern, int t)
{
    return (int)((fn2_t)PATTERN_STEPS_AT)(pattern, (word_t)t);
}

static void rotate_all(int by)
{
    word_t pattern = edited();
    int t;

    for (t = 0; t < TRACKS; t++) {
        word_t track = ((fn2_t)PATTERN_TRACK_AT)(pattern, (word_t)t);
        int steps = steps_of(pattern, t);

        if (data_of(track) && steps > 1 && steps <= STEPS)
            turn_track(track, t, by > 0 ? steps - 1 : 1, steps, steps, 0);
    }
    if (LINKED(efgh_groove_moved))
        efgh_groove_moved(0);
}

static int chromatic(void)
{
    word_t brain = *(volatile word_t *)BRAIN_AT, views = brain ? *(word_t *)(brain + BRAIN_VIEWS) : 0, node;
    int n;

    if (!views)
        return 0;
    for (node = *(word_t *)(views + MANAGER_TOP), n = 0; node && node != views + MANAGER_LIST && n < 32;
         node = *(word_t *)(node + NODE_NEXT), n++) {
        word_t view = *(word_t *)(node + NODE_VIEW);
        if (view && *(word_t *)view == CHROMATIC_VTABLE)
            return 1;
    }
    return 0;
}

static int in_grid_rec(word_t editor)
{
    return (((fn1_t)IN_GRID_REC_AT)(editor) & 0xff) && !(((fn1_t)IN_STEP_REC_AT)(editor) & 0xff);
}

// ---------------------------------------------------------------- the ONE

// The pattern that plays, if it is the one being edited.
static word_t playing_pattern(void)
{
    word_t live = PATTERNS_AT + PATTERN_SIZE * (word_t)(signed char)BYTE(PLAYING_PATTERN_AT);

    if (WORD(PLAYING_AT) != 1 || (word_t)data_of(((fn2_t)PATTERN_TRACK_AT)(edited(), 0)) != live)
        return 0;
    return live;
}

static int master_length(word_t live)
{
    int n = *(const short *)(live + MASTER_LENGTH);

    return n > 1 ? n : 0x10000;
}

static int step_pulses(word_t speed_at)
{
    int speed = BYTE(speed_at);

    return ((const int *)STEP_PULSES_AT)[speed < 7 ? speed : 2];
}

// Every loop's length, 0 for a track left alone. The master's end starts all tracks over,
// so of a longer track only the steps before it are heard, and turn.
static int ring_of(word_t pattern, int t)
{
    const unsigned char *data = data_of(((fn2_t)PATTERN_TRACK_AT)(pattern, (word_t)t));
    int steps = steps_of(pattern, t), pulses = step_pulses(TRACK_SPEED_AT + t);
    int heard = (master_length(count.pattern) * step_pulses(MASTER_SPEED_AT) + pulses - 1) / pulses;

    if (!data || steps < 1 || steps > STEPS)
        return 0;
    if (data[DATA_LOOP] && data[DATA_LOOP] <= STEPS)
        steps = data[DATA_LOOP];
    return steps < heard ? steps : heard;
}

// The hit: the step nearest to it is the ONE, on each track in its own speed.
static int start_count(word_t view)
{
    word_t live = playing_pattern(), sr;
    int t, pulse, size, whole;

    if (!live)
        return 0;
    count.pattern = live;
    count.view = view;
    for (t = 0; t < TRACKS; t++)
        count.length[t] = ring_of(edited(), t);
    whole = master_length(live);
    sr = mask();
    for (t = 0; t < TRACKS; t++)
        count.one[t] = BYTE(TRACK_STEP_AT + t) + (2 * BYTE(TRACK_PULSE_AT + t) >= step_pulses(TRACK_SPEED_AT + t));
    pulse = BYTE(MASTER_PULSE_AT);
    count.master = HALF(MASTER_STEP_AT);
    unmask(sr);
    size = step_pulses(MASTER_SPEED_AT);
    count.last = count.master * size + pulse;
    count.pulses = pulse;
    if (2 * pulse >= size) {
        count.master++;
        count.pulses = pulse - size;
    }
    count.master %= whole;
    for (t = 0; t < TRACKS; t++)
        count.one[t] = count.length[t] ? count.one[t] % count.length[t] : 0;
    count.ticks = count.up = count.shown = 0;
    count.beats = 1;
    count.state = HELD;
    return 1;
}

// Just after a pulse, so none comes before the positions are all moved.
static int room(void)
{
    return (int)(WORD(CLOCK_AT) - WORD(NOW_AT)) >= PULSE_HALF && WORD(CLOCK_AT) == WORD(CLOCK_DONE_AT);
}

// FOUR: every track's ONE becomes its first step, and the positions go along. 0: not now.
static int set_the_one(void)
{
    word_t pattern = edited(), sr;
    int t, whole = master_length(count.pattern);

    for (t = 0; !room(); t++)               // at 100 or 150 BPM every tick may come at the same bad time
        if (t == WAIT_READS)
            return 0;
    if (WORD(RESTART_AT))
        return 0;
    for (t = 0; t < TRACKS; t++)            // stock would write its own position over this one
        if ((signed char)BYTE(TRACK_RESTART_AT + t) >= 0)
            return 0;
    sr = mask();
    HALF(MASTER_NEXT_AT) = (unsigned short)less(HALF(MASTER_NEXT_AT), count.master, whole);
    HALF(MASTER_STEP_AT) = (unsigned short)less(HALF(MASTER_STEP_AT), count.master, whole);
    if (LINKED(roll_repeat_moved))          // with the master: it looks at it on every pulse
        roll_repeat_moved(count.master, count.one);
    unmask(sr);
    for (t = 0; t < TRACKS; t++)
        if (count.one[t])
            turn_track(((fn2_t)PATTERN_TRACK_AT)(pattern, (word_t)t), t, count.one[t], count.length[t], steps_of(pattern, t), 1);
    if (LINKED(efgh_groove_moved))
        efgh_groove_moved(0);
    return 1;
}

static int still_same(void)
{
    int t;

    if (playing_pattern() != count.pattern)
        return 0;
    for (t = 0; t < TRACKS; t++)
        if (ring_of(edited(), t) != count.length[t])
            return 0;
    return 1;
}

// ev_tick, 20 a second.
void rotate_all_tick(char *ctrl)
{
    int now, size, boxes;

    if (count.state == IDLE) {              // let go: the boxes come off the screen
        if (count.shown)
            ctrl[CTRL_REDRAW] = 1;
        count.shown = 0;
        return;
    }
    if (((fn1_t)IS_KEY_HELD_AT)(KEY_DOWN) & 0xff)
        count.up = 0;
    else if (++count.up > 3 && count.state != SET)      // its release went to another window
        count.state = IDLE;
    count.ticks++;
    if (count.state == HELD) {
        // FUNC + NO is taken before the main view sees it, so NO is looked at here.
        if (!still_same() || (((fn1_t)IS_KEY_HELD_AT)(KEY_NO) & 0xff)) {
            count.state = OVER;
        } else {
            size = step_pulses(MASTER_SPEED_AT);
            now = HALF(MASTER_STEP_AT) * size + BYTE(MASTER_PULSE_AT);
            count.pulses += less(now, count.last, master_length(count.pattern) * size);
            count.last = now;
            count.beats = count.pulses < BEAT ? 1 : count.pulses / BEAT + 1;
            if (count.beats >= 4) {
                count.beats = 4;
                if (set_the_one()) {
                    count.state = SET;
                    count.ticks = 0;
                }
            }
        }
    } else if (count.state == SET && count.ticks >= FOUR_TICKS) {
        count.state = count.up ? IDLE : OVER;
        banner(count.view, "FIRST BEAT SET");
    }
    boxes = count.state == SET || (count.state == HELD && (count.ticks >= SHOW_TICKS)) ? count.beats : 0;
    if (boxes != count.shown)
        ctrl[CTRL_REDRAW] = 1;
    count.shown = boxes;
}

static void rect(void *bmp, int x0, int y0, int x1, int y1, int colour)
{
    ((void (*)(void *, int, int, int, int, int))FILLRECT_AT)(bmp, x0, 63 - y1, x1, 63 - y0, colour);
}

static int width(const char *t)
{
    const signed char *widths = *(const signed char *const *)(POPUP_FONT_AT + FONT_WIDTHS);
    int w = -1;

    while (*t)
        w += (widths ? widths[(unsigned char)*t] : *(const int *)POPUP_FONT_AT) + 1, t++;
    return w;
}

// ev_draw: the count, a box a beat, in a frame as stock's messages have.
void rotate_all_draw(char *bmp, void *ctrl)
{
    static const char title[] = "SET THE ONE";
    int i;

    (void)ctrl;
    if (count.state == IDLE || !count.shown || *(int *)(bmp + 4) < 128 || *(int *)(bmp + 8) < 64)
        return;
    rect(bmp, 23, 13, 105, 48, 0);
    rect(bmp, 24, 14, 104, 47, 1);
    rect(bmp, 25, 15, 103, 46, 0);
    ((void (*)(void *, word_t, int, int, int, int, const char *, const char *, ...))TEXT_DRAW_AT)
        (bmp, POPUP_FONT_AT, 64 - width(title) / 2, 63 - 25, 0, 0, title, "%s", title);
    for (i = 0; i < 4; i++) {
        int x = 37 + 15 * i;
        rect(bmp, x, 30, x + 9, 39, 1);
        if (i >= count.shown)
            rect(bmp, x + 1, 31, x + 8, 38, 0);
    }
}

// In place of the main view's key routine. UP, and DOWN while nothing plays, act at once
// and repeat; DOWN while the pattern plays waits for its release or for FOUR.
int rotate_all_key(word_t view, word_t event)
{
    word_t key = *(word_t *)(event + EV_KEY), flags = *(word_t *)(event + EV_FLAGS);
    word_t editor = *(word_t *)(view + VIEW_EDITOR);

    if (count.state != IDLE && key == KEY_DOWN) {
        if (flags & FLAG_DOWN)
            return 1;
        if (count.state == HELD && count.ticks <= TAP_TICKS && still_same()) {
            rotate_all(-1);
            banner(view, "ROTATE ALL TRACKS");
        }
        if (count.state != SET)
            count.state = IDLE;
        return 1;
    }
    if (count.state == HELD && key == KEY_NO && (flags & FLAG_DOWN)) {
        count.state = OVER;
        return 1;
    }
    if ((key == KEY_UP || key == KEY_DOWN) && (flags & FLAG_DOWN) && (flags & FLAG_FUNC)
        && in_grid_rec(editor) && !(((fn1_t)TRIG_HELD_AT)(editor) & 0xff) && !chromatic()) {
        if (count.state != IDLE)
            return 1;
        if (key == KEY_DOWN && !(flags & FLAG_REPEAT) && start_count(view))
            return 1;
        rotate_all(key == KEY_UP ? 1 : -1);
        banner(view, "ROTATE ALL TRACKS");
        return 1;
    }
    return (int)((fn2_t)VIEW_KEY_AT)(view, event);
}
