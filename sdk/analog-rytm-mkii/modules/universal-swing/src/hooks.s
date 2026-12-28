| SPDX-License-Identifier: GPL-3.0-or-later
| The SEQUENCER CONFIG row of Universal Swing, OS 1.74. See main.c.
        .text

| SEQUENCER CONFIG's constructor, where it adds SAMPLE POS RES, its last row, over
| `movel %a2,%sp@; movel %a3,%sp@-; jsr %a5@`. a3 is the view. The registers free here are
| those a call may change.
        .globl  swing_menu
swing_menu:
        move.l  %a2,(%sp)
        move.l  %a3,-(%sp)
        jsr     (%a5)
        pea     swing_row
        move.l  %a3,-(%sp)
        jsr     core_additem
        addq.l  #8,%sp
        jmp     0x400ec234

| The row's label callback: builds a std::string at a0 and returns a0 in d0.
        .globl  swing_label
        .align  2
swing_label:
        link    %a6,#-4
        move.l  %d2,-(%sp)
        move.l  %a0,%d2
        jsr     swing_text
        pea     -1(%a6)
        move.l  %d0,-(%sp)
        move.l  %d2,-(%sp)
        jsr     0x401bcff0
        lea     12(%sp),%sp
        move.l  %d2,%d0
        move.l  -8(%a6),%d2
        unlk    %a6
        rts
