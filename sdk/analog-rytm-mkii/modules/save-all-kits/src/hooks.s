| SPDX-License-Identifier: GPL-3.0-or-later
| Save All Kits, OS 1.74: the hooks and the callbacks whose results C cannot give. See main.c.
        .text

| ProjectManager::interactiveSave, where it loads the address of the callback for the
| name typed in: ours instead.
        .globl  save_kits_hook
save_kits_hook:
        move.l  #save_kits_project,%d0
        rts

| KIT menu's constructor, over the call that makes the SAVE KIT row. a3 is the menu.
        .globl  save_kits_kit_row
save_kits_kit_row:
        move.l  28(%sp),-(%sp)
        move.l  28(%sp),-(%sp)
        move.l  28(%sp),-(%sp)
        move.l  28(%sp),-(%sp)
        move.l  28(%sp),-(%sp)
        move.l  28(%sp),-(%sp)
        move.l  28(%sp),-(%sp)
        jsr     0x40072fbc
        lea     28(%sp),%sp
        move.l  %a3,-(%sp)
        move.l  8(%sp),-(%sp)
        jsr     save_kits_change_row
        addq.l  #8,%sp
        rts

| SEQUENCER CONFIG's constructor, right after SAMPLE POS RES, its last row, over
| `movel %d2,%sp@-; jsr %a4@; movel %d3,%sp@-`. a3 is the view. The registers free here
| are those a call may change. The exit and the site before it are other modules'.
        .globl  save_kits_menu
save_kits_menu:
        pea     save_kits_row
        move.l  %a3,-(%sp)
        jsr     core_additem
        addq.l  #8,%sp
        move.l  %d2,-(%sp)
        jsr     (%a4)
        move.l  %d3,-(%sp)
        jmp     0x400ec23a

| The row's label callback: builds a std::string at a0 and returns a0 in d0.
        .globl  save_kits_label
        .align  2
save_kits_label:
        link    %a6,#-4
        move.l  %d2,-(%sp)
        move.l  %a0,%d2
        jsr     save_kits_text
        pea     -1(%a6)
        move.l  %d0,-(%sp)
        move.l  %d2,-(%sp)
        jsr     0x401bcff0
        lea     12(%sp),%sp
        move.l  %d2,%d0
        move.l  -8(%a6),%d2
        unlk    %a6
        rts
