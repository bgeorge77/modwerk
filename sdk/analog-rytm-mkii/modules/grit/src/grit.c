// SPDX-License-Identifier: GPL-3.0-or-later
// GRIT in two: a crush on the delay's return (DBIT, knob E) and one on the reverb's (RBIT, knob F), on the FX track's
// DISTORTION page (OS 1.74).
//
// Both values are stock parameters on words no stock FX parameter uses: DBIT on word 29 (hidden id 445, GRIT's own
// until 0.2), RBIT on word 0 (hidden id 444). build.json renames the ids and points them there, so stock saves both
// with the kit and gives them step, scene and performance locks; DBIT has the LFO too. The audio reads the engine's
// words, where stock has already applied all that.
//
// Word 0 is where stock's LFO writes when its destination is None. On the FX track lfo.s stops that.
//
// ev_render_out runs at the end of the audio block: the delay has written its return (0x80007c44) and the reverb its
// own (0x80007b44), and stock's return mixers read both in the next block. So the delay's feedback, and its send into
// the reverb, stay clean. The route is the one Improved FX Routing's SIDE HPF uses (Nathaniel Pavel).
//
// A sample and hold lowers the rate, and what it takes is rounded to the nearest step. The step is a share of the
// return's own level, not a fixed size: with a fixed one an echo quieter than half a step would vanish.
#include <stdint.h>

#include "analog-rytm-mk2/pages.h"
#include "analog-rytm-mk2/store.h"

#define PAGE_DIST 10
#define ID_DBIT 445
#define ID_RBIT 444
#define ID_DIST_AMT 90                  // the dial and the value text are AMT's
#define WORD_DBIT 29
#define WORD_RBIT 0
#define ENGINE_FX ((volatile int16_t *)0x8000fb98)

#define PARAM_INFO 0x419a4888           // stock's RAM parameter records, 84 bytes an id
#define PARAM_STRIDE 84
#define PARAM_RANGE 4                   // the encoder's two count factors
#define PARAM_DRAW 0x24                 // the knob's draw callback, 16 bytes

// The Crush module's curve: 16 bits at 48 kHz just above 0, 12 bits at 26 kHz at 32, 3 bits at 2 kHz at 127.
// hold_step: the rate against 48 kHz, 0.32. levels_q4: 2^(bits - 1), the steps up to the level, Q4.
static const uint32_t hold_step[128] = {
    4294967295u, 4213663529u, 4133898843u, 4055644103u, 3978870726u, 3903550669u, 3829656422u, 3757160994u,
    3686037905u, 3616261176u, 3547805321u, 3480645337u, 3414756691u, 3350115318u, 3286697607u, 3224480394u,
    3163440953u, 3103556989u, 3044806629u, 2987168413u, 2930621290u, 2875144604u, 2820718093u, 2767321876u,
    2714936449u, 2663542679u, 2613121794u, 2563655376u, 2515125358u, 2467514014u, 2420803953u, 2374978114u,
    2330019758u, 2267793939u, 2207229931u, 2148283354u, 2090911011u, 2035070862u, 1980721988u, 1927824562u,
    1876339821u, 1826230039u, 1777458496u, 1729989452u, 1683788122u, 1638820652u, 1595054088u, 1552456361u,
    1510996254u, 1470643386u, 1431368187u, 1393141877u, 1355936444u, 1319724624u, 1284479882u, 1250176390u,
    1216789012u, 1184293282u, 1152665388u, 1121882152u, 1091921017u, 1062760029u, 1034377817u, 1006753585u,
    979867089u, 953698628u, 928229025u, 903439616u, 879312237u, 855829207u, 832973318u, 810727821u,
    789076416u, 768003235u, 747492838u, 727530195u, 708100676u, 689190045u, 670784443u, 652870384u,
    635434741u, 618464736u, 601947934u, 585872232u, 570225850u, 554997322u, 540175489u, 525749490u,
    511708754u, 498042992u, 484742189u, 471796600u, 459196736u, 446933367u, 434997505u, 423380403u,
    412073550u, 401068658u, 390357665u, 379932721u, 369786187u, 359910628u, 350298807u, 340943680u,
    331838392u, 322976272u, 314350824u, 305955729u, 297784835u, 289832153u, 282091857u, 274558274u,
    267225884u, 260089314u, 253143334u, 246382854u, 239802921u, 233398712u, 227165535u, 221098822u,
    215194127u, 209447124u, 203853601u, 198409459u, 193110710u, 187953469u, 182933959u, 178048500u,
};

