| SPDX-License-Identifier: GPL-3.0-or-later
| Punch Envelope: the two rows in SOUND SETTINGS.

        .equ    STRING_CTOR,    0x401bcff0        | std::string(this, text, allocator)
        .equ    ROWS_RESUME,    0x400ef2c4

        .extern punch_env_rows

        .text

| The site, by jmp over 0x400ef2be (6 bytes, two instructions; nothing branches into them):
| SoundSetupMenuView's constructor has just added ENV RESET's row. a4 is the view, the menu its
| rows go to; d2 the first of the row's four callbacks still to be destroyed. d0, d1, a0 and a1
| are free here.
        .globl  punch_env_rows_site
        .align  2
punch_env_rows_site:
        lea     32(%sp),%sp                       | displaced
        move.l  %a4,-(%sp)
        jsr     punch_env_rows
        addq.l  #4,%sp
        move.l  %d2,(%sp)                         | displaced
        jmp     ROWS_RESUME

| A row's label callback: a std::function returning a std::string. a0 is the string to build,
| and d0 returns it.
        .globl  punch_env_amp_label
        .align  2
punch_env_amp_label:
        lea     amp_text,%a1
        bra.s   1f

        .globl  punch_env_flt_label
        .align  2
punch_env_flt_label:
        lea     flt_text,%a1
1:      link    %a6,#-4
        move.l  %d2,-(%sp)
        move.l  %a0,%d2
        pea     -1(%a6)                           | the allocator, a byte on the frame
        move.l  %a1,-(%sp)
        move.l  %d2,-(%sp)
        jsr     STRING_CTOR
        lea     12(%sp),%sp
        move.l  %d2,%d0
        move.l  -8(%a6),%d2
        unlk    %a6
        rts

amp_text:
        .asciz  "AMP PUNCH"
flt_text:
        .asciz  "FILTER PUNCH"
        .align  2
