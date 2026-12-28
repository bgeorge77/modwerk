// SPDX-License-Identifier: GPL-3.0-or-later
// Test Page for the Analog Rytm MKII, OS 1.74: pages behind the SONG MODE key where values of
// another module are turned while it is played, and the load of the audio interrupt is read.
// For test versions only. The other module brings test_page_title and test_page_rows; the
// values are its own variables and nothing is saved.
#include <stdint.h>
#include "analog-rytm-mk2/load.h"

#define U8(at) (*(volatile unsigned char *)(at))
#define U32(at) (*(volatile unsigned *)(at))
#define S8(at) (*(volatile signed char *)(at))

#define EV_KEY 12
#define EV_FLAGS 16
#define ENC_KNOB 12
#define ENC_COUNT 16
#define DOWN 1
#define FUNC 2
#define REPEAT 8
#define KEY_NO 0x45
#define KEY_UP 0x42
#define KEY_DOWN 0x43
#define KEY_PLAY 0x51
#define KEY_SONG 0x81
#define KEY_PAGE 0x84
#define LED_SONG 30
#define KNOBS 8
#define COUNTS 6                    // of a knob, a value
#define CTRL_REDRAW 0x20
#define SECOND 20                   // ev_tick's in one

#define IS_KEY_HELD ((unsigned (*)(int))0x40081c28)
#define LED ((void (*)(int, int))0x40095fc0)
#define LED_ORDER_AT 0x42fb6e88     // the entry a light shows: see led_shown in roll-repeat
#define LED_ENTRIES_AT 0x42fb6f49
#define LED_NEXT_ORDER_AT 0x401d8960
#define OPEN_COLOUR 0x4a            // a cyan of stock's palette
#define FILLRECT ((void (*)(void *, int, int, int, int, int))0x40070726)
#define TEXT_DRAW ((void (*)(void *, unsigned, int, int, int, int, int, const char *, ...))0x4007154c)
#define FONT 0x40277fb8             // the parameter pages'
#define FONT_WIDTHS 8

#define BRAIN_VIEWS 32
#define MANAGER_TOP 24
#define NODE_VIEW 8

struct test_row {
    const char *label;
    int *value;
    int first, last;
    const char *const *names;
    int unit;
};
extern const char test_page_title[];
extern const struct test_row test_page_rows[];

static unsigned views;
static unsigned char is_open, page, used, dirty, song_down, no_mine, play_mine, kept;
static int starting[KNOBS], before[KNOBS];     // at power-on, and before FUNC + PLAY
static signed char knob_turned = -1;
static int turned;

static volatile unsigned sum, blocks, high;     // of the load, 256 = all of it
static unsigned average;

void test_page_block(void)
{
    unsigned load = core_audio_load;
    sum += load;
    blocks++;
    if (load > high)
        high = load;
}

static int rows(void)
{
    int n = 0;
    while (n < KNOBS && test_page_rows[n].label)
        n++;
    return n;
}

static int led_shown(int led)
{
    int order = U8(LED_ORDER_AT + led), entry;
    for (entry = 0; entry < 4; entry++)
        if (U8(LED_NEXT_ORDER_AT + 16 * order + 4 * entry + 3) == order)
            return S8(LED_ENTRIES_AT + 4 * led + entry);
    return 0;
}

// A parameter page is on top, alone or in MUTE, CHRO, SCNE or PERF mode, or stock's PAGE screen
// over it: elsewhere the page is not drawn and takes no key.
static int in_sight(void)
{
    unsigned node = views ? U32(views + MANAGER_TOP) : 0, view = node ? U32(node + NODE_VIEW) : 0, top;
    if (!is_open || !view)
        return 0;
    if (IS_KEY_HELD(KEY_PAGE))
        return 1;
    top = U32(view);
    return top == 0x4023502c || top == 0x401e2bbc || top == 0x401e1394 || top == 0x401e305c || top == 0x401e26c4;
}

static void count_anew(void)
{
    sum = blocks = high = 0;
    average = 0;
    dirty = 1;
}

static void show(int on)
{
    is_open = on;
    count_anew();
    LED(LED_SONG, on ? OPEN_COLOUR : 0);
}

// Back to the starting values; again: undo.
static void reset(void)
{
    int i, n = rows(), changed = 0;
    if (page) {
        count_anew();
        return;
    }
    for (i = 0; i < n; i++)
        changed |= *test_page_rows[i].value != starting[i];
    for (i = 0; i < n; i++) {
        if (changed)
            before[i] = *test_page_rows[i].value;
        if (changed || kept)
            *test_page_rows[i].value = changed ? starting[i] : before[i];
    }
    kept |= changed;
    dirty = 1;
}

