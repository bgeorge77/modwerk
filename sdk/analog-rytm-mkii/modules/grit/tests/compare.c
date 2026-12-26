// SPDX-License-Identifier: GPL-3.0-or-later
// crush.s against reference.h. Run as ColdFire code:
//   m68k-linux-gnu-gcc -nostdlib -static -ffreestanding -fno-builtin -mcpu=54455 -O2 -I<machine include> tests/compare.c \
//     src/crush.s -o compare && qemu-m68k -cpu any compare
// No C library: Linux's for m68k is not built for ColdFire.
#include "../src/grit.c"
#include "reference.h"

static long call(long n, long a, long b, long c)
{
    register long d0 __asm__("d0") = n, d1 __asm__("d1") = a, d2 __asm__("d2") = b, d3 __asm__("d3") = c;
    __asm__ volatile("trap #0" : "+d"(d0) : "d"(d1), "d"(d2), "d"(d3) : "memory", "a0", "a1");
    return d0;
}

static void number(unsigned long u, const char *what)
{
    char t[12];
    int n = 12, k = 0;
    do
        t[--n] = '0' + u % 10;
    while (u /= 10);
    call(4, 1, (long)(t + n), 12 - n);
    while (what[k])
        k++;
    call(4, 1, (long)what, k);
}

static int differ(const void *a, const void *b, int words)
{
    const int32_t *p = a, *q = b;
    while (words--)
        if (*p++ != *q++)
            return 1;
    return 0;
}

void _start(void)
{
    static int32_t x[64] __attribute__((aligned(16))), y[64] __attribute__((aligned(16)));
    uint32_t s = 1;
    long blocks = 0, bad = 0;
    int v, sh, b, n;

    for (v = 1; v < 128; v++) {
        settings(&delay, v);
        for (sh = 0; sh < 32; sh++) {
            struct ret a, c;
            rest(&a);
            rest(&c);
            for (b = 0; b < 60; b++) {
                for (n = 0; n < 64; n++) {
                    int32_t t;
                    s = s * 1664525u + 1013904223u;
                    t = (int32_t)(s ^ (s >> 13));
                    if (b % 9 == 0)
                        t = (s & 4096) ? 0x7fffffff : -0x7fffffff - 1;
                    if (b % 11 == 0)
                        t = n == 17 ? t : 0;
                    if (b % 13 == 0 || (b > 30 && b < 34))
                        t = 0;
                    if (b > 40)                         // a level that falls
                        t >>= (b - 40) / 2;
                    x[n] = y[n] = t >> sh;
                }
                reference_crush(x, &a, v);
                grit_crush(y, &c, &delay.set);
                blocks++;
                if (differ(x, y, 64) || differ(&a, &c, 4))
                    bad++;
            }
        }
    }
    number(blocks, " blocks, ");
    number(bad, " differ\n");
    call(1, bad != 0, 0, 0);
}
