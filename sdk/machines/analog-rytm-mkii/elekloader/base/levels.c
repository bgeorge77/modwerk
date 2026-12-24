// SPDX-License-Identifier: GPL-2.0-or-later
// Modwerk's Analog Rytm MKII base: the LEVELS page, behind AMP on a sound track, in every variant.
//
// One page with the track's volume controls in signal order, each the stock parameter itself, so stock draws,
// stores, locks and sends it and it stays in step with its home page:
//   A SRC  the machine's LEV (knob H of its SRC page; none for a machine without one)
//   B SMP  the sample's LEV          C OVR  overdrive          D AMP  the amp's VOL
//   E PAN  pan                       F SND  the send bus's send (send-bus variant, an effect installed; else none)
//   G DEL  delay send                H REV  reverb send
// Stock labels a parameter by its id, so A, B and D would read LEV, LEV and VOL as on their home pages. After stock
// drew the page, the label under each is drawn again with this page's word, only where the label on screen is stock's
// own for that parameter, pixel for pixel: a value shown while the knob turns, a popup or a menu over it stays as it is.
//
// Firmware routines and data are reached at fixed addresses given for each OS release by base.json's cflags.

typedef unsigned long word_t;
// The firmware returns a pointer in d0, where this compiler may read a0: its routines are declared to return a
// word, and the result cast.
typedef word_t (*get0_t)(void);
typedef int (*track_index_of_t)(void *selection);
typedef word_t (*kit_track_sound_t)(void *kit, int track);
typedef int (*sound_machine_t)(void *sound);
typedef word_t (*machine_page_t)(int machine);
typedef word_t (*text_font_t)(void *ctx);
typedef int (*text_width_t)(void *ctx, const char *const *text, int count);
typedef void (*text_plain_t)(void *bmp, void *font, int x, int y, int colour, const char *text);

#define PROJECT_SINGLETON ((get0_t)LV_PROJECT_SINGLETON_AT)
#define TRACK_INDEX_OF ((track_index_of_t)LV_TRACK_INDEX_OF_AT)
#define KIT_TRACK_SOUND ((kit_track_sound_t)LV_KIT_TRACK_SOUND_AT)
#define SOUND_MACHINE ((sound_machine_t)LV_SOUND_MACHINE_AT)       // a track sound's machine, -1 for none
#define MACHINE_PAGE ((machine_page_t)LV_MACHINE_PAGE_AT)         // a machine's SRC page: a word, then the ids of A-H
#define TEXT_FONT ((text_font_t)LV_TEXT_FONT_AT)
#define TEXT_WIDTH ((text_width_t)LV_TEXT_WIDTH_AT)               // a text's width in the page font (its second argument: where the text's pointer is)
#define TEXT_PLAIN ((text_plain_t)LV_TEXT_PLAIN_AT)               // a text, its left column and bottom row given
#define TEXT_CTX ((void *)LV_TEXT_CTX_AT)
#define PARAM_TABLE LV_PARAM_TABLE_AT                               // stock's parameter rows
#define PARAM_ROW 52               // bytes a row
#define PARAM_INDEX 1              // a row's words: the sound word it sets
#define PARAM_SHORT 12             // the label a page draws under its knob
#define PARAM_IDS 469
#define LEV_INDEX 9                // the sound word every machine's LEV sets
#define MACHINE_KNOB_H 8           // a machine page's words: knob H

#define PROJECT_KIT 352            // project + 352: the active kit
#define PROJECT_TRACKSEL 48        // project + 48: the track selection
#define SOUND_TRACKS 12
#define PAGE_LEVELS 18
#define VIEW_AMP 3                 // core-ar2's CORE_VIEW_AMP, a sound track's
#define VIEW_PAGES 124             // a view: its page list (core's copy)
#define VIEW_SEL 140               // and the selected index in it
#define WIN_COVERED 23             // a window: 1 while a full-screen menu (KIT ...) covers it, and drawAll skips it