int test_page_key(void *brain, void *event)
{
    int key = *(int *)((char *)event + EV_KEY), flags = *(int *)((char *)event + EV_FLAGS);
    int press = (flags & (DOWN | REPEAT)) == DOWN;
    views = U32((unsigned)brain + BRAIN_VIEWS);
    if (key == KEY_SONG) {
        if (press) {
            // FUNC + it is stock's Edit Song. SONG mode on (red) at power-up: stock turns it off.
            if ((flags & FUNC) || (!is_open && led_shown(LED_SONG) > 0))
                return 0;
            song_down = 1;
            used = !is_open;
            if (!is_open)
                show(1);
            return 1;
        }
        if (!song_down)
            return 0;
        if (!(flags & DOWN)) {
            song_down = 0;
            if (!used)
                show(0);
        }
        return 1;
    }
    if ((key == KEY_UP || key == KEY_DOWN) && song_down) {
        if (press) {
            page = !page;
            used = dirty = 1;
        }
        return 1;
    }
    if (key == KEY_NO || key == KEY_PLAY) {
        unsigned char *mine = key == KEY_NO ? &no_mine : &play_mine;
        if (!press) {
            int was = *mine;
            if (!(flags & DOWN))
                *mine = 0;
            return was;
        }
        if (!in_sight() || IS_KEY_HELD(KEY_PAGE) || !(flags & FUNC) != (key == KEY_NO))
            return 0;
        *mine = 1;
        if (key == KEY_NO)
            show(0);
        else
            reset();
        return 1;
    }
    return 0;
}

int test_page_turn(void *brain, void *event)
{
    int knob = *(int *)((char *)event + ENC_KNOB), steps, now;
    const struct test_row *r;
    (void)brain;
    if (knob < 0 || knob >= KNOBS || !in_sight())
        return 0;
    if (page || knob >= rows())
        return 1;
    if (knob != knob_turned)
        turned = 0;
    knob_turned = knob;
    turned += *(int *)((char *)event + ENC_COUNT);
    steps = turned / COUNTS;
    turned -= steps * COUNTS;
    r = &test_page_rows[knob];
    now = *r->value + steps;
    now = now < r->first ? r->first : now > r->last ? r->last : now;
    if (now != *r->value) {
        *r->value = now;
        dirty = 1;
    }
    return 1;
}

void test_page_tick(void *ctrl)
{
    static unsigned char begun, ticks;
    int i;
    if (!begun)
        for (begun = 1, i = rows(); i--;)
            starting[i] = *test_page_rows[i].value;
    if (++ticks >= SECOND) {
        ticks = 0;
        average = blocks ? sum / blocks : 0;
        sum = blocks = 0;
        dirty |= is_open && page;
    }
    if (dirty)
        ((char *)ctrl)[CTRL_REDRAW] = 1;
    dirty = 0;
}

static int wide(const char *c)
{
    const signed char *widths = *(const signed char *const *)(FONT + FONT_WIDTHS);
    int w = -1;
    for (; *c; c++)
        w += (*c == ' ' ? 3 : widths[(unsigned char)*c]) + 1;
    return w;
}

// Rows count from the top.
static void text(void *bmp, int left, int row, const char *c)
{
    TEXT_DRAW(bmp, FONT, left, 63 - row - 4, 0, 0, wide(c) + 9, "%s", c);
}

static void invert(void *bmp, int x0, int y0, int x1, int y1)
{
    unsigned *data = *(unsigned **)((char *)bmp + 16);
    int x, y, stride = *(int *)((char *)bmp + 12);
    for (x = x0; x <= x1; x++)
        for (y = 63 - y1; y <= 63 - y0; y++)
            data[x * stride + (y >> 5)] ^= 0x80000000u >> (y & 31);
}

static void rect(void *bmp, int x0, int y0, int x1, int y1, int ink)
{
    FILLRECT(bmp, x0, 63 - y1, x1, 63 - y0, ink);
}

static const char *number(char *end, int n)
{
    *--end = 0;
    do {
        *--end = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    return end;
}

static void cell(void *bmp, int i, const char *value, const char *label, int changed)
{
    int x = 16 + 32 * (i & 3), row = i < 4 ? 17 : 39, w, y;
    if (!label) {                   // a knob with nothing on it
        for (y = 0; y < 13; y++)
            for (w = 0; w < 11; w++)
                if (!((w + y) & 1))
                    rect(bmp, x - 5 + w, row - 5 + y, x - 5 + w, row - 5 + y, 1);
        return;
    }
    w = wide(value);
    text(bmp, x - w / 2, row, value);
    if (changed)
        invert(bmp, x - w / 2 - 2, row - 2, x - w / 2 + w + 1, row + 6);
    text(bmp, x - wide(label) / 2, row + 10, label);
}

void test_page_draw(void *bmp, void *ctrl)
{
    char at[8];
    int i, n = rows();
    (void)ctrl;
    if (*(int *)((char *)bmp + 4) < 128 || *(int *)((char *)bmp + 8) < 64 || !in_sight())
        return;
    rect(bmp, 0, 9, 127, 54, 0);
    rect(bmp, 0, 0, 69, 8, 0);
    text(bmp, 2, 2, test_page_title);
    text(bmp, 2 + wide(test_page_title) + 5, 2, page ? "CPU" : "SPEED");
    text(bmp, 68 - wide(page ? "2/2" : "1/2"), 2, page ? "2/2" : "1/2");
    invert(bmp, 0, 0, 69, 8);
    for (i = 0; i < KNOBS; i++) {
        if (page) {
            unsigned load = i ? high : average;
            cell(bmp, i, number(at + 8, (load * 100 + 128) / 256), i == 0 ? "AVG" : i == 1 ? "HIGH" : 0, 0);
        } else if (i < n) {
            const struct test_row *r = &test_page_rows[i];
            cell(bmp, i, r->names ? r->names[*r->value] : number(at + 8, *r->value * r->unit), r->label,
                 *r->value != starting[i]);
        } else {
            cell(bmp, i, "", 0, 0);
        }
    }
}
