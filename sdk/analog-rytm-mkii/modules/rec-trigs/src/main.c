// SPDX-License-Identifier: GPL-3.0-or-later
// Rec Trigs for the Analog Rytm MKII: a machine whose trigs start the sampler.
//
// A track on the REC machine (hidden machine slot 43) makes no sound. Each trig that would have played starts a
// new recording in stock's own recorder, from the source SRC, LEN sixteenth notes long. An empty project sample
// slot, SLOT, points at the recorder's memory, so any other track plays the recording as it plays a sample, also
// while it is still being made. Nothing is normalized or saved.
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
static volatile int32_t made;                 // the take in memory is a rec trig's
static volatile int32_t hold;                 // the SAMPLING page is up: no new take
static volatile int32_t length = REC_MAX;     // the newest take's length in frames
static int32_t source, track;
static volatile uint8_t slot_of[TRACKS];      // the slot each track's REC points at the take, 0 for none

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

static void set_length(int32_t n)
{
    int t, s;
    length = n;
    for (t = 0; t < TRACKS; t++) {
        s = slot_of[t];
        if (s && SAMPLES[s].data == REC_HIGH)
            SAMPLES[s].frames = n;
    }
}

static void begin(int32_t t)
{
    int32_t state = REC_STATE;
    // A take made by hand, running, being normalized or not saved yet, is the player's: stock's key leaves
    // it alone too.
    if (hold || state == ARMED || state == NORMALIZING || (state == RECORDING && !ours) || (state == DONE && !made))
        return;
    source = held(played(t, SRC) >> 8, 0, SOURCES - 1);
    set_length(frames_of(held(played(t, LEN) >> 8, 0, 127) + 1));
    track = t;
    REC_FRAMES = 0;
    REC_LIMIT = 0;
    REC_STATE = RECORDING;
    ours = made = 1;
}

// In front of stock's recorder block (0x4013f738), with its arguments.
void rec_trigs_block(const int32_t *in, const int32_t *usb)
{
    int32_t t = rec_trigs_pending, setting, end;
    if (t) {
        rec_trigs_pending = 0;
        begin(t - 1);
    }
    if (ours && REC_STATE != RECORDING)       // stopped or cancelled by hand
        ours = 0;
    if (!ours) {
        if (made && REC_STATE == RECORDING)   // a take by hand has the memory now
            made = 0;
        rec_trigs_stock(in, usb);
        return;
    }
    // Stock would normalize a take that fills the memory, so the last block is written a frame short of it.
    end = length < REC_MAX ? length : REC_MAX - 1;
    if (REC_FRAMES + 32 >= REC_MAX) {
        REC_FRAMES = end;
    } else {
        setting = REC_SOURCE;                 // the SAMPLING page's SRC is the player's: lent for this call
        REC_SOURCE = source;
        rec_trigs_stock(in, usb);
        REC_SOURCE = setting;
    }
    PAD_LIGHT[track] = LIGHT;
    if (REC_FRAMES >= end) {
        REC_FRAMES = end;
        if (hold)
            REC_FINISH();                     // the SAMPLING page is up: as a take by hand, or the page never sees it end
        else
            REC_STATE = DONE;
        ours = 0;
    }
}

// ---- the UI's tick, about 20 times a second ----

static volatile uint8_t *sound_of(int t)
{
    const volatile uint8_t *b = KIT_INDEX_BYTES;
    uint32_t k = (uint32_t)b[0] << 24 | (uint32_t)b[1] << 16 | (uint32_t)b[2] << 8 | b[3];
    return k < 128 ? (volatile uint8_t *)(LIVE_KITS + LIVE_KIT_SIZE * k + KIT_TEMPO_FIRST + SOUND_SIZE * t) : 0;
}

static int kit_index(void)
{
    return KIT_INDEX_BYTES[3];
}

static int value_of(const volatile uint8_t *s, int index)
{
    return *(const volatile int16_t *)(s + SOUND_VALUES + 2 * index) >> 8;
}

static void point(int slot)
{
    volatile struct sample *e = &SAMPLES[slot];
    if (e->data != EMPTY_DATA)
        return;                               // ours already, or a sample of the project's: never hidden
    e->rate = RATE;
    e->ratio = RATIO_ONE;
    e->data = REC_HIGH;                       // the length last: the entry is good at every moment
    e->frames = length;
}

static void release(int slot)
{
    volatile struct sample *e = &SAMPLES[slot];
    if (e->data != REC_HIGH)
        return;
    e->frames = EMPTY_FRAMES;
    e->data = EMPTY_DATA;
    e->rate = 0;
    e->ratio = RATIO_ONE;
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

// Memory after power-on holds anything: silence it before a track can play it, ahead of a take that has begun.
#define CHUNK 65536
static int32_t cleared;

static void clear(void)
{
    volatile uint32_t *p;
    int32_t n, from;
    if (cleared >= REC_MAX)
        return;
    if (REC_STATE != IDLE) {
        from = (REC_FRAMES + 8192) & ~1;
        if (cleared < from)
            cleared = from;
        if (cleared >= REC_MAX)
            return;
    }
    n = REC_MAX - cleared < CHUNK ? REC_MAX - cleared : CHUNK;
    p = (volatile uint32_t *)(REC_HIGH + 2 * cleared);
    cleared += n;
    for (; n > 0; n -= 2)
        *p++ = 0;
}

static int last_kit = -1;

void rec_trigs_tick(void *ctrl)
{
    int t, u, kit = kit_index();
    (void)ctrl;
    clear();
    // With the SAMPLING page up no new take begins: the running one ends and waits there to be trimmed and saved.
    hold = sampling_page();
    for (t = 0; t < TRACKS; t++) {
        const volatile uint8_t *s = sound_of(t);
        int old = slot_of[t], now = 0;
        if (s && s[SOUND_MACHINE] == MACHINE)
            now = held(value_of(s, SLOT), 1, 127);
        if (now != old) {
            slot_of[t] = (uint8_t)now;
            // SLOT turned: the slot it leaves is empty again. After a kit change it stays, so a loop plays on.
            if (old && kit == last_kit) {
                for (u = 0; u < TRACKS && slot_of[u] != old; u++)
                    ;
                if (u == TRACKS)
                    release(old);
            }
        }
        if (now)
            point(now);
    }
    last_kit = kit;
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
    n = x->id == ID_LEN ? held(v, 0, 127) + 1 : held(v, 1, 127);
    v = n;
    if (n >= 100)
        *b++ = (char)('0' + n / 100);
    if (n >= 10)
        *b++ = (char)('0' + n / 10 % 10);
    *b++ = (char)('0' + n % 10);
    if (x->id == ID_SLOT && SAMPLES[v].data != REC_HIGH && SAMPLES[v].data != EMPTY_DATA)
        *b++ = '!';                           // a sample of the project's is there: nothing is recorded into it
    *b = 0;
    return CORE_TEXT_DONE;
}

const struct core_param rec_trigs_params = { ID_SRC, ID_SLOT, 0, 0, rec_trigs_text };