static const int32_t levels_q4[128] = {
    524288, 480774, 440872, 404281, 370728, 339959, 311744, 285870,
    262144, 240387, 220436, 202141, 185364, 169979, 155872, 142935,
    131072, 120194, 110218, 101070, 92682, 84990, 77936, 71468,
    65536, 60097, 55109, 50535, 46341, 42495, 38968, 35734,
    32768, 30685, 28735, 26909, 25199, 23597, 22097, 20693,
    19378, 18146, 16993, 15913, 14901, 13954, 13067, 12237,
    11459, 10731, 10049, 9410, 8812, 8252, 7728, 7236,
    6776, 6346, 5942, 5565, 5211, 4880, 4570, 4279,
    4007, 3753, 3514, 3291, 3082, 2886, 2702, 2531,
    2370, 2219, 2078, 1946, 1822, 1707, 1598, 1496,
    1401, 1312, 1229, 1151, 1078, 1009, 945, 885,
    829, 776, 727, 681, 637, 597, 559, 523,
    490, 459, 430, 402, 377, 353, 330, 309,
    290, 271, 254, 238, 223, 209, 195, 183,
    171, 160, 150, 141, 132, 123, 116, 108,
    101, 95, 89, 83, 78, 73, 68, 64,
};

// What crush.s reads and keeps. Each struct is one cache line.
struct ret {
    int32_t held[2];                    // what the hold plays, L and R
    uint32_t phase;                     // 0 takes the next frame at once, so the state is right at boot too
    int32_t level;                      // the followed peak, Q31
};
struct set {
    uint32_t inc;                       // hold_step
    int32_t levels;                     // levels_q4
    int32_t num;                        // levels, with as many fraction bits as keep a sample's product near 2^30
    int32_t shift;                      // those bits, off again after the product
};
struct side {
    struct ret ret;
    struct set set;
    int v;                              // the value that set is for
} __attribute__((aligned(16)));
static struct side delay, reverb;
__attribute__((used)) int grit_ringing;  // a side still holds something of what it crushed

void grit_crush(int32_t *p, struct ret *r, const struct set *s);

// A knob moved: the only time the tables are read.
__attribute__((noinline)) static void settings(struct side *s, int v)
{
    int32_t n;
    int frac = 27;

    for (n = levels_q4[v]; n > 64; n >>= 1)
        frac--;
    s->set.inc = hold_step[v];
    s->set.levels = levels_q4[v];
    s->set.num = levels_q4[v] << (frac - 3);
    s->set.shift = frac + 1;
    s->v = v;
}

static void rest(struct ret *r)
{
    r->held[0] = r->held[1] = r->level = 0;
    r->phase = 0;
}

static void play(struct side *s, int word, int32_t *p)
{
    int v = ENGINE_FX[word] >> 8;

    if (v <= 0) {
        if (s->ret.level)
            rest(&s->ret);
        return;
    }
    if (v != s->v)
        settings(s, v);
    grit_crush(p, &s->ret, &s->set);
}

__attribute__((used)) void grit_render(void)
{
    play(&delay, WORD_DBIT, (int32_t *)0x80007c44);
    play(&reverb, WORD_RBIT, (int32_t *)0x80007b44);
    grit_ringing = delay.ret.level | reverb.ret.level;
}

// The audio block's way past this module when it has nothing to do: two lines of the instruction
// cache, which every block fetches again.
// Both knobs at 0 (their words are 8.8) and both sides at rest.
__asm__(
    "\t.text\n"
    "\t.balign 16\n"
    "\t.globl grit_render_out\n"
    "grit_render_out:\n"
    "\tmvs.w 0x8000fbd2,%d0\n"           // ENGINE_FX[WORD_DBIT]
    "\tmvs.w 0x8000fb98,%d1\n"           // ENGINE_FX[WORD_RBIT]
    "\tor.l %d1,%d0\n"
    "\tasr.l #8,%d0\n"
    "\tor.l grit_ringing,%d0\n"
    "\tbne.s 1f\n"
    "\trts\n"
    "1:\tjmp grit_render\n");

// ---------------------------------------------------------------- the page

const char dbit_short[] = "DBIT";
const char dbit_long[] = "Delay Bits";
const char rbit_short[] = "RBIT";
const char rbit_long[] = "Reverb Bits";

static const struct core_page dist_page = {
    PAGE_DIST, "DISTORTION", { 90, 91, 80, 0, ID_DBIT, ID_RBIT, 81, 89 }
};

static const struct core_page *dist_info(int32_t page)
{
    (void)page;
    return &dist_page;
}

