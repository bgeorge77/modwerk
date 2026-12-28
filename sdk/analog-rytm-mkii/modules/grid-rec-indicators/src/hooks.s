| SPDX-License-Identifier: GPL-3.0-or-later
| The SEQUENCER CONFIG row of Improved GRID REC Indicators, OS 1.74. See main.c.
        .text

| SEQUENCER CONFIG's constructor, right after SAMPLE POS RES, its last row, over
| `movel %d2,%sp@-; jsr %a4@; movel %d3,%sp@-`. a3 is the view. The registers free here
| are those a call may change. The exit and the site before it are other modules'.
        .globl  grid_rec_menu
grid_rec_menu:
        pea     grid_rec_row
        move.l  %a3,-(%sp)
        jsr     core_additem
        addq.l  #8,%sp
        move.l  %d2,-(%sp)
        jsr     (%a4)
        move.l  %d3,-(%sp)
        jmp     0x400ec23a

| The row's label callback: builds a std::string at a0 and returns a0 in d0.
        .globl  grid_rec_label
        .align  2
grid_rec_label:
        link    %a6,#-4
        move.l  %d2,-(%sp)
        move.l  %a0,%d2
        jsr     grid_rec_text
        pea     -1(%a6)
        move.l  %d0,-(%sp)
        move.l  %d2,-(%sp)
        jsr     0x401bcff0
        lea     12(%sp),%sp
        move.l  %d2,%d0
        move.l  -8(%a6),%d2
        unlk    %a6
        rts
