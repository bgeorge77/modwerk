// SPDX-License-Identifier: GPL-3.0-or-later
// Color Test for the Analog Rytm MKII: COLOR TEST at the end of the GLOBAL menu puts a
// colour on every pad and TRIG key, to judge by eye on the unit. UP and DOWN set how
// bright they look, together. A pad or a TRIG key shows its colour's name on the screen,
// and the red, green and blue sent for it. NO goes back to the menu.
//
// A pad's red, green and blue go to 15 on this OS, a TRIG key's palette entry to 31. The
// same level looks about as bright in every colour: loud ones, teal or white, are sent
// lower than blue. That balance is a first guess, by eye it is to be corrected.
//
// While it is open, what the OS sends to these lights is held back and remembered, so
// they do not flicker while a pattern plays, and are all put right again on the way out.

#include "ar2-1.74.h"

typedef unsigned word_t;
typedef word_t (*fn0_t)(void);
typedef word_t (*fn1_t)(word_t);
typedef void (*palette_t)(int entry, int red, int green, int blue);
typedef void (*light_t)(int light, int entry);
typedef void (*fillrect_t)(void *bmp, int x0, int y0, int x1, int y1, int colour);
typedef void (*text_draw_t)(void *bmp, word_t font, int x, int y, int centred, int a5, const char *width, const char *fmt, ...);

extern void core_additem(void *menu, const void *row);
extern void color_test_label(void);
extern void color_test_send(word_t leds, int light, int on, int hue, int level);

#define PADS 12
#define KEYS 16
#define KEY_FIRST_ENTRY 0x60            // sixteen palette entries of Euclidean pulses' purple, lent to the TRIG keys
#define LEVELS 30
#define LEVEL_AT_FIRST 12
#define FULL 240                        // 15 levels of 16ths

static const struct { unsigned char rgb[3], gain; const char *name; } colours[KEYS] = {
    { { 31, 0, 0 }, 12, "RED" },        // on pad 1 and TRIG 1, and so on
    { { 31, 9, 0 }, 11, "ORANGE" },
    { { 31, 16, 0 }, 10, "AMBER" },
    { { 31, 26, 0 }, 8, "YELLOW" },
    { { 16, 31, 0 }, 8, "LIME" },
    { { 0, 31, 0 }, 9, "GREEN" },
    { { 0, 31, 21 }, 9, "TEAL" },
    { { 0, 28, 31 }, 8, "CYAN" },
    { { 0, 0, 31 }, 16, "BLUE" },
    { { 20, 0, 31 }, 12, "PURPLE" },
    { { 31, 0, 31 }, 10, "MAGENTA" },
    { { 31, 31, 31 }, 8, "WHITE" },
    { { 11, 31, 14 }, 8, "MINT" },      // TRIG 13 to 16 only
    { { 0, 14, 31 }, 11, "SKY" },
    { { 9, 0, 31 }, 14, "VIOLET" },
    { { 31, 7, 14 }, 10, "PINK" },
};

volatile unsigned char color_test_open; // read by the light sites
static signed char level = LEVEL_AT_FIRST, picked;
static word_t pads_before[PADS];        // what the OS last asked for on each pad
static word_t keys_before[KEYS];        // the lent palette entries
static word_t taken[8];                 // keys whose press was taken, a bit each

static int amount(int i, int channel, int most)
{
    int k = level * colours[i].gain;

    if (k > FULL)
        k = FULL;
    return (colours[i].rgb[channel] * k * most + 31 * FULL / 2) / (31 * FULL);
}

static void colour(int entry, int i, int most)
{
    ((palette_t)SET_PALETTE_AT)(entry, amount(i, 0, most), amount(i, 1, most), amount(i, 2, most));
}

static void put_back(int entry, word_t c)
{
    ((palette_t)SET_PALETTE_AT)(entry, (int)(c >> 16 & 255), (int)(c >> 8 & 255), (int)(c & 255));
}

// Sends what is not there yet: the OS drops a repeat.
static void light_up(void)
{
    int i;

    for (i = 0; i < PADS; i++)
        colour(PAD_FIRST_ENTRY + i, i, 15);
    for (i = 0; i < KEYS; i++)
        colour(KEY_FIRST_ENTRY + i, i, 31);
}

