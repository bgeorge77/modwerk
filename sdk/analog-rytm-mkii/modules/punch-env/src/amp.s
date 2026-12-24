        | SPDX-License-Identifier: GPL-3.0-or-later
        | Punch Envelope: the amp record's entry (the base's ev_amp_record, modwerk/amp.h).
        | d0 the rate word and d2 the level word, in and out; d3 the voice; a2 its state; a4 its
        | track's sound slice (84 bytes a track from 0x8000f7ea). Free: d1, d4, a0.
        | A voice whose sound has PUNCH off leaves after one byte test; one past its burst in a
        | no burst running after three more.

        .equ    VOICE_TRACK,    0x40291138        | a byte a voice: the track it plays
        .equ    DONE,           0x7fff
        .equ    AMP_TRIG,       0x4000007f

        .extern punch_env_amp_any
        .extern punch_env_amp_on
        .extern punch_env_amp_clk
        .extern punch_env_amp_voice

        .text
        .globl  punch_env_amp
        .align  2
punch_env_amp:
        tst.b   punch_env_amp_any                 | off on every track
        beq.s   9f
        lea     VOICE_TRACK,%a0
        moveq   #0,%d1
        move.b  (%a0,%d3.l),%d1                   | the voice's track, as stock's loop reads it
        lea     punch_env_amp_on,%a0
        moveq   #0,%d4
        move.b  (%a0,%d1.l),%d4                   | its PUNCH
        beq.s   9f
        lea     punch_env_amp_clk,%a0
        move.w  (%a0,%d3.l*2),%d1
        cmpi.w  #DONE,%d1
        bne.s   1f
        cmpi.l  #AMP_TRIG,%d2                     | no burst running: only a trig starts one
        bne.s   9f
1:      lea     -20(%sp),%sp
        movem.l %d0/%d2/%a1,(%sp)                 | (sp) the rate, 4(sp) the level: the record
        move.l  %sp,%a0
        move.l  %a4,-(%sp)
        move.l  %a2,-(%sp)
        move.l  %d4,-(%sp)
        move.l  %d3,-(%sp)
        move.l  %a0,-(%sp)
        jsr     punch_env_amp_voice
        lea     20(%sp),%sp
        movem.l (%sp),%d0/%d2/%a1
        lea     20(%sp),%sp
9:      rts
