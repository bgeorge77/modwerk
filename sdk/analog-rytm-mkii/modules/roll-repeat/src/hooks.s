| SPDX-License-Identifier: GPL-3.0-or-later
| Where stock calls the module between two of its own instructions.

	.text
	.even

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

| 0x4009a7e2, stock's getter of the step a track plays: (track).
	.globl	roll_repeat_step_site
roll_repeat_step_site:
	jmp	roll_repeat_step

| 0x400b46a2, the recorder's call for the hit's track: d4 the track's number, d2 the step, d5 the
| micro timing, 24(fp) and 28(fp) those as they came, 8(fp) the recorder. d0 the track, as stock's.
	.globl	roll_repeat_record_site
roll_repeat_record_site:
	move.l	8(%sp),-(%sp)
	move.l	8(%sp),-(%sp)
	jsr	0x400ab29e
	addq.l	#8,%sp
	move.l	%d0,-(%sp)
	move.l	%d5,-(%sp)
	move.l	%d2,-(%sp)
	move.l	%sp,%d0
	move.l	28(%fp),-(%sp)
	move.l	24(%fp),-(%sp)
	move.l	%d4,-(%sp)
	move.l	8(%fp),-(%sp)
	move.l	%d0,-(%sp)
	jsr	roll_repeat_record
	lea	20(%sp),%sp
	move.l	(%sp)+,%d2
	move.l	(%sp)+,%d5
	move.l	(%sp)+,%d0
	rts

| Stock's handler of a new step in LIVE RECORDING. 0x400c7f3e: its step, for what it does to the
| selected track. For the loops over all tracks it is the counter's again (wipe_step), and the
| routines they call look each track's up.
	.globl	roll_repeat_handler_step
roll_repeat_handler_step:
	move.l	8(%sp),-(%sp)
	move.l	8(%sp),-(%sp)
	jsr	roll_repeat_counted
	move.l	%d0,wipe_step
	jsr	roll_repeat_heard
	addq.l	#8,%sp
	rts

| 0x400c8062, over move.l #0x400b0730,%d5
	.globl	roll_repeat_loop_held
roll_repeat_loop_held:
	move.l	wipe_step,%d2
	move.l	#roll_repeat_held,%d5
	rts

| 0x400c807a, over lea 0x400bfb6a,%a5
	.globl	roll_repeat_loop_locks
roll_repeat_loop_locks:
	lea	roll_repeat_locks,%a5
	rts

| 0x400c8080, over lea 0x400c2758,%a4
	.globl	roll_repeat_loop_wipe
roll_repeat_loop_wipe:
	lea	roll_repeat_wipe,%a4
	rts

| 0x400c81b0, over lea 0x400c2758,%fp
	.globl	roll_repeat_loop_clear
roll_repeat_loop_clear:
	move.l	wipe_step,%d2
	lea	roll_repeat_wipe,%fp
	rts

	.section .bss
	.even
wipe_step:
	.space	4

	.section .note.GNU-stack,"",@progbits
