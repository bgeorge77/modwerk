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

	.section .note.GNU-stack,"",@progbits
