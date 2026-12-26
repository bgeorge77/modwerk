        | SPDX-License-Identifier: GPL-3.0-or-later
        | One-Way LFO for the Analog Rytm MKII, OS 1.74: five more waves behind RND on the LFO page's WAV knob.
        |
        | TRI+ SIN+ SQR+ SAW+ RND+ (WAV values 7 to 11) have stock's speeds and shapes but run from 0 to full
        | instead of from minus full to full, as stock's EXP and RMP do. DEP's sign then picks up or down.
        | TRI+ and SIN+ start at their lowest point, so a cycle starts and ends at the parameter's own value.
        |
        | Stock's LFO routine (0x4009e7fc, audio interrupt) looks waves and end values up in tables by wave number.
        | The module gives it longer tables and raises its limit from 6 to 10. 11 is over the limit, so stock turns
        | it into 6: RND+ is stock's RND, lifted on the way out (one_way_lfo_rnd). Stock's own waves run stock's
        | code, with nothing added but five instructions a block on an LFO that is set to RND.
        | A wave is phase (0 .. 2^32 a cycle) -> signed 32 bit, full = 0x7fffffff.

        .equ    WAVE_TRI,       0x4009e706
        .equ    WAVE_SIN,       0x4009e71c
        .equ    WAVE_SQR,       0x4009e6e8
        .equ    WAVE_SAW,       0x4009e6fa
        .equ    WAVE_EXP,       0x4009e776
        .equ    WAVE_RMP,       0x4009e766
        .equ    FULL,           0x7fffffff
        .equ    FIRST,          7
        .equ    RND_PLUS,       11
        .equ    PARAM_WAV,      4656              | a3 + this: the LFO's effective WAV, high byte
        .equ    LFO_LAST,       12                | a2 + this: RND's previous value, for SPH's slew
        .equ    RND_DONE,       0x4009eaa4
        .equ    RND_LIFTED,     0x4009eaa8
        .equ    NAME_STOCK,     0x400fb5f0
        .equ    ICON_STOCK,     0x400fed88
        .equ    ICONS_FIRST,    0x419f1b7c        | stock's WAV pictures (a vector's begin)
        .equ    BITMAP_DRAW,    0x400716e0
        .equ    BITMAP_VT,      0x401d6794
        .equ    ICON_MASK,      0x402b2880        | stock's WAV pictures' mask

        .text
        .align  2
wave_tri:                                         | up over the first half, down over the second
        move.l  4(%sp),%d0
        bpl.s   1f
        not.l   %d0
1:      rts

        .align  2
wave_sin:                                         | stock's sine a quarter cycle late, halved and lifted
        move.l  4(%sp),%d0
        sub.l   #0x40000000,%d0
        move.l  %d0,-(%sp)
        jsr     WAVE_SIN
        addq.l  #4,%sp
        asr.l   #1,%d0
        add.l   #0x40000000,%d0
        rts

        .align  2
wave_sqr:                                         | full over the first half, 0 over the second
        move.l  4(%sp),%d0
        add.l   %d0,%d0
        subx.l  %d0,%d0
        not.l   %d0
        lsr.l   #1,%d0
        rts

        .align  2
wave_saw:                                         | from full down to 0
        move.l  4(%sp),%d0
        not.l   %d0
        lsr.l   #1,%d0
        rts

        | ------------------------------------------------------------------
        | RND's value, just mixed in the accumulator: jmp from 0x4009ea9e (stock's movclr and store). RND+ keeps the
        | plain value for the slew, as stock does, and hands on the lifted one.
        | a2 = the LFO's state, a3 = its parameters. d1 is free here.
        | ------------------------------------------------------------------
        .align  2
        .globl  one_way_lfo_rnd
one_way_lfo_rnd:
        movclr.l %acc0,%d0                        | displaced
        move.l  %d0,4(%a2)                        | displaced
        moveq   #RND_PLUS,%d1
        cmp.b   PARAM_WAV(%a3),%d1
        beq.s   1f
        jmp     RND_DONE
