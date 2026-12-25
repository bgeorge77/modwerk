| SPDX-License-Identifier: GPL-3.0-or-later
| Stock sites of Quantize Retrig to Swing, OS 1.74. See main.c.
        .text

| The sequencer fills in a trig event at a4, over `moveq #88,%d1; mulsl %d3,%d1`. d3 is
| the trig's step. Byte 29 of the event is spare; the event is copied whole on its way
| to the retrig.
        .globl  retrig_swing_event
retrig_swing_event:
        move.b  %d3,29(%a4)
        moveq   #88,%d1
        muls.l  %d3,%d1
        rts

| The audio block, where a sequencer trig starts a retrig, over `lea 0x8000fe44,%a0`.
| d2 is the track. d1 and a1 are free here, d0 and d7 are not.
        .globl  retrig_swing_arm
retrig_swing_arm:
        lea     retrig_swing_armed,%a0
        moveq   #1,%d1
        move.b  %d1,(0,%a0,%d2.l)
        move.l  %d1,retrig_swing_any
        lea     0x8000fe44,%a0
        rts

| SEQUENCER CONFIG's constructor, past its last row, over `jsr %a4@; movel %d4,%sp@-;
| jsr %a4@`. a3 is the view. Every register the exit does not restore is free.
        .globl  retrig_swing_menu
retrig_swing_menu:
        jsr     (%a4)
        move.l  %d4,-(%sp)
        jsr     (%a4)
        pea     retrig_swing_row
        move.l  %a3,-(%sp)
        jsr     core_additem
        addq.l  #8,%sp
        jmp     0x400ec244

| The row's label callback: builds a std::string at a0 and returns a0 in d0.
        .globl  retrig_swing_label
        .align  2
retrig_swing_label:
        link    %a6,#-4
        move.l  %d2,-(%sp)
        move.l  %a0,%d2
        jsr     retrig_swing_text
        pea     -1(%a6)
        move.l  %d0,-(%sp)
        move.l  %d2,-(%sp)
        jsr     0x401bcff0
        lea     12(%sp),%sp
        move.l  %d2,%d0
        move.l  -8(%a6),%d2
        unlk    %a6
        rts
