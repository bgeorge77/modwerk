// SPDX-License-Identifier: GPL-3.0-or-later
// GRIT: a crush on the delay's and the reverb's returns, knob F on the FX track's DISTORTION page (OS 1.74).
//
// The value is a stock parameter on the FX track's unused word 29 (hidden id 445, renamed and pointed there in
// build.json), so stock saves it with the kit and gives it step, scene and performance locks and the LFO. The audio reads the
// engine's word, where stock has already applied them.
//
// ev_render_out runs at the end of the audio block: the delay has written its return (0x80007c44) and the reverb its
// own (0x80007b44), and stock's return mixers read both in the next block. So the delay's feedback, and its send into
// the reverb, stay clean. The route is the one Improved FX Routing's SIDE HPF uses (Nathaniel Pavel).
//
// A sample and hold lowers the rate, and what it takes is rounded to the nearest step. The step is a share of the
// return's own level, not a fixed size: with a fixed one an echo quieter than half a step would vanish.
#include <stdint.h>

#include "analog-rytm-mk2/pages.h"

#define PAGE_DIST 10
#define ID_GRIT 445
#define ID_DIST_AMT 90                  // the dial and the value text are AMT's
#define WORD_GRIT 29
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
static struct {
    struct ret delay, reverb;
    struct set set;
    int v;                              // the GRIT that set is for
} crush __attribute__((aligned(16)));

void grit_crush(int32_t *p, struct ret *r, const struct set *s);

// GRIT moved: the only time the tables are read.
__attribute__((noinline)) static void settings(int v)
{
    int32_t n;
    int frac = 27;

    for (n = levels_q4[v]; n > 64; n >>= 1)
        frac--;
    crush.set.inc = hold_step[v];
    crush.set.levels = levels_q4[v];
    crush.set.num = levels_q4[v] << (frac - 3);
    crush.set.shift = frac + 1;
    crush.v = v;
}

static void rest(struct ret *r)
{
    r->held[0] = r->held[1] = r->level = 0;
    r->phase = 0;
}

void grit_render_out(void)
{
    int v = ENGINE_FX[WORD_GRIT] >> 8;

    if (v <= 0) {
        if (crush.delay.level | crush.reverb.level) {
            rest(&crush.delay);
            rest(&crush.reverb);
        }
        return;
    }
    if (v != crush.v)
        settings(v);
    grit_crush((int32_t *)0x80007c44, &crush.delay, &crush.set);
    grit_crush((int32_t *)0x80007b44, &crush.reverb, &crush.set);
}

// ---------------------------------------------------------------- the page

const char grit_short[] = "GRIT";
const char grit_long[] = "Grit";

static const struct core_page dist_page = {
    PAGE_DIST, "DISTORTION", { 90, 91, 80, 0, 0, ID_GRIT, 81, 89 }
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

const struct core_param grit_params = { ID_GRIT, ID_GRIT, 0, 0, text };

// Apart, so GCC cannot make both sides of one move post-increments: the package check refuses that.
__attribute__((noinline)) static void copy_word(volatile int *to, const volatile int *from)
{
    *to = *from;
}

// ev_project: a project loaded or made, at boot too. The knob takes AMT's dial and turn rate.
void grit_project(int how, unsigned dropped)
{
    volatile int *to = (volatile int *)(PARAM_INFO + ID_GRIT * PARAM_STRIDE);
    const volatile int *from = (const volatile int *)(PARAM_INFO + ID_DIST_AMT * PARAM_STRIDE);
    int w;

    (void)how;
    (void)dropped;
    for (w = 0; w < 4; w++)
        copy_word(to + PARAM_DRAW / 4 + w, from + PARAM_DRAW / 4 + w);
    copy_word(to + PARAM_RANGE / 4, from + PARAM_RANGE / 4);
    copy_word(to + PARAM_RANGE / 4 + 1, from + PARAM_RANGE / 4 + 1);
}