const struct core_page_fn grit_page = { PAGE_DIST, dist_info };

static int text(struct core_text *t)
{
    t->id = ID_DIST_AMT;
    return CORE_TEXT_STOCK;
}

const struct core_param grit_params = { ID_RBIT, ID_DBIT, 0, 0, text };

// Apart, so GCC cannot make both sides of one move post-increments: the package check refuses that.
__attribute__((noinline)) static void copy_word(volatile int *to, const volatile int *from)
{
    *to = *from;
}

static void as_amt(int id)
{
    volatile int *to = (volatile int *)(PARAM_INFO + id * PARAM_STRIDE);
    const volatile int *from = (const volatile int *)(PARAM_INFO + ID_DIST_AMT * PARAM_STRIDE);
    int w;

    for (w = 0; w < 4; w++)
        copy_word(to + PARAM_DRAW / 4 + w, from + PARAM_DRAW / 4 + w);
    copy_word(to + PARAM_RANGE / 4, from + PARAM_RANGE / 4);
    copy_word(to + PARAM_RANGE / 4 + 1, from + PARAM_RANGE / 4 + 1);
}

// Stock's table from an FX word to the parameter that owns it, built at boot from the ids in order. Word 0 belongs to
// None (id 28), which the LFO's DST page finds there; id 444 comes later and takes the entry, so it is given back.
// RBIT is only ever looked up by its id.
#define FX_WORD_ID ((volatile int *)0x413db4ac)
#define ID_NONE 28

static char ready;

// ev_project: a project loaded or made, at boot too. The knobs take AMT's dial and turn rate.
void grit_project(int how, unsigned dropped)
{
    (void)how;
    (void)dropped;
    as_amt(ID_DBIT);
    as_amt(ID_RBIT);
    FX_WORD_ID[WORD_RBIT] = ID_NONE;
    ready = 1;
}

// ---------------------------------------------------------------- kits from before the split

// A kit that had one GRIT for both returns gets its value in RBIT as well, once. KIT_SPLIT in the seven kit bits of
// the send effect's knob F, which WIDTH does not use, says that a kit has been seen (width.c keeps them). A kit whose
// effect did use them keeps them, and is given GRIT's value while its RBIT is 0.
STORE_FIELD(mw_send_b);
#define SPLIT_SHIFT 7
#define KIT_SPLIT 0x5au

typedef unsigned long word_t;
typedef word_t (*fn0_t)(void);
typedef word_t (*fn1_t)(word_t);
typedef word_t (*fn2_t)(word_t, word_t);
typedef word_t (*set_value_t)(word_t set, int id, int value, int track, int a, int b);

#define PROJECT_SINGLETON ((fn0_t)0x4017fa0a)
#define KIT_TRACK_SOUND ((fn2_t)0x400a67ca)     // (kit, track) -> the track's sound accessor
#define KIT_PARAM_SET ((fn2_t)0x400a648e)       // (kit, track) -> its parameter set
#define SET_VALUE ((set_value_t)0x400a906c)     // stock's setter, with its notice: the kit keeps the value
#define VT_READ 0x28                            // parameter set: read(set, id), 8.8; accessor: the live sound
#define PROJECT_KIT 352
#define KIT_SOUND0 42
#define FX_TRACK 12

static word_t vcall(word_t object, int offset)
{
    return *(word_t *)(*(word_t *)object + offset);
}

void grit_tick(char *ctrl)
{
    word_t kit, acc, live, set;
    unsigned b, seen;
    int d;

    (void)ctrl;
    if (!ready)
        return;
    kit = PROJECT_SINGLETON() + PROJECT_KIT;
    acc = KIT_TRACK_SOUND(kit, 0);
    live = acc ? ((fn1_t)vcall(acc, VT_READ))(acc) : 0;
    set = KIT_PARAM_SET(kit, FX_TRACK);
    if (!live || !set)
        return;
    b = core_store_get(STORE(mw_send_b), (void *)(live - KIT_SOUND0), 0);
    seen = b >> SPLIT_SHIFT & 127;
    if (seen == KIT_SPLIT)
        return;
    d = (short)((fn2_t)vcall(set, VT_READ))(set, ID_DBIT);
    if (d > 0 && !(short)((fn2_t)vcall(set, VT_READ))(set, ID_RBIT))
        SET_VALUE(set, ID_RBIT, d, FX_TRACK, 1, 1);
    if (!seen)
        core_store_set(STORE(mw_send_b), (void *)(live - KIT_SOUND0), 0, b | KIT_SPLIT << SPLIT_SHIFT);
}
