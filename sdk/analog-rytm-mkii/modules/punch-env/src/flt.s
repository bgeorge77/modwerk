        | SPDX-License-Identifier: GPL-3.0-or-later
        | Punch Envelope: the filter envelope's record. Stock's filter routine (0x4010d0fc, once an
        | audio block) runs each voice's envelope state machine and ends every voice at 0x4010d40c:
        | d4 the voice, a3 its state (3 while the decay runs: stock writes the decay's record again
        | each block, target SUS and the rate from FILTER DEC), d6 + 296 its record, 44(sp) its track.
        | This site takes the first three instructions there (6 bytes; branches land on the first
        | only) and, for the first PUNCH_BLOCKS blocks of a decay, adds the burst to the rate.
        | d0, d1, a0 and a1 are free here: stock loads each again before it reads it.

        .equ    RESUME,         0x4010d412
        .equ    BLOCKS,         96                | PUNCH_BLOCKS (punch-table.h)

        .extern punch_env_flt_any
        .extern punch_env_flt_on
        .extern punch_env_flt_clk
        .extern punch_env_flt_voice

        .text
        .globl  punch_env_flt
        .align  2
punch_env_flt:
        tst.b   punch_env_flt_any                 | off on every track
        beq.s   9f
        lea     punch_env_flt_clk,%a0
        moveq   #3,%d0
        cmp.l   (%a3),%d0
        beq.s   1f
        clr.b   (%a0,%d4.l)                       | not in its decay: the next one starts at 0
        bra.s   9f
1:      moveq   #0,%d1
        move.b  (%a0,%d4.l),%d1
        cmpi.l  #BLOCKS,%d1
        bcc.s   9f                                | the burst is over
        move.l  44(%sp),%d0                       | the track
        lea     punch_env_flt_on,%a1
        tst.b   (%a1,%d0.l)
        beq.s   9f
        addq.l  #1,%d1
        move.b  %d1,(%a0,%d4.l)
        subq.l  #1,%d1
        move.l  %d1,-(%sp)
        moveq   #0,%d1
        move.b  (%a1,%d0.l),%d1
        move.l  %d1,-(%sp)
        move.l  %d6,%d0
        addi.l  #296,%d0
        move.l  %d0,-(%sp)
        jsr     punch_env_flt_voice
        lea     12(%sp),%sp
9:      moveq   #-16,%d0                          | stock's three instructions
        addq.l  #1,%d4
        addq.l  #4,%a5
        jmp     RESUME