#define ID_SMP_LEV 46
#define ID_OVR 59
#define ID_DEL 60
#define ID_REV 61
#define ID_PAN 62
#define ID_AMP_VOL 63
#define KNOB_SRC 0
#define KNOB_SMP 1
#define KNOB_AMP 3
#define KNOB_SND 5

struct core_page { int page; const char *name; int ids[8]; };
struct core_page_fn { int page; const struct core_page *(*info)(int page); };
struct core_view_page { int view; int page; int (*shown)(void *view); };

// The send bus (sendbus.c) sets this where it is built: the id of its send while an effect is installed, else 0.
// With none stock draws its box for a knob without a parameter there.
int (*mw_levels_send)(void);
// The AMP view, as core last gave it when the page key stepped onto this page.
char *mw_levels_view;

static struct core_page levels = { PAGE_LEVELS, "GAIN STAGES", { 0, ID_SMP_LEV, ID_OVR, ID_AMP_VOL, ID_PAN, 0, ID_DEL, ID_REV } };

// The selected track's machine's LEV: knob H of the machine's SRC page, taken only if that parameter sets the
// sound's LEV word (a machine with something else there, or nothing, has no SRC here).
static int source_level(void)
{
    char *project = (char *)PROJECT_SINGLETON();
    int track = TRACK_INDEX_OF(project + PROJECT_TRACKSEL), id;
    const int *page, *row;
    if (track < 0 || track >= SOUND_TRACKS)
        return 0;
    page = (const int *)MACHINE_PAGE(SOUND_MACHINE((void *)KIT_TRACK_SOUND(project + PROJECT_KIT, track)));
    id = page[MACHINE_KNOB_H];
    if (id <= 0 || id >= PARAM_IDS)
        return 0;
    row = (const int *)(PARAM_TABLE + PARAM_ROW * id);
    return row[PARAM_INDEX] == LEV_INDEX ? id : 0;
}

// core_page_fns: the page as it is for the selected track, each time stock asks.
static const struct core_page *levels_info(int page)
{
    (void)page;
    levels.ids[KNOB_SRC] = source_level();
    levels.ids[KNOB_SND] = mw_levels_send ? mw_levels_send() : 0;
    return &levels;
}

static int levels_shown(void *view)
{
    mw_levels_view = view;
    return 1;
}

const struct core_page_fn mw_levels_page = { PAGE_LEVELS, levels_info };
const struct core_view_page mw_levels_view_amp = { VIEW_AMP, PAGE_LEVELS, levels_shown };

// The page is the one its view has selected, and no full-screen menu covers the view.
int mw_levels_up(void)
{
    char *v = mw_levels_view;
    return v && (*(int **)(v + VIEW_PAGES))[*(int *)(v + VIEW_SEL)] == PAGE_LEVELS && !v[WIN_COVERED];
}

// A text as stock draws a knob's label: centred on column cx and kept on the screen, its bottom row y, counted up
// from the screen's bottom row.
void mw_levels_text(void *bmp, int cx, int y, const char *text)
{
    int w = TEXT_WIDTH(TEXT_CTX, &text, -1), x = cx - w / 2;
    if (x > 128 - w) x = 128 - w;
    else if (x < 0) x = 0;
    TEXT_PLAIN(bmp, (void *)TEXT_FONT(TEXT_CTX), x, y, -1, text);
}

// The label rows of knob k's cell (32 columns, the label's five rows and one above and below) as bits: a column of
// the bitmap is a run of 32-bit words (+12 words a column, +16 the words), row r from the bottom at bit
// 31 - (r & 31) of word r >> 5, and both label rows lie within one word.
#define CELL 32
struct rows { unsigned *word; int stride; unsigned mask; };

static struct rows label_rows(void *bmp, int k)
{
    char *b = (char *)bmp;
    int bottom = k < 4 ? 32 : 10;                // the lowest of the seven rows
    struct rows r;
    r.stride = *(int *)(b + 12);
    r.word = *(unsigned **)(b + 16) + (k & 3) * CELL * r.stride + (bottom >> 5);
    r.mask = 0xfe000000u >> (bottom & 31);
    return r;
}