// The GLOBAL menu on the view stack, 0 when it is closed.
static word_t menu_view(void)
{
    word_t brain = *(volatile word_t *)BRAIN_AT, views = brain ? *(word_t *)(brain + BRAIN_VIEWS) : 0, node;
    int n;

    if (!views)
        return 0;
    for (node = *(word_t *)(views + MANAGER_LAST), n = 0; node && node != views + MANAGER_LIST && n < 32;
         node = *(word_t *)(node + 4), n++) {
        word_t v = *(word_t *)(node + 8);
        if (v && *(word_t *)v == GLOBAL_VTABLE)
            return v;
    }
    return 0;
}

static void open(void)
{
    int i;

    if (color_test_open || !menu_view())
        return;
    for (i = 0; i < PADS; i++)
        pads_before[i] = ((const word_t *)PALETTE_AT)[PAD_FIRST_ENTRY + i];
    for (i = 0; i < KEYS; i++)
        keys_before[i] = ((const word_t *)PALETTE_AT)[KEY_FIRST_ENTRY + i];
    color_test_open = 1;
    light_up();
    for (i = 0; i < KEYS; i++)
        ((light_t)SEND_LIGHT_AT)(i, KEY_FIRST_ENTRY + i);
    for (i = 0; i < PADS; i++)
        ((light_t)SEND_LIGHT_AT)(KEYS + i, PAD_FIRST_ENTRY + i);
}

static void close(void)
{
    word_t leds = ((fn0_t)LED_MANAGER_AT)();
    int i;

    if (!color_test_open)
        return;
    color_test_open = 0;
    for (i = 0; i < KEYS; i++) {        // the OS kept what each should show
        color_test_send(leds, i, ((const int *)(leds + LED_ON))[i], ((const int *)(leds + LED_HUE))[i],
                        ((const signed char *)(leds + LED_LEVEL))[i]);
        put_back(KEY_FIRST_ENTRY + i, keys_before[i]);
    }
    for (i = 0; i < PADS; i++)
        put_back(PAD_FIRST_ENTRY + i, pads_before[i]);
}

// In stock's place where a pad's colour goes to its palette entry.
void color_test_pad(int entry, int red, int green, int blue)
{
    int t = entry - PAD_FIRST_ENTRY;

    if (color_test_open && t >= 0 && t < PADS)
        pads_before[t] = (word_t)(red << 16 | green << 8 | blue);
    else
        ((palette_t)SET_PALETTE_AT)(entry, red, green, blue);
}

__asm__(
    // Over the start of the routine that sends a light: (leds, light, on, hue, level).
    ".globl color_test_light\n"
    "color_test_light:\n"
    "    tst.b color_test_open\n"
    "    jbeq color_test_send\n"
    "    moveq #15,%d0\n"
    "    cmp.l %sp@(8),%d0\n"
    "    jbcs color_test_send\n"
    "    rts\n"
    ".globl color_test_send\n"
    "color_test_send:\n"
    "    lea %sp@(-12),%sp\n"
    "    moveq #3,%d1\n"
    "    jmp 0x400a0444\n"
    // The row's name: the string to fill is in a0.
    ".globl color_test_label\n"
    "color_test_label:\n"
    "    link %a6,#-4\n"
    "    move.l %a0,%sp@-\n"
    "    pea %a6@(-1)\n"
    "    pea color_test_title\n"
    "    move.l %a0,%sp@-\n"
    "    jsr 0x401bcff0\n"
    "    lea %sp@(12),%sp\n"
    "    move.l %sp@+,%d0\n"
    "    unlk %a6\n"
    "    rts\n"
);

const char color_test_title[] = "COLOR TEST";

// ---------------------------------------------------------------- the menu

static int nothing(void)
{
    return 0;
}

static const void *const row[] = { color_test_label, open, nothing, nothing };

// ev_settings: the row after SYSTEM.
void color_test_settings(void *menu)
{
    core_additem(menu, row);
}

