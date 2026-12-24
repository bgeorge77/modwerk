// SPDX-License-Identifier: GPL-3.0-or-later
// What src/crush.s does, in C: the same output and state, bit for bit. Include after the tables of grit.c.
#define FRAMES 32
#define FLOOR 0x10000                   // the level is not followed below -90 dBFS: a tail ends in silence
#define RELEASE 6                       // the level falls by 1/64 a block, about 43 ms

#define crush reference_crush
#define rest reference_rest

// Nothing held, and the next frame is taken at once: phase 0, so the state is right at boot too.
static void rest(struct ret *r)
{
    r->held[0] = r->held[1] = r->level = 0;
    r->phase = 0;
}

static int silent(const int32_t *p)
{
    int32_t any = 0;
    int n;
    for (n = FRAMES / 4; n; n--) {
        any |= p[0] | p[1] | p[2] | p[3] | p[4] | p[5] | p[6] | p[7];
        p += 8;
    }
    return !any;
}

static int32_t peak_of(const int32_t *p)
{
    int32_t hi = 0, lo = 0, x;
    int n;
    for (n = FRAMES; n; n--) {
        x = *p++;
        if (x > hi) hi = x;
        if (x < lo) lo = x;
        x = *p++;
        if (x > hi) hi = x;
        if (x < lo) lo = x;
    }
    return ~lo > hi ? ~lo : hi;
}

// One return, 32 stereo frames, Q31, in place. A silent buffer is not written: a resting delay leaves its zeros there
// and does not write them again.
//
// The last loop is there three times so that the common ones carry no test and no clamp they do not need. Only a level
// above -6 dBFS (down 16) can round past full scale.
static void crush(int32_t *p, struct ret *r, int v)
{
    uint32_t inc = hold_step[v], phase = r->phase;
    int32_t level = r->level, l = r->held[0], h = r->held[1];
    int32_t peak, norm, to_steps, from_step, half, q;
    int down = 0, frac = 27, shift, n;

    if (silent(p)) {
        rest(r);
        return;
    }
    peak = peak_of(p);
    level -= level >> RELEASE;
    if (level < peak)
        level = peak;
    if (level < FLOOR)
        level = FLOOR;
    r->level = level;

    // The level as 15 bits, so samples shifted the same way are at most that. The sample to steps factor takes as many
    // fraction bits as keep the product near 2^30: at the top of the knob there are few steps, and it would be coarse.
    for (norm = level; norm > 0x7fff; norm >>= 1)
        down++;
    for (n = levels_q4[v]; n > 64; n >>= 1)
        frac--;
    shift = frac + 1;
    to_steps = (levels_q4[v] << (frac - 3)) / norm;
    from_step = (norm << 16) / levels_q4[v];            // a step, Q12
    half = 1 << frac;

#define STEPS(x) ((((x) >> down) * to_steps + half) >> shift)
    if (down == 16) {
        for (n = FRAMES; n; n--) {
            if (phase < inc) {
                q = STEPS(p[0]) * from_step;
                if (q > 0x7fff << 12) q = 0x7fff << 12;
                else if (q < -(0x7fff << 12)) q = -(0x7fff << 12);
                l = q * 16;
                q = STEPS(p[1]) * from_step;
                if (q > 0x7fff << 12) q = 0x7fff << 12;
                else if (q < -(0x7fff << 12)) q = -(0x7fff << 12);
                h = q * 16;
            }
            phase -= inc;
            *p++ = l;
            *p++ = h;
        }
    } else if (down >= 12) {
        from_step <<= down - 12;
        for (n = FRAMES; n; n--) {
            if (phase < inc) {
                l = STEPS(p[0]) * from_step;
                h = STEPS(p[1]) * from_step;
            }
            phase -= inc;
            *p++ = l;
            *p++ = h;
        }
    } else {
        int less = 12 - down;
        for (n = FRAMES; n; n--) {
            if (phase < inc) {
                l = (STEPS(p[0]) * from_step) >> less;
                h = (STEPS(p[1]) * from_step) >> less;
            }
            phase -= inc;
            *p++ = l;
            *p++ = h;
        }
    }
#undef STEPS
    r->phase = phase;
    r->held[0] = l;
    r->held[1] = h;
}

#undef crush
#undef rest