1:      move.l  %d0,LFO_LAST(%a2)                 | the store at RND_DONE
        asr.l   #1,%d0
        add.l   #0x40000000,%d0
        jmp     RND_LIFTED

        | ------------------------------------------------------------------
        | WAV's name under the knob: jmp from the entry of stock's (functor, value, out).
        | ------------------------------------------------------------------
        .align  2
        .globl  one_way_lfo_name
one_way_lfo_name:
        move.l  8(%sp),%d0
        asr.l   #8,%d0
        subq.l  #FIRST,%d0
        moveq   #RND_PLUS-FIRST,%d1
        cmp.l   %d0,%d1
        bcs.s   9f
        lea     names,%a0
        lsl.l   #3,%d0
        add.l   %d0,%a0
        move.l  12(%sp),%a1
1:      move.b  (%a0)+,(%a1)+
        bne.s   1b
        rts
9:      link.w  %fp,#-28                          | displaced
        moveq   #6,%d0                            | displaced
        jmp     NAME_STOCK

        | ------------------------------------------------------------------
        | WAV's picture: jmp from the entry of stock's (functor, value, target, x, y). Ends as stock's does, in
        | bitmap_draw(target, picture, x, y, 1) with the arguments moved into place.
        | ------------------------------------------------------------------
        .align  2
        .globl  one_way_lfo_icon
one_way_lfo_icon:
        move.l  8(%sp),%d0
        asr.l   #8,%d0
        subq.l  #FIRST,%d0
        moveq   #RND_PLUS-FIRST,%d1
        cmp.l   %d0,%d1
        bcs.s   9f
        moveq   #28,%d1
        mulsl   %d1,%d0
        lea     icons,%a0
        add.l   %d0,%a0
        move.l  12(%sp),4(%sp)
        move.l  %a0,8(%sp)
        move.l  16(%sp),12(%sp)
        move.l  20(%sp),16(%sp)
        moveq   #1,%d0
        move.l  %d0,20(%sp)
        jmp     BITMAP_DRAW
9:      move.l  ICONS_FIRST,%a0                   | displaced
        jmp     ICON_STOCK

        | ------------------------------------------------------------------
        | Tables, by wave: stock's TRI SIN SQR SAW EXP RMP RND, then ours.
        | ------------------------------------------------------------------
        .align  4
        .globl  one_way_lfo_waves
one_way_lfo_waves:                                | RND never reaches it
        .long   WAVE_TRI, WAVE_SIN, WAVE_SQR, WAVE_SAW, WAVE_EXP, WAVE_RMP, 0
        .long   wave_tri, wave_sin, wave_sqr, wave_saw

        | Where a wave stays when MOD is ONE or HALF. Stock's seven are stock's values; ours stay where the
        | wave is at that point, as EXP and RMP do.
        .globl  one_way_lfo_half_end, one_way_lfo_end, one_way_lfo_back_end
one_way_lfo_half_end:                             | HALF: the middle
        .long   0, 0, 0, 0, 0, FULL, 0
        .long   FULL, FULL, 0, 0x40000000
one_way_lfo_end:                                  | ONE: the end
        .long   0, 0, 0, 0, 0, 0, 0
        .long   0, 0, 0, 0
one_way_lfo_back_end:                             | ONE, SPD below 0: the start
        .long   0, 0, 0, 0, FULL, 0, 0
        .long   0, 0, 0, FULL

        .macro  picture bits
        .long   BITMAP_VT, 21, 13, 1, \bits, ICON_MASK, 0
        .endm
icons:  picture bits_tri
        picture bits_sin
        picture bits_sqr
        picture bits_saw
        picture bits_rnd
        .include "icons.inc"

names:  .ascii  "TRI+\0\0\0\0SIN+\0\0\0\0SQR+\0\0\0\0SAW+\0\0\0\0RND+\0\0\0\0"
