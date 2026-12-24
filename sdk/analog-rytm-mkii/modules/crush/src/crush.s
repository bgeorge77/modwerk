| SPDX-License-Identifier: GPL-3.0-or-later
| Crush: the SAMPLE page's BR knob as one crush control (bit depth and sample rate together).
|
| Stock OS 1.74's sample engine ends each voice's block with a gain stage (0x4011ce5e): it reads BR,
| scales the 32 decimated longs (0x8000e1d0) down, lets the EMAC truncate them, scales them back up and
| applies the level ramp. Truncation rounds down, so anything under one step flips between zero and one
| full step below zero until the sample ends.
|
| Site 0x4011cecc (6 B: `move.l #625644842,d2`), right after stock has BR << 16 in d0. With BR 0 the
| displaced instruction runs and stock carries on untouched. Otherwise this routine is the gain stage:
|   - the step size comes from a curve (crush_curve: 16 bits just above 0, 11 at 32, 8.5 at 64, 7 at 80, 3 at 127);
|   - half a step is added before the truncation, so values round to the nearest step and silence
|     stays silent;
|   - a sample and hold in front of the quantiser lowers the rate (48 kHz just above 0, 36 kHz at 32,
|     27 kHz at 64, 23 kHz at 80, 3 kHz at 127). From 0 to 32 the hold rate comes to follow the sample's pitch, and follows it fully
|     from 32 up, so a sample tuned down is held longer, as on a sampler that plays slower to tune down.
| The level ramp and the output scale are stock's. Stock reads nothing this stage leaves in a register
| after 0x4011cf5e except a3 and the stack; all four accumulators are left clear, as stock leaves them.
| The hold starts afresh (its phase at 0: take the next sample) on a voice's new note (stock's trig bits,
| 0x80005868, bit voice + 1) and whenever BR is 0, so a note never begins on an older note's value.
|
| At the site: d0 = BR word << 16, d5 = the new gain, d7 = the old gain, a3 = the voice's record
| (+12 its phase step, 4.28 a half output sample; 0x08000000 is the sample's own rate), a5 = the voice,
| fp = its 32 output longs. MACSR is 0x20 (fractional).

        .text
        .globl  crush_gate
        .extern crush_resume, crush_tail, crush_table, crush_in, crush_trigs

        .equ    SPOT, 0x2000                    | BR 32: from here up the hold follows the pitch fully
        .equ    TOP, 0x7f00                     | BR 127

| A voice's record (64 bytes). The settings from KEY_BR on are worked out again only when BR or the
| pitch has changed since the voice's last block.
        .equ    HELD, 4                         | +0 is the hold's phase
        .equ    KEY_BR, 8
        .equ    KEY_STEP, 12
        .equ    STEP, 16
        .equ    SCALE, 20
        .equ    MASK, 24
        .equ    HALF, 28
        .equ    GAIN, 32
        .equ    PERIOD, 36

        .balign 4
crush_gate:
        tst.l   %d0
        bne.s   1f
        lea     crush_state,%a0                 | BR 0: stock's stage, and the hold starts afresh next time
        move.l  %a5,%d2
        lsl.l   #6,%d2
        clr.l   (%a0,%d2.l)
        move.l  #625644842,%d2                  | displaced
        jmp     crush_resume
1:      moveq   #16,%d1
        lsr.l   %d1,%d0                         | the BR word, value << 8
        cmpi.l  #TOP,%d0
        bls.s   2f
        move.l  #TOP,%d0
2:      lea     crush_state,%a0                 | the voice's record
        move.l  %a5,%d1
        lsl.l   #6,%d1
        adda.l  %d1,%a0
        move.l  12(%a3),%d6                     | the pitch: the sample engine's phase step
        cmp.l   KEY_BR(%a0),%d0
        bne.s   3f
        cmp.l   KEY_STEP(%a0),%d6
        beq.w   crush_run                       | BR and pitch as last block: the settings stand
3:      move.l  %d0,KEY_BR(%a0)
        move.l  %d6,KEY_STEP(%a0)
        tst.l   %d6                             | the pitch against the sample's own rate, at most 1
        bpl.s   3f
        neg.l   %d6
3:      cmpi.l  #0x08000000,%d6
        bcs.s   4f
        move.l  #0x07ffffff,%d6
4:      lsl.l   #4,%d6                          | 1.31
        cmpi.l  #SPOT,%d0
        bcc.s   5f
        move.l  %d0,%d1                         | below the spot: the pitch comes in gradually
        moveq   #18,%d2
        lsl.l   %d2,%d1
        move.l  #0x7fffffff,%d2
        sub.l   %d6,%d2
        mac.l   %d2,%d1,%acc0
        move.l  #0x7fffffff,%d6
        movclr.l %acc0,%d2
        sub.l   %d2,%d6
5:      move.l  %d0,%d1                         | the curve: a line between knots 16 BR apart
        moveq   #12,%d2
        lsr.l   %d2,%d1
        lsl.l   #4,%d1
        lea     crush_curve,%a2
        adda.l  %d1,%a2
        andi.l  #0xfff,%d0
        move.l  12(%a2),%d4
        mulu.l  %d0,%d4
        add.l   8(%a2),%d4                      | log2 of the hold period, 6.26
        move.l  4(%a2),%d1
        mulu.l  %d1,%d0
        add.l   (%a2),%d0                       | bits taken off, 6.26
        lea     crush_table,%a2                 | stock's 2^x table, as its own gain stage reads it
        move.l  %d4,%d1
        moveq   #26,%d2
        lsr.l   %d2,%d1
        moveq   #13,%d2
        lsr.l   %d2,%d4
        andi.l  #8188,%d4
        neg.l   %d4
        move.l  (%a2,%d4.l),%d4
        lsl.l   #1,%d4
        lsr.l   %d1,%d4                         | 1 / period, 2.30
        mac.l   %d4,%d6,%acc0                   | read below, after the quantiser's set-up
        move.l  %d0,%d2
        moveq   #26,%d1
        asr.l   %d1,%d2                         | whole bits
        moveq   #13,%d1
        asr.l   %d1,%d0
        andi.l  #8188,%d0
        move.l  %d0,%d1
        neg.l   %d1
        subi.l  #8192,%d0
        move.l  (%a2,%d0.l),%d0
        asl.l   #2,%d0                          | the make-up gain, as stock
        move.l  %d0,GAIN(%a0)
        move.l  (%a2,%d1.l),%d3
        asl.l   #1,%d3                          | the scale down, kept whole: the whole bits are masked off
        move.l  %d3,SCALE(%a0)
        movclr.l %acc0,%d4
        lsl.l   #1,%d4                          | the phase step: 0x80000000 is every sample
        move.l  %d4,STEP(%a0)
        moveq   #30,%d1
        sub.l   %d2,%d1
        asr.l   %d1,%d0
        move.l  %d0,HALF(%a0)                   | half a step
        moveq   #-1,%d1
        lsl.l   %d2,%d1
        move.l  %d1,MASK(%a0)                   | the mask for the whole bits
        cmpi.l  #0x40000000,%d4                 | at 24 kHz and below: the period, 8.24 (2^55 / step)
        bhi.s   crush_run
        move.l  #0x7fffffff,%d1
        cmpi.l  #0x01000000,%d4
        bls.s   6f                              | a period past 128 samples (or a stopped sample)
        lsr.l   #8,%d4
        move.l  #0x80000000,%d1
        divu.l  %d4,%d1
        swap    %d1
        clr.w   %d1
6:      move.l  %d1,PERIOD(%a0)

| Every block: the gain ramp, as stock, then the hold and the quantiser over the 32 samples.
crush_run:
        move.l  GAIN(%a0),%d0
        mac.l   %d7,%d0,%acc0
        mac.l   %d5,%d0,%acc1
        move.l  crush_trigs,%d1                 | a new note on this voice: take its first sample
        move.l  %a5,%d3
        addq.l  #1,%d3
        btst    %d3,%d1
        beq.s   9f
        clr.l   (%a0)
9:      move.l  STEP(%a0),%d4
        move.l  MASK(%a0),%d2
        movea.l HALF(%a0),%a1
        movea.l SCALE(%a0),%a5
        movclr.l %acc0,%d7
        movclr.l %acc1,%d5
        sub.l   %d7,%d5
        asr.l   #5,%d5
        move.l  (%a0),%d6                       | the hold's phase, counting down
        movea.l HELD(%a0),%a4                   | the held value
        move.l  %a3,-(%sp)                      | a3 and a0 are worked with below
        move.l  %a0,-(%sp)
        movclr.l %acc3,%d1
        lea     crush_in+128,%a2
        moveq   #-128,%d0
        cmpi.l  #0x40000000,%d4
        bls.w   crush_smooth

| Above 24 kHz: a plain hold, two samples a pass, read a sample late as stock's loop does.
        .macro  samp off, acc
        sub.l   %d4,%d6
        bpl.s   8f
        move.l  \off(%a2,%d0.l),%d1
        add.l   %a1,%d1                         | round to the nearest step
        sats    %d1
        mac.l   %a5,%d1,%acc0
        bclr    #31,%d6
        movclr.l %acc0,%d1
        and.l   %d2,%d1
        add.l   %d1,%d1
        movea.l %d1,%a4
8:      mac.l   %d7,%a4,\acc
        add.l   %d5,%d7
        .endm

7:      samp    0, %acc1
        samp    4, %acc2
        movclr.l %acc1,%d1
        move.l  %d1,(%fp)+
        movclr.l %acc2,%d1
        move.l  %d1,(%fp)+
        addq.l  #8,%d0
        bne.s   7b
crush_done:
        movea.l (%sp)+,%a0
        movea.l (%sp)+,%a3
        move.l  %d6,(%a0)
        move.l  %a4,HELD(%a0)
        jmp     crush_tail

| At 24 kHz and below the hold's period is rarely a whole number of output samples, and a plain hold then
| switches a little early or late each time, which adds a buzz of its own. Here the one output sample in
| which the value switches is a mix of the old and the new value, by where in it the switch falls.
| a0 = the period, 8.24 (2^55 / step); its product with how far past the switch the phase is gives the
| new value's share.
crush_smooth:
        movea.l PERIOD(%a0),%a0

        .macro  ssamp off, acc
        sub.l   %d4,%d6
        bpl.s   8f
        move.l  %d6,%d3
        neg.l   %d3
        mac.l   %a0,%d3,%acc3
        move.l  \off(%a2,%d0.l),%d1
        add.l   %a1,%d1                         | round to the nearest step
        sats    %d1
        mac.l   %a5,%d1,%acc0
        bclr    #31,%d6
        movclr.l %acc3,%d3
        lsl.l   #6,%d3
        neg.l   %d3
        addi.l  #0x40000000,%d3                 | the old value's share of this sample, 2.30
        movclr.l %acc0,%d1
        and.l   %d2,%d1
        add.l   %d1,%d1
        movea.l %d1,%a3
        sub.l   %a4,%d1
        sats    %d1
        movea.l %a3,%a4                         | the new held value
        mac.l   %d3,%d1,%acc0
        movclr.l %acc0,%d1
        add.l   %d1,%d1
        move.l  %a4,%d3
        sub.l   %d1,%d3
        mac.l   %d7,%d3,\acc
        bra.s   9f
8:      mac.l   %d7,%a4,\acc
9:      add.l   %d5,%d7
        .endm

7:      ssamp   0, %acc1
        ssamp   4, %acc2
        movclr.l %acc1,%d1
        move.l  %d1,(%fp)+
        movclr.l %acc2,%d1
        move.l  %d1,(%fp)+
        addq.l  #8,%d0
        bne.w   7b
        bra.w   crush_done

| The curve, a knot every 16 BR: bits taken off (6.26) and its slope, log2 of the hold period (6.26) and
| its slope. Slopes are for one count of the BR word's low 12 bits.
        .balign 4
crush_curve:
        .long   984487035, 57344, 0, 3156	| BR 0: 16 bits, 48 kHz
        .long   1219368059, 24576, 12928192, 3644	| BR 16: 12.5 bits, 42 kHz
        .long   1320031355, 24576, 27852695, 3534	| BR 32: 11 bits, 36 kHz
        .long   1420694651, 16384, 42330002, 3265	| BR 48: 9.5 bits, 31 kHz
        .long   1487803515, 24576, 55705390, 3790	| BR 64: 8.5 bits, 27 kHz
        .long   1588466811, 22310, 71229385, 16390	| BR 80: 7 bits, 23 kHz
        .long   1679849094, 22310, 138363366, 16390	| BR 96: 5.64 bits, 11.5 kHz
        .long   1771231377, 22310, 205497348, 16390	| BR 112: 4.28 bits, 5.75 kHz (3 bits, 3 kHz at 127)

        .section .bss
        .balign 4
crush_state:
        .space  8 * 64                          | a record for each of the 8 voices
