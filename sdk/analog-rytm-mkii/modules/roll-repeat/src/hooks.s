| SPDX-License-Identifier: GPL-3.0-or-later
| Where speed.c takes the place of stock's clock.

	.text
	.even

| 0x40121570, the end of the audio block: stock asks for its sync source here.
	.globl	speed_clock_site
	.balign	16
speed_clock_site:
	move.l	0x40287ffc,%d0			| TEMPO_AT
	move.l	%d0,speed_tempo
	moveq	#4,%d0				| SPEED_OWN: stock's clock
	cmp.l	speed_now,%d0
	jne	3f
	jsr	0x4009e4b8
	jmp	0x40121576
3:	jsr	speed_clock
	tst.l	%d0
	jne	1f
	jsr	0x4009e4b8
	jmp	0x40121576
1:	jmp	0x40121676

| 0x4004ccc4, the end of stock's rebuilding of every track's step list: its last instructions.
	.globl	roll_repeat_lists_site
roll_repeat_lists_site:
	jsr	roll_repeat_wake
	movem.l	(%sp),%d2-%d4/%a2-%a4
	lea	24(%sp),%sp
	rts

| 0x4009c02a, the start of stock's preparing of every track's first event for PLAY: its first two
| instructions.
	.globl	roll_repeat_prepare_first
roll_repeat_prepare_first:
	jsr	roll_repeat_settle
	lea	-52(%sp),%sp
	movem.l	%d2-%d7/%a2-%a6,(%sp)
	jmp	0x4009c032

| 0x40099aee and 0x40099b30, the beat's interrupt: stock tests what is left of the pulse and
| of its quarter.
	.globl	speed_whole_site
speed_whole_site:
	jsr	speed_whole_beat
	tst.l	%d0
	rts

	.globl	speed_quarter_site
speed_quarter_site:
	jsr	speed_quarter_beat
	tst.l	%d0
	rts

| 0x4009b0e6, the start of the sequencer's interrupt, all registers saved: stock's test and branch.
	.globl	speed_pulse_site
speed_pulse_site:
	jsr	speed_pulse
	tst.l	%d0
	jeq	2f
	tst.l	0x405c8b28
	jne	1f
	jmp	0x4009b0ee
1:	jmp	0x4009b11e
2:	jmp	0x4009c00a

| 0x4009a268 and 0x4009a688, PLAY: stock's store of the first countdown.
	.globl	speed_play_d1
speed_play_d1:
	move.l	%d1,-(%sp)
	jsr	speed_play
	move.l	(%sp)+,%d1
	rts

	.globl	speed_play_d6
speed_play_d6:
	move.l	%d6,-(%sp)
	jsr	speed_play
	addq.l	#4,%sp
	rts

| Where the audio engine reads the tempo for the sequencer's events: which begin in this block
| (0x4011fe88), a retrig's first wait (0x4012047a), and the block's step for retrigs and
| note lengths (0x40120b80).
	.globl	speed_tempo_d0
speed_tempo_d0:
	move.l	speed_tempo,%d0
	rts

	.globl	speed_tempo_sub_d0
speed_tempo_sub_d0:
	sub.l	speed_tempo,%d0
	rts

	.globl	speed_tempo_d2
speed_tempo_d2:
	move.l	speed_tempo,%d2
	rts

	.section .note.GNU-stack,"",@progbits