// ev_tick, about 20 Hz.
void color_test_tick(char *ctrl)
{
    static unsigned char was;

    if (color_test_open) {
        if (menu_view())
            light_up();
        else
            close();
    }
    if (was != color_test_open)
        ctrl[0x20] = 1;
    was = color_test_open;
}

// ev_key. FUNC, the transport, GLOBAL and the pads' own sound stay the OS's; every other
// key waits until NO.
int color_test_key(void *brain, char *ev)
{
    word_t key = *(word_t *)(ev + EV_KEY), flags = *(word_t *)(ev + EV_FLAGS), bit = 1u << (key & 31), *mine, view;

    (void)brain;
    if (key > 255)
        return 0;
    mine = &taken[key >> 5];
    if (!(flags & FLAG_DOWN)) {
        int r = (*mine & bit) != 0;
        *mine &= ~bit;
        return r;
    }
    if (!color_test_open)
        return (flags & FLAG_REPEAT) && (*mine & bit);  // NO held on
    if (key == KEY_FUNC || key == KEY_GLOBAL)
        return 0;
    if (key - KEY_PAD < PADS)
        picked = (signed char)(key - KEY_PAD);
    if (!(flags & FLAG_FUNC) && (key - KEY_PAD < PADS || key == KEY_PLAY || key == KEY_STOP))
        return 0;
    if ((flags & FLAG_REPEAT) && !(*mine & bit))        // held since before it was opened
        return 1;
    *mine |= bit;
    if (key < KEYS)
        picked = (signed char)key;
    else if (key == KEY_UP && level < LEVELS)
        level++;
    else if (key == KEY_DOWN && level > 1)
        level--;
    else if (key == KEY_NO)
        close();
    if (color_test_open)
        light_up();
    view = menu_view();
    if (view)
        ((fn1_t)VIEW_REDRAW_AT)(view);
    return 1;
}

int color_test_enc(void *brain, void *ev)
{
    (void)brain;
    (void)ev;
    return color_test_open;
}

// ---------------------------------------------------------------- drawing: y counts down from the top row (0) here

static void rect(void *bmp, int x0, int y0, int x1, int y1, int ink)
{
    ((fillrect_t)FILLRECT_AT)(bmp, x0, 63 - y1, x1, 63 - y0, ink);
}

static void text(void *bmp, word_t f, int x, int y, const char *t)
{
    ((text_draw_t)TEXT_DRAW_AT)(bmp, f, x, 63 - y, 0, 0, t, "%s", t);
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
    if (n > 9)
        *to++ = (char)('0' + n / 10);
    *to++ = (char)('0' + n % 10);
    *to = 0;
    return to;
}

static void values(void *bmp, word_t f, int y, const char *what, int most)
{
    static const char letters[3][3] = { "R ", "G ", "B " };
    char t[16];
    int c;

    number(put(t, what), picked + 1);
    text(bmp, f, 5, y, t);
    for (c = 0; c < 3; c++) {
        number(put(t, letters[c]), amount(picked, c, most));
        text(bmp, f, 47 + 27 * c, y, t);
    }
}

// ev_draw, over the GLOBAL menu.
void color_test_draw(char *bmp, void *ctrl)
{
    word_t f;
    char t[16];
    int i;

    (void)ctrl;
    if (!color_test_open || *(int *)(bmp + 4) < 128 || *(int *)(bmp + 8) < 64)
        return;
    f = ((fn1_t)TEXT_FONT_AT)(TEXT_CTX_AT);
    rect(bmp, 0, 0, 127, 63, 0);
    text(bmp, f, 5, 8, color_test_title);
    number(put(t, "LEVEL "), level);
    text(bmp, f, 88, 8, t);
    rect(bmp, 5, 11, 122, 11, 1);
    text(bmp, f, 5, 24, colours[picked].name);
    if (picked < PADS)
        values(bmp, f, 36, "PAD ", 15);
    values(bmp, f, 45, "TRIG ", 31);
    for (i = 0; i < LEVELS; i++)        // the level, a bar a step
        rect(bmp, 5 + 4 * i, i < level ? 52 : 58, 6 + 4 * i, 59, 1);
}
