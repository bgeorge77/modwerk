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
|   - a sample and hold lowers the rate (crush_curve: 48 kHz just above 0, 26 kHz at 32, 11 kHz at 64,
|     2 kHz at 127), with plain edges. From 0 to 32 the hold rate comes to follow the sample's pitch, and
|     follows it fully from 32 up, so a sample tuned down is held longer, as on a sampler that plays
|     slower to tune down;
|   - what the hold takes is rounded to the nearest step. The step is a share of the voice's own level
|     (16 bits' worth of steps just above 0, 12 at 32, 9 at 64, 3 at 127), not a fixed size: a followed
|     peak of the sample layer before LEV, which falls by 1/64 a block. With a fixed step a tail quieter
|     than half a step is cut off; with this one it stays as crushed as the hit was.
| The curve and the level-following step are GRIT's (the grit module), so the two sound alike.
| The level ramp and the output scale are stock's. Stock reads nothing this stage leaves in a register
| after 0x4011cf5e except a3 and the stack; all four accumulators are left clear, as stock leaves them.
| The hold starts afresh (its phase at 0: take the next sample) on a voice's new note (stock's trig bits,
| 0x80005868, the voice's own bit; up to 0.2.0 this read the next voice's bit) and whenever BR is 0, so a note never begins on an older note's value.
| A new note also starts the followed level afresh, so a quiet note is not stepped by a loud one's level.
|
| At the site: d0 = BR word << 16, d5 = the new gain, d7 = the old gain, a3 = the voice's record
| (+12 its phase step, 4.28 a half output sample; 0x08000000 is the sample's own rate), a5 = the voice,
| fp = its 32 output longs. MACSR is 0x20 (fractional).

        .text
        .globl  crush_gate
        .extern crush_resume, crush_tail, crush_table, crush_in, crush_trigs

        .equ    SPOT, 0x2000                    | BR 32: from here up the hold follows the pitch fully
        .equ    TOP, 0x7f00                     | BR 127
        .equ    FLOOR, 0x10000                  | the followed level never falls under this (-88 dB)

| A voice's record (64 bytes). STEP and SHARE are worked out again only when BR or the pitch has
| changed since the voice's last block.
        .equ    HELD, 4                         | +0 is the hold's phase
        .equ    KEY_BR, 8
        .equ    KEY_STEP, 12
        .equ    STEP, 16                        | the hold's phase step: 0x80000000 is every sample
        .equ    SHARE, 20                       | a step as a share of the level, 1.31
        .equ    PEAK, 24                        | the followed level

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
        add.l   (%a2),%d0                       | bits less one, 6.26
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
        mac.l   %d4,%d6,%acc0
        move.l  %d0,%d2
        moveq   #26,%d1
        lsr.l   %d1,%d2                         | whole bits, 1 to 15
        moveq   #13,%d1
        lsr.l   %d1,%d0
        andi.l  #8188,%d0
        neg.l   %d0
        move.l  (%a2,%d0.l),%d0                 | 2^-fraction / 4
        lsl.l   #1,%d0
        subq.l  #1,%d2
        lsr.l   %d2,%d0                         | 2^-(bits - 1), 1.31
        move.l  %d0,SHARE(%a0)
        movclr.l %acc0,%d4
        lsl.l   #1,%d4
        move.l  %d4,STEP(%a0)

| Every block: the gain ramp, as stock at BR 0 (the quantiser here leaves the scale alone), the level,
| then the hold and the quantiser over the 32 samples.
crush_run:
        asr.l   #1,%d7
        asr.l   #1,%d5
        sub.l   %d7,%d5
        asr.l   #5,%d5
        move.l  crush_trigs,%d1                 | a new note on this voice: take its first sample
        move.l  %a5,%d3
        btst    %d3,%d1
        beq.s   9f
        clr.l   (%a0)
        clr.l   PEAK(%a0)                       | and its own level, not the last note's
9:
| The level: 1/64 less than the last block's, or the block's peak (every other sample is looked at).
| A sample x is inside it when x + level + 1, unsigned, is at most 2 * level + 1.
        lea     crush_in,%a2
        move.l  PEAK(%a0),%d1
        move.l  %d1,%d0
        asr.l   #6,%d0
        sub.l   %d0,%d1
        cmpi.l  #FLOOR,%d1
        bge.s   1f
        move.l  #FLOOR,%d1
1:      move.l  %d1,%d2
        addq.l  #1,%d2
        move.l  %d2,%d3
        add.l   %d1,%d3
        .irp    n,0,8,16,24,32,40,48,56,64,72,80,88,96,104,112,120
        move.l  %d2,%d0
        add.l   \n(%a2),%d0
        cmp.l   %d0,%d3
        bcs.w   over\n
back\n:
        .endr
        move.l  %d1,PEAK(%a0)
        move.l  SHARE(%a0),%d0
        mac.l   %d0,%d1,%acc0
        move.l  STEP(%a0),%d4
        move.l  (%a0),%d6                       | the hold's phase, counting down
        movea.l HELD(%a0),%a4                   | the held value
        movclr.l %acc0,%d2                      | a step
        moveq   #2,%d0
        cmp.l   %d0,%d2
        bge.s   1f
        move.l  %d0,%d2
1:      move.l  %d2,%d0
        lsr.l   #1,%d0
        movea.l %d0,%a1                         | half a step
        move.l  #0x80000000,%d1
        divu.l  %d2,%d1
        movea.l %d1,%a5                         | 1 / step, 1.31
        movclr.l %acc3,%d1
        lea     128(%a2),%a2
        moveq   #-128,%d0

| Two samples a pass, read a sample late as stock's loop does.
        .macro  samp off, acc
        sub.l   %d4,%d6
        bpl.s   8f
        move.l  \off(%a2,%d0.l),%d1
        add.l   %a1,%d1                         | round to the nearest step
        sats    %d1
        mac.l   %a5,%d1,%acc0
        bclr    #31,%d6
        movclr.l %acc0,%d1
        muls.l  %d2,%d1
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
        move.l  %d6,(%a0)
        move.l  %a4,HELD(%a0)
        jmp     crush_tail

| A sample over the level: the level is its size, and the scan goes on.
        .irp    n,0,8,16,24,32,40,48,56,64,72,80,88,96,104,112,120
over\n: sub.l   %d2,%d0
        bpl.s   1f
        not.l   %d0
1:      move.l  %d0,%d1
        move.l  %d1,%d2
        addq.l  #1,%d2
        move.l  %d2,%d3
        add.l   %d1,%d3
        bra.w   back\n
        .endr

| The curve, a knot every 16 BR: bits less one (6.26) and its slope, log2 of the hold period (6.26) and
| its slope. Slopes are for one count of the BR word's low 12 bits. GRIT's curve.
        .balign 4
crush_curve:
        .long   1006632960, -32768, 0, 7228	| BR 0: 16 bits, 48 kHz
        .long   872415232, -32768, 29605242, 7228	| BR 16: 14 bits, 35.4 kHz
        .long   738197504, -24835, 59210483, 10217	| BR 32: 12 bits, 26 kHz
        .long   636474594, -24835, 101059939, 10217	| BR 48: 10.5 bits, 16.9 kHz
        .long   534751685, -24835, 142909394, 10217	| BR 64: 8.97 bits, 11 kHz
        .long   433028775, -24835, 184758850, 10217	| BR 80: 7.45 bits, 7.12 kHz
        .long   331305865, -24835, 226608305, 10217	| BR 96: 5.94 bits, 4.62 kHz
        .long   229582956, -24835, 268457760, 10217	| BR 112: 4.42 bits, 3 kHz

        .section .bss
        .balign 4
crush_state:
        .space  8 * 64                          | a record for each of the 8 voices
