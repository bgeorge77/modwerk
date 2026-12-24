// SPDX-License-Identifier: GPL-3.0-or-later
// Rec Trigs for the Analog Rytm MKII: a machine whose trigs start the sampler.
//
// A track on the REC machine (hidden machine slot 43) makes no sound. Each trig that would have played starts a
// new recording in stock's own recorder, from the source SRC, LEN sixteenth notes long. An empty project sample
// slot, SLOT, points at the recorder's memory, so any other track plays the recording as it plays a sample, also
// while it is still being made. Each slot recorded to keeps its own take. Nothing is normalized or saved.
//
// Two places run in the audio interrupt: rec_trigs_gate (hooks.s) at the end of each track's part of the block,
// and rec_trigs_block in front of stock's recorder, later in the same block. The slots, and the silence the
// memory starts with, are looked after in the UI's tick.

#include <stdint.h>

#include "analog-rytm-mk2/machines.h"
#include "analog-rytm-mk2/pages.h"
#include "ar2-1.74.h"

#define MACHINE 43
enum { SRC = 9, LEN = 10, SLOT = 11 };       // sound indices
#define ID_SRC 403
#define ID_LEN 404
#define ID_SLOT 405
#define SRC_MAIN 11
#define LIGHT 0x10000000

const struct core_machine rec_trigs_machine = {
    MACHINE, CORE_ENGINE_DISABLE, -1, 0xff, 0, "REC", "REC",
    {
        { "Record Source", "SRC", 0, SOURCES - 1, SRC_MAIN, 0 },
        { "Record Length", "LEN", 0, 127, 15, 0 },
        { "Sample Slot", "SLOT", 1, 127, 127, 0 },
    },
};

void rec_trigs_stock(const int32_t *in, const int32_t *usb);

volatile int32_t rec_trigs_pending;           // the track that fired in this block, plus 1
static volatile int32_t ours;                 // a rec trig's take is running
static volatile int32_t made;                 // the takes in memory are rec trigs'
static volatile int32_t hold;                 // the SAMPLING page is up: no new take
static volatile int32_t cleared;              // frames of the memory silenced since power-on
static int32_t source, track;

// The recorder's memory holds a take for each slot, side by side. A slot keeps its place while its takes fit
// there, so a loop that is not recorded again stays as it is. When there is no room, the slot recorded longest
// ago gives up its place. Written in the audio interrupt.
#define TAKES 8
#define BLOCK 32
struct take {
    int32_t slot;                             // 0: not in use
    int32_t start, size;                      // its place, whole blocks
    int32_t length;                           // the frames that play
    uint32_t age;
};
static struct take takes[TAKES];
static struct take *now;                      // the running take's
static uint32_t ages;

// LEN sixteenths at the tempo, never past the memory. TEMPO is BPM x 120: a sixteenth is 86,400,000 / TEMPO.
static int32_t frames_of(int32_t steps)
{
    int32_t t = TEMPO, whole, n;
    if (t < 1200)
        t = 1200;
    whole = 86400000 / t;
    n = steps * whole + steps * (86400000 - whole * t) / t;
    return n < REC_MAX ? n : REC_MAX;
}

static int32_t held(int32_t v, int32_t low, int32_t high)
{
    return v < low ? low : v > high ? high : v;
}

// A knob's value as played: its lock, or the kit's value, and the LFO.
static int32_t played(int32_t t, int32_t index)
{
    return ((SMOOTHED(t, index) + 0x8000) >> 16) + MODULATION(t, index);
}

static int in_memory(uint32_t data)
{
    return data - REC_HIGH < 2 * REC_MAX;
}

// The slot plays the take, unless it holds a sample of the project's: that is never hidden.
static void point(const struct take *k)
{
    volatile struct sample *e = &SAMPLES[k->slot];
    if (e->data != EMPTY_DATA && !in_memory(e->data))
        return;
    e->rate = RATE;
    e->ratio = RATIO_ONE;
    e->data = REC_HIGH + 2 * k->start;
    e->frames = k->length;
}

static void drop(struct take *k)
{
    volatile struct sample *e = &SAMPLES[k->slot];
    if (in_memory(e->data)) {
        e->frames = EMPTY_FRAMES;
        e->data = EMPTY_DATA;
        e->rate = 0;
        e->ratio = RATIO_ONE;
    }
    k->slot = 0;
}

static int free_at(int32_t start, int32_t size)
{
    int i;
    if (start + size > REC_MAX)
        return 0;
    for (i = 0; i < TAKES; i++)
        if (takes[i].slot && start < takes[i].start + takes[i].size && takes[i].start < start + size)
            return 0;
    return 1;
}

