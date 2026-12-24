| SPDX-License-Identifier: GPL-3.0-or-later
| void grit_crush(int32_t *p, struct ret *r, const struct set *s): one return, 32 stereo frames, Q31, in place.
|
| In assembly for the worst block's sake: stock evicts this code between blocks, so it is kept short, with the rare
| paths at the end. The same arithmetic, bit for bit, is in C in tests/reference.h, which says what each part is for.
|
| r: held L, held R, phase, level.  s: inc, levels, num, shift (grit.c).
| A silent buffer is not written: a resting delay leaves its zeros there and does not write them again.

        .text
        .balign 16
        .global grit_crush
grit_crush:
        lea     -44(%sp),%sp
        movem.l %d2-%d7/%a2-%a6,(%sp)
        move.l  48(%sp),%a0
        move.l  52(%sp),%a2
        move.l  56(%sp),%a5
        lea     256(%a0),%a1

        move.l  (%a0),%d0
        or.l    4(%a0),%d0
        jeq     maybe_silent
sounding:
| The level: 1/64 less than the last block's, or the peak, never under -90 dBFS. A sample x is inside it when
| x + level + 1, unsigned, is at most 2 * level + 1.
        move.l  12(%a2),%d1
        move.l  %d1,%d0
        asr.l   #6,%d0
        sub.l   %d0,%d1
        move.l  #0x10000,%d0
        cmp.l   %d0,%d1
        jge     1f
        move.l  %d0,%d1
1:      move.l  %d1,%d2
        addq.l  #1,%d2                  | level + 1
        move.l  %d2,%d3
        add.l   %d1,%d3                 | 2 * level + 1
        move.l  %a0,%a3
scan:
        .irp    n,1,2,3,4
        move.l  %d2,%d0
        add.l   (%a3)+,%d0
        cmp.l   %d0,%d3
        jcs     over\n
back\n:
        .endr
        cmp.l   %a3,%a1
        jne     scan
        move.l  %d1,12(%a2)

| The level as 15 bits, so samples shifted the same way are at most that.
        move.l  %d1,%d0
        ff1.l   %d0
        moveq   #17,%d3
        sub.l   %d0,%d3                 | down
        asr.l   %d3,%d1                 | norm
        move.l  8(%a5),%d4
        divs.l  %d1,%d4                 | sample to steps
        move.l  %d1,%d6
        swap    %d6
        clr.w   %d6
        divs.l  4(%a5),%d6              | a step, Q12
        move.l  12(%a5),%d5             | shift
        moveq   #1,%d0
        subq.l  #1,%d5
        lsl.l   %d5,%d0
        addq.l  #1,%d5
        move.l  %d0,%a4                 | half
        move.l  (%a5),%a3               | inc
        movem.l (%a2),%d0-%d2           | held L, held R, phase
        moveq   #-12,%d7
        add.l   %d3,%d7
        jmi     quiet
        cmp.l   #4,%d7
        jeq     loud
        lsl.l   %d7,%d6

middle: sub.l   %a3,%d2
        jcc     1f
        move.l  (%a0),%d0
        move.l  4(%a0),%d1
        asr.l   %d3,%d0
        asr.l   %d3,%d1
        muls.l  %d4,%d0
        muls.l  %d4,%d1
        add.l   %a4,%d0
        add.l   %a4,%d1
        asr.l   %d5,%d0
        asr.l   %d5,%d1
        muls.l  %d6,%d0
        muls.l  %d6,%d1
1:      move.l  %d0,(%a0)+
        move.l  %d1,(%a0)+
        cmp.l   %a0,%a1
        jne     middle
done:   movem.l %d0-%d2,(%a2)
out:    movem.l (%sp),%d2-%d7/%a2-%a6
        lea     44(%sp),%sp
        rts

| Below -24 dBFS: the step has bits under the sample's last.
quiet:  neg.l   %d7
2:      sub.l   %a3,%d2
        jcc     1f
        move.l  (%a0),%d0
        move.l  4(%a0),%d1
        asr.l   %d3,%d0
        asr.l   %d3,%d1
        muls.l  %d4,%d0
        muls.l  %d4,%d1
        add.l   %a4,%d0
        add.l   %a4,%d1
        asr.l   %d5,%d0
        asr.l   %d5,%d1
        muls.l  %d6,%d0
        muls.l  %d6,%d1
        asr.l   %d7,%d0
        asr.l   %d7,%d1
1:      move.l  %d0,(%a0)+
        move.l  %d1,(%a0)+
        cmp.l   %a0,%a1
        jne     2b
        jra     done

| A sample over the level: the level is its size, and the scan goes on.
        .irp    n,1,2,3,4
over\n: sub.l   %d2,%d0
        jpl     1f
        not.l   %d0
1:      move.l  %d0,%d1
        move.l  %d1,%d2
        addq.l  #1,%d2
        move.l  %d2,%d3
        add.l   %d1,%d3
        jra     back\n
        .endr

| Above -6 dBFS (down is 16): the only place where rounding up can pass full scale.
        .macro  steps x
        asr.l   %d3,\x
        muls.l  %d4,\x
        add.l   %a4,\x
        asr.l   %d5,\x
        muls.l  %d6,\x
        cmp.l   %a5,\x
        jle     8f
        move.l  %a5,\x
8:      cmp.l   %a6,\x
        jge     9f
        move.l  %a6,\x
9:      lsl.l   #4,\x
        .endm
loud:   move.l  #0x7fff000,%a5
        move.l  #-0x7fff000,%a6
2:      sub.l   %a3,%d2
        jcc     1f
        move.l  (%a0),%d0
        move.l  4(%a0),%d1
        steps   %d0
        steps   %d1
1:      move.l  %d0,(%a0)+
        move.l  %d1,(%a0)+
        cmp.l   %a0,%a1
        jne     2b
        jra     done

maybe_silent:
        move.l  %a0,%a3
1:      or.l    (%a3)+,%d0
        or.l    (%a3)+,%d0
        or.l    (%a3)+,%d0
        or.l    (%a3)+,%d0
        cmp.l   %a3,%a1
        jne     1b
        tst.l   %d0
        jne     sounding
        clr.l   (%a2)                   | nothing held, and the next frame is taken at once
        clr.l   4(%a2)
        clr.l   8(%a2)
        clr.l   12(%a2)
        jra     out
