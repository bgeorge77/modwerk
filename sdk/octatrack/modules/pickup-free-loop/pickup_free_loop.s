| SPDX-License-Identifier: MIT
| Copyright (C) 2026 bgeorge77
|
| PICKUP FREE-LOOP (TMPO 4/4 / 3/4 / 2/4 / 3/8 / OFF + TSTR OFF on stock PICKUP Page 2 SRC SETUP):
|   - Slot A: TMPO (4/4 / 3/4 / 2/4 / 3/8 / OFF, default 4/4).
|     4/4 = stock tempo grab. 3/4 = the loop's length read as 1, 2, 4 ... bars
|     of three beats. 2/4 = half time: half the beats stock counts in that
|     length. 3/8 = 3/4 at half time. All three come from the length alone.
|     OFF stops Pickup from hijacking project BPM and records the actual
|     project BPM into AED:ATTR's ORIGINAL TEMPO.
|   - Slot E: TSTR gains OFF (OFF / AUTO / NORM / BEAT, default AUTO) — lets explicit
|     TSTR = OFF play 100% raw & unstretched and skip tempo overdub aborts cleanly,
|     while keeping TSTR = AUTO 100% stock.
|
| Leaves stock PICKUP 100% intact (buttons, LEDs, screen, audio, overdub,
| GAIN, OP, LEN, DIR, QREC/QPL).

        .text
        .global tmpo_fmt
        .global pt_rec_tempo
        .global pt_sync_tempo
        .global pt_dub_check
        .global pt_tstr_clamp

        .equ    CUR_BANK,   0x46c82456  | u32: active bank pointer
        .equ    CUR_PART,   0x100b14cf  | u8:  active Part index (0..3)
        .equ    PART_OFF,   0x8ed80     | working Parts offset in bank
        .equ    PART_STRIDE, 6322       | 0x18b2 bytes per Part
        .equ    TEMPO24,    0x80001814  | u32: project tempo * 24
        .equ    SET_TEMPO,  0x4009c708  | stock set_tempo24(bpm24)
        .equ    SET_SAMPLE_TEMPO, 0x40099090 | stock set_sample_tempo(ss, bpm24, min_length)
        .equ    SET_SAMPLE_BARS, 0x40098fa8 | stock set_sample_bars(ss, bars x100, min_length):
                                        | BPMx24 from the loop's length, kept in 30..300 BPM
        .equ    SPRINTF,    0x40013a08  | stock sprintf(buf, fmt, ...)
        .equ    TMPO_34,    1           | slot A raw values: 0 = 4/4 (stock), 1 = 3/4,
        .equ    TMPO_24,    2           | 2 = 2/4 (half time), 3 = 3/8 (3/4 at half
        .equ    TMPO_38,    3           | time), 4 = OFF
        .equ    TMPO_OFF,   4
        .equ    GRAB_MIN_LEN, 31129     | stock grabs a tempo only from a longer loop
        | Bars x100 (100 = four beats, stock's unit) for the shortest loops, and the
        | length in samples from which the bar count doubles. Stock itself counts
        | 50 below 65536 samples; both limits keep its range, about 80.75..161.5 BPM
        | for 3/4 and half that for 2/4 and 3/8.
        .equ    TMPO34_Q0,  75          | 3/4: one bar of three beats
        .equ    TMPO34_LEN, 98304
        .equ    TMPO24_Q0,  25          | 2/4: one beat, half of stock's two
        .equ    TMPO24_LEN, 65536
        .equ    TMPO38_Q0,  75          | 3/8: as 3/4, the doubling one step later
        .equ    TMPO38_LEN, 196608

| Helper: d0 = track (0..7) -> d0 = TMPO raw value (0..4) if the track is a PICKUP,
| else 0 (stock). Values above 4 read as 0. Preserves d1-d7 and a0-a6.
pt_tmpo_mode:
        lea     -12(%sp),%sp
        movem.l %d1-%d2/%a0,(%sp)
        moveq   #7,%d1
        cmp.l   %d1,%d0
        bhi.s   .pm_stock
        movea.l (CUR_BANK).l,%a0
        move.l  %a0,%d1
        cmpi.l  #0x40000000,%d1
        bcs.s   .pm_stock
        cmpi.l  #0x47f00000,%d1
        bcc.s   .pm_stock
        mvz.b   (CUR_PART).l,%d1
        andi.l  #3,%d1
        move.l  #PART_STRIDE,%d2
        mulu.l  %d2,%d1
        adda.l  %d1,%a0
        adda.l  #PART_OFF,%a0           | a0 = current working Part
        mvz.b   0x22(%a0,%d0.l),%d1     | track machine type (4 = PICKUP)
        moveq   #4,%d2
        cmp.l   %d2,%d1
        bne.s   .pm_stock
        move.l  %d0,%d1
        moveq   #30,%d2
        mulu.l  %d2,%d1                 | 30 * track
        adda.l  #0x1f2,%a0              | 0x1da + 24 = PICKUP Page 2 slot A (TMPO)
        mvz.b   (%a0,%d1.l),%d0         | raw TMPO
        moveq   #TMPO_OFF,%d1
        cmp.l   %d1,%d0
        bls.s   .pm_out
.pm_stock:
        moveq   #0,%d0
.pm_out:
        movem.l (%sp),%d1-%d2/%a0
        lea     12(%sp),%sp
        rts

| Detour 1: 0x40095f6e (10 bytes: tstl %d4; beqs 0x40095f86; movel 0x114(%a2),20(%sp))
| Runs at end of recorder_finish_tempo(slot, length, arg3, sync_tempo), where stock
| has just set the loop's BPMx24 at 0x114(%a2): for a loop above GRAB_MIN_LEN
| samples the tempo of 2, 4, 8 ... beats, whichever lands in about 80.75..161.5 BPM;
| for a shorter one the project tempo. Only d0/d1 are scratch here.
pt_rec_tempo:
        move.l  20(%sp),%d0             | slot (128..135 = R1..R8)
        subi.l  #128,%d0                | track = slot - 128
        bsr.w   pt_tmpo_mode
        tst.l   %d0
        beq.w   .rec_stock              | 4/4: stock
        cmpi.l  #TMPO_OFF,%d0
        beq.s   .rec_off
        | 3/4, 2/4 or 3/8: tempo from the loop's own length, never from stock's 4/4 guess.
        move.l  24(%sp),%d1             | loop length in samples
        cmpi.l  #GRAB_MIN_LEN,%d1
        ble.w   .rec_stock              | too short to grab: stock kept the project tempo
        cmpi.l  #TMPO_24,%d0
        beq.s   .rec_two
        cmpi.l  #TMPO_38,%d0
        beq.s   .rec_slow_three
        moveq   #TMPO34_Q0,%d0          | one bar of 3/4 ...
        move.l  #TMPO34_LEN,%d1         | ... while the loop is shorter than this
        bra.s   .rec_fit
.rec_slow_three:
        moveq   #TMPO38_Q0,%d0          | one bar of three ...
        move.l  #TMPO38_LEN,%d1         | ... up to twice the length 3/4 allows
        bra.s   .rec_fit
.rec_two:
        moveq   #TMPO24_Q0,%d0          | one beat (half of stock's two) ...
        move.l  #TMPO24_LEN,%d1         | ... while the loop is shorter than this
.rec_fit:
        cmp.l   24(%sp),%d1             | length is 31130..2^31-1, so this ends
        bhi.s   .rec_fitted             | limit above the length: bar count found
        add.l   %d0,%d0                 | else twice the bars
        add.l   %d1,%d1
        bra.s   .rec_fit
.rec_fitted:
        moveq   #64,%d1
        move.l  %d1,-(%sp)              | minimum length, as stock passes here
        move.l  %d0,-(%sp)              | bars x100
        move.l  %a2,-(%sp)
        jsr     (SET_SAMPLE_BARS).l     | stock's own grab with this bar count: BPMx24
        lea     12(%sp),%sp             | kept in 30..300 BPM, ratio table, AED:ATTR
        bra.s   .rec_stock              | project tempo from 0x114(%a2), as stock
.rec_off:
        move.l  24(%sp),%d0             | length in samples
        cmpi.l  #64,%d0
        ble.s   .rec_len_ok
        moveq   #64,%d0                 | d0 = min(length, 64)
.rec_len_ok:
        move.l  %d0,-(%sp)
        move.l  (TEMPO24).l,%d0
        move.l  %d0,-(%sp)
        move.l  %a2,-(%sp)
        jsr     (SET_SAMPLE_TEMPO).l    | sets 0x114 (bpm24), ratio table, bars, 0x128=0
        lea     12(%sp),%sp
        jmp     (0x40095f86).l          | skip set_tempo24, return cleanly
.rec_stock:
        tst.l   %d4                     | displaced
        beq.s   .rec_done               | displaced
        move.l  0x114(%a2),20(%sp)      | displaced
        jmp     (0x40095f78).l          | -> restore & jmp SET_TEMPO
.rec_done:
        jmp     (0x40095f86).l          | -> restore & rts

| Detour 2: 0x4000527a (10 bytes: movel 0x114(%a2),-(%sp); jsr 0x4009c708)
| Runs inside pickup_sync_tempo(track) with a1 = track, a2 = SampleSettings*.
pt_sync_tempo:
        move.l  %a1,%d0                 | track (0..7)
        bsr.w   pt_tmpo_mode
        moveq   #TMPO_OFF,%d1
        cmp.l   %d1,%d0
        bne.s   .sync_stock             | 4/4, 3/4, 2/4, 3/8: stock sets project tempo from the
                                        | loop's BPMx24, which pt_rec_tempo already set
        moveq   #64,%d0
        move.l  %d0,-(%sp)
        move.l  (TEMPO24).l,%d0
        move.l  %d0,-(%sp)
        move.l  %a2,-(%sp)
        jsr     (SET_SAMPLE_TEMPO).l    | align SampleSettings BPM & AED:ATTR to project tempo
        lea     8(%sp),%sp              | pop 2 of 3 args, keep 1 longword for caller cleanup
        jmp     (0x40005284).l          | skip jsr SET_TEMPO
.sync_stock:
        move.l  0x114(%a2),-(%sp)       | displaced
        jsr     (SET_TEMPO).l           | displaced
        jmp     (0x40005284).l

| Detour 3: 0x40006c92 (10 bytes: addal #0x800049fe,%a1; tstw (%a1); bnes 0x40006cb2)
| Runs every frame during Pickup playback/overdub before the abort-overdub check.
pt_dub_check:
        adda.l  #0x800049fe,%a1         | displaced
        tst.b   0x1c(%a5)               | live Page 2 slot E: raw TSTR == 0 (OFF)?
        beq.s   .dc_tstr_off            | yes -> skip nudge & bpm24 checks
        tst.w   (%a1)                   | displaced: tempo nudge == 0?
        bne.s   .dc_abort               | displaced: if != 0 -> abort
        jmp     (0x40006c9c).l          | continue to stock bpm24 + PTCH checks
.dc_tstr_off:
        jmp     (0x40006ca8).l          | skip nudge & bpm24, still check PTCH == 0x4000
.dc_abort:
        jmp     (0x40006cb2).l          | stock abort path ("P%d DUB ABORTED")

| Detour 4: 0x40007d9c (12 bytes: cmpl %d0,%d2; bnes +8; tstl %d1; bnes +4; moveb #2,%d1)
| Allow only raw track TSTR==OFF (0) to stay OFF; keep TSTR==AUTO (1) + buffer OFF clamped to NORM (2).
pt_tstr_clamp:
        cmp.l   %d0,%d2                 | machine == PICKUP (4)?
        bne.s   .tc_done
        tst.l   %d1                     | effective TSTR == 0?
        bne.s   .tc_done
        move.l  %a0,-(%sp)              | preserve live %a0 (used at 0x40007dc4)
        movea.l -72(%fp),%a0            | live Page 2 params pointer (loaded at 0x40007d7c)
        tst.b   0x1c(%a0)               | raw track TSTR == 0 (OFF)?
        movea.l (%sp)+,%a0              | restore %a0 (movea does not alter CCR flags)
        beq.s   .tc_done                | raw TSTR == OFF -> keep d1 = 0 (OFF)
        moveq   #2,%d1                  | raw TSTR == AUTO + buffer OFF -> stock clamp to NORM (2)
.tc_done:
        jmp     (0x40007da8).l

| Page 2 slot A formatter: void tmpo_fmt(char *buf, int raw)
tmpo_fmt:
        move.l  8(%sp),%d0
        moveq   #TMPO_OFF,%d1
        cmp.l   %d1,%d0
        bls.s   .tf_idx
        moveq   #0,%d0                  | out of range reads as stock 4/4
.tf_idx:
        lsl.l   #2,%d0                  | each word below is 4 bytes
        lea     .l_words(%pc),%a0
        adda.l  %d0,%a0
        move.l  %a0,8(%sp)
        jmp     (SPRINTF).l

.l_words:
        .asciz  "4/4"
        .asciz  "3/4"
        .asciz  "2/4"
        .asciz  "3/8"
        .asciz  "OFF"
        .balign 2