static struct take *place(int32_t slot, int32_t length)
{
    int32_t size = (length + BLOCK - 1) & ~(BLOCK - 1), start;
    struct take *k, *old;
    int i, room;
    for (i = 0; i < TAKES; i++)
        if (takes[i].slot == slot) {
            if (takes[i].size >= size)
                return &takes[i];
            takes[i].slot = 0;                // it moves: its entry follows in point()
            break;
        }
    for (;;) {
        k = old = 0;
        start = REC_MAX;
        room = free_at(0, size);
        if (room)
            start = 0;
        for (i = 0; i < TAKES; i++) {
            if (!takes[i].slot) {
                k = &takes[i];
                continue;
            }
            if (!old || (int32_t)(takes[i].age - old->age) < 0)
                old = &takes[i];
            if (takes[i].start + takes[i].size < start && free_at(takes[i].start + takes[i].size, size)) {
                start = takes[i].start + takes[i].size;
                room = 1;
            }
        }
        if (k && room)
            break;
        if (!old)
            return 0;
        drop(old);
    }
    k->slot = slot;
    k->start = start;
    k->size = size;
    return k;
}

// ---- no click where a take is cut ----
// A take starts and ends in the middle of the sound. What it starts or ends on is taken off, fading out over
// FADE frames, so it meets silence without a step and a drum on the first step keeps its attack.
#define FADE 256
static int32_t head_value, tail_value, tail_at, tail_end;

static int32_t frame(int32_t at)
{
    return ((volatile int16_t *)REC_HIGH)[at] * 256 + ((volatile uint8_t *)REC_LOW)[at];
}

static void take_off(int32_t at, int32_t value, int32_t k)
{
    int32_t v = frame(at) - ((((value >> 8) * k) * k) >> 8);
    if (v > 0x7fffff)
        v = 0x7fffff;
    if (v < -0x800000)
        v = -0x800000;
    ((volatile int16_t *)REC_HIGH)[at] = (int16_t)(v >> 8);
    ((volatile uint8_t *)REC_LOW)[at] = (uint8_t)v;
}

static void head(int32_t at)                  // the block just written, from its place in the take
{
    int32_t i;
    if (at >= FADE)
        return;
    if (at == 0)
        head_value = frame(now->start);
    for (i = at; i < at + BLOCK; i++)
        take_off(now->start + i, head_value, FADE - i);
}

static void tail(void)                        // a block's worth a call
{
    int32_t n;
    for (n = 0; n < BLOCK && tail_at < tail_end; n++, tail_at++)
        take_off(tail_at, tail_value, FADE + 1 - (tail_end - tail_at));
}

static void ended(struct take *k)
{
    if (k->length < 2 * FADE)
        return;
    tail_end = k->start + k->length;
    tail_at = tail_end - FADE;
    tail_value = frame(tail_end - 1);
}

static void begin(int32_t t)
{
    int32_t state = REC_STATE, slot, length, done;
    struct take *last = ours ? now : 0;
    // A take made by hand, running, being normalized or not saved yet, is the player's: stock's key leaves
    // it alone too.
    if (hold || cleared < REC_MAX || state == ARMED || state == NORMALIZING || (state == RECORDING && !ours)
        || (state == DONE && !made))
        return;
    source = held(played(t, SRC) >> 8, 0, SOURCES - 1);
    slot = held(played(t, SLOT) >> 8, 1, 127);
    length = frames_of(held(played(t, LEN) >> 8, 0, 127) + 1);
    if (last && last->slot != slot) {         // another slot's take was running: it ends here
        done = REC_FRAMES - last->start;
        if (done > 0 && done < last->length) {
            last->length = done;
            point(last);
            ended(last);
        }
    }
    ours = 0;
    now = place(slot, length);
    if (!now)
        return;
    now->length = length;
    now->age = ++ages;
    point(now);
    track = t;
    REC_FRAMES = now->start;
    REC_LIMIT = 0;
    REC_STATE = RECORDING;
    ours = made = 1;
}

// In front of stock's recorder block (0x4013f738), with its arguments.
void rec_trigs_block(const int32_t *in, const int32_t *usb)
{
    int32_t t = rec_trigs_pending, setting, end, at, i;
    if (t) {
        rec_trigs_pending = 0;
        begin(t - 1);
    }
    if (ours && REC_STATE != RECORDING)       // stopped or cancelled by hand
        ours = 0;
    if (tail_at < tail_end) {
        if (made && REC_STATE != NORMALIZING)
            tail();
        else
            tail_at = tail_end;
    }
    if (!ours) {
        if (made && REC_STATE == RECORDING)   // a take by hand has the memory now
            made = 0;
        rec_trigs_stock(in, usb);
        return;
    }
    end = now->start + now->length;
    at = REC_FRAMES;
    // Stock would normalize a take that fills the memory, so its last block is left out.
    if (at + BLOCK >= REC_MAX) {
        end = at;
        now->length = at - now->start;
        point(now);
    } else {
        setting = REC_SOURCE;                 // the SAMPLING page's SRC is the player's: lent for this call
        REC_SOURCE = source;
        rec_trigs_stock(in, usb);
        REC_SOURCE = setting;
        head(at - now->start);
    }
    PAD_LIGHT[track] = LIGHT;
    if (REC_FRAMES >= end) {
        ours = 0;
        for (i = 0; i < TAKES; i++)           // the SAMPLING page shows every take, one after the other
            if (takes[i].slot && takes[i].start + takes[i].length > end)
                end = takes[i].start + takes[i].length;
        REC_FRAMES = end;
        if (hold) {
            REC_FINISH();                     // the SAMPLING page is up: as a take by hand, or the page never sees it end
        } else {
            REC_STATE = DONE;
            ended(now);
        }
    }
}

