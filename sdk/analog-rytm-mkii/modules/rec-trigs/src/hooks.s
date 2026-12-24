| SPDX-License-Identifier: GPL-3.0-or-later
| Rec Trigs: the audio block's end-of-track site (0x40120a66), over
| `lea 0x8000e508,%a3`. d2 is the track, d3 four times it; stock sets d0
| next and reads d1 and a0 only after setting them. The block's command for
| the track is final here (1 a trig, 2 a release) and nothing has acted on it.
| A track on REC keeps its command from the voices: a trig is noted for this
| block's recorder call, which comes later in the same interrupt.

        .text
        .align  2
        .globl  rec_trigs_gate
rec_trigs_gate:
        lea     0x8000e508,%a3                    | stock's own instruction
        lea     0x8000ea00,%a0                    | each track's machine
        moveq   #43,%d0
        cmp.b   (%a0,%d2.l),%d0
        bne.s   1f
        moveq   #12,%d0                           | the FX track has no machine
        cmp.l   %d2,%d0
        ble.s   1f
        moveq   #1,%d0
        cmp.l   (%a3,%d3.l),%d0
        bne.s   2f
        move.l  %d2,%d0
        addq.l  #1,%d0
        move.l  %d0,rec_trigs_pending
2:      clr.l   (%a3,%d3.l)
1:      jmp     0x40120a6c

| Stock's recorder block, past the six bytes the site replaced.
        .align  2
        .globl  rec_trigs_stock
rec_trigs_stock:
        lea     -16(%sp),%sp
        moveq   #14,%d0
        jmp     0x4013f73e