// Knob k's label, if it is stock's label for id as stock draws it, drawn again as text. Only the columns the two
// labels take (and one each side) are compared and drawn, so a popup that covers another part of the cell does not
// keep stock's label on the screen beside it.
static void relabel(void *bmp, int k, int id, const char *text)
{
    struct rows r = label_rows(bmp, k);
    int cx = (k & 3) * CELL + CELL / 2, y = k < 4 ? 33 : 11, x, x0, x1, w, same = 1;
    unsigned was[CELL];
    const char *stock;
    if (id <= 0 || id >= PARAM_IDS || *(int *)((char *)bmp + 4) < 128 || *(int *)((char *)bmp + 8) < 64)
        return;
    stock = ((const char *const *)(PARAM_TABLE + PARAM_ROW * id))[PARAM_SHORT];
    w = TEXT_WIDTH(TEXT_CTX, &stock, -1);
    x = TEXT_WIDTH(TEXT_CTX, &text, -1);
    if (x > w) w = x;
    x0 = CELL / 2 - w / 2 - 2;                   // within the cell
    x1 = x0 + w + 3;
    if (x0 < 0) x0 = 0;
    if (x1 > CELL - 1) x1 = CELL - 1;
    for (x = x0; x <= x1; x++) {
        was[x] = r.word[x * r.stride];
        r.word[x * r.stride] = was[x] & ~r.mask;
    }
    mw_levels_text(bmp, cx, y, stock);
    for (x = x0; x <= x1; x++) {
        same &= ((r.word[x * r.stride] ^ was[x]) & r.mask) == 0;
        r.word[x * r.stride] &= ~r.mask;
    }
    if (same) {
        mw_levels_text(bmp, cx, y, text);
        return;
    }
    for (x = x0; x <= x1; x++)
        r.word[x * r.stride] = was[x];
}

// Whether the view controller is showing the AMP view: its windows are a ring (head ctrl + 20, each node's third
// word a window), read under the controller's own lock as stock's drawAll reads it. The view keeps LEVELS selected
// while another view (SRC, a menu's) is the one shown, and then nothing here is drawn.
struct win_node { struct win_node *next, *prev; void *win; };
typedef void (*lock_guard_t)(void *guard, void *mutex);
typedef void (*unlock_guard_t)(void *guard);
#define LOCK_GUARD ((lock_guard_t)LV_LOCK_GUARD_AT)
#define UNLOCK_GUARD ((unlock_guard_t)LV_UNLOCK_GUARD_AT)
#define VC_MUTEX 4
#define VC_WINDOWS 20
#define RING_MAX 64                // more windows than the controller ever holds: a walk that never ends early

static int view_shown(char *ctrl)
{
    struct win_node *head = (struct win_node *)(ctrl + VC_WINDOWS), *n;
    struct { void *mutex; unsigned char held, pad[3]; } guard;   // as drawAll's
    int found = 0, left = RING_MAX;
    LOCK_GUARD(&guard, ctrl + VC_MUTEX);
    for (n = head->next; n != head && left; n = n->next, left--)
        if (n->win == (void *)mw_levels_view) found = 1;
    UNLOCK_GUARD(&guard);
    return found;
}

// ev_draw, after stock composed the frame: with the AMP view shown and LEVELS its page, stock just drew the page.
void mw_levels_draw(void *bmp, void *ctrl)
{
    if (!mw_levels_up() || !view_shown((char *)ctrl))
        return;
    relabel(bmp, KNOB_SRC, levels.ids[KNOB_SRC], "SRC");
    relabel(bmp, KNOB_SMP, ID_SMP_LEV, "SMP");
    relabel(bmp, KNOB_AMP, ID_AMP_VOL, "AMP");
}