// ---- the UI's tick, about 20 times a second ----

static volatile uint8_t *sound_of(int t)
{
    const volatile uint8_t *b = KIT_INDEX_BYTES;
    uint32_t k = (uint32_t)b[0] << 24 | (uint32_t)b[1] << 16 | (uint32_t)b[2] << 8 | b[3];
    return k < 128 ? (volatile uint8_t *)(LIVE_KITS + LIVE_KIT_SIZE * k + KIT_TEMPO_FIRST + SOUND_SIZE * t) : 0;
}

static int sampling_page(void)
{
    uint32_t brain = BRAIN, views = brain ? *(volatile uint32_t *)(brain + 32) : 0, node;
    int n;
    if (!views)
        return 0;
    node = *(volatile uint32_t *)(views + 24);
    for (n = 0; n < 16 && node && node != views + 20; n++) {
        uint32_t view = *(volatile uint32_t *)(node + 8);
        if (view && *(volatile uint32_t *)view == SAMPLER_VIEW)
            return 1;
        node = *(volatile uint32_t *)(node + 4);
    }
    return 0;
}

// Memory after power-on holds anything: silence it before a rec trig may point a slot at it.
#define CHUNK 65536

static void clear(void)
{
    volatile uint32_t *p = (volatile uint32_t *)(REC_HIGH + 2 * cleared);
    int32_t n = REC_MAX - cleared;
    if (REC_STATE != IDLE)                    // a take by hand came first: it is recorded over what is there
        cleared = REC_MAX;
    if (cleared >= REC_MAX)
        return;
    n = n < CHUNK ? n : CHUNK;
    cleared += n;
    for (; n > 0; n -= 2)
        *p++ = 0;
}

void rec_trigs_tick(void *ctrl)
{
    int i, sr;
    (void)ctrl;
    clear();
    // With the SAMPLING page up no new take begins: the running one ends and waits there to be trimmed and saved.
    hold = sampling_page();
    for (i = 0; i < TAKES; i++) {
        __asm__ volatile("move.w %%sr,%0\n\tmove.w #0x2700,%%sr" : "=d"(sr));
        if (takes[i].slot) {
            uint32_t data = SAMPLES[takes[i].slot].data;
            if (data == EMPTY_DATA)
                point(&takes[i]);             // a project load emptied the table
            else if (!in_memory(data) && !(ours && now == &takes[i]))
                takes[i].slot = 0;            // the slot got a sample
        }
        __asm__ volatile("move.w %0,%%sr" : : "d"(sr));
    }
}

// ---- the knobs' texts ----

static int is_rec(void)
{
    int t = TRACK_INDEX_OF(PROJECT_SINGLETON() + PROJECT_TRACKSEL);
    const volatile uint8_t *s = (unsigned)t < TRACKS ? sound_of(t) : 0;
    return s && s[SOUND_MACHINE] == MACHINE;
}

int rec_trigs_text(struct core_text *x)
{
    int v = x->value >> 8, n;
    char *b = x->buf;
    if (!is_rec())
        return CORE_TEXT_PASS;
    if (x->id == ID_SRC) {
        const char *s = SOURCE_NAMES[held(v, 0, SOURCES - 1)];
        while ((*b++ = *s++) != 0)
            ;
        return CORE_TEXT_DONE;
    }
    if (x->id == ID_SLOT && !made && REC_STATE != IDLE) {
        for (n = 0; n < 5; n++)               // a take made by hand is not saved or discarded yet
            b[n] = "WAIT"[n];
        return CORE_TEXT_DONE;
    }
    n = x->id == ID_LEN ? held(v, 0, 127) + 1 : held(v, 1, 127);
    v = n;
    if (n >= 100)
        *b++ = (char)('0' + n / 100);
    if (n >= 10)
        *b++ = (char)('0' + n / 10 % 10);
    *b++ = (char)('0' + n % 10);
    if (x->id == ID_SLOT && !in_memory(SAMPLES[v].data) && SAMPLES[v].data != EMPTY_DATA)
        *b++ = '!';                           // a sample of the project's is there: nothing is recorded into it
    *b = 0;
    return CORE_TEXT_DONE;
}

const struct core_param rec_trigs_params = { ID_SRC, ID_SLOT, 0, 0, rec_trigs_text };
