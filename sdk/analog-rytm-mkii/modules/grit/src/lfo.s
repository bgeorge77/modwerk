| SPDX-License-Identifier: GPL-3.0-or-later
| Stock's LFO routine (0x4009e7fc, audio interrupt) adds each track's LFO to the engine word its destination names. None
| is destination 0, so an LFO set to None moves word 0 of its track, which no stock parameter uses. On the FX track
| that word is RBIT: the LFO leaves it alone. jmp from 0x4009eb0e.
| d0 the word to store, d4 its index from a1, d3 tested next by stock.

        .text
        .balign 4
        .global grit_lfo_store
grit_lfo_store:
        cmp.l   #2326+12*42,%d4         | the FX track's word 0
        jeq     1f
        move.w  %d0,(%a1,%d4.l*2)       | displaced
1:      tst.l   %d3                     | displaced
        jmp     0x4009eb14
