# Testing

Emulator only (rytm-emu, stock OS 1.74 plus the linked set). Nothing has run on a unit.

Checked on two sets: send-bus base with four send effects, LFO RND and Roll Repeat; and the plain base with the mixer alone.

- Boots, plays, no faults.
- PLAY MODE twice 0.2 s apart opens the page. One tap, or two taps 1.25 s apart, does not.
- Knobs A to H change LEV, AMP, PAN, DEL, REV and SEND of the right tracks. After leaving, stock's footer bar and AMP page show the new values.
- LEV calls the routine stock's LEVEL knob calls (0x400a7b12).
- Pair press: both, first only, second only; labels CH/OH, CH/--, --/OH.
- PLAY MODE, a page key and FX close the page. GLOBAL hides it and NO brings it back.
- No send effect: five rows, five dots, LEVEL stops at REV, no SEND read or write.

Not checkable in the emulator, to check on the unit:

- That LEV, AMP, PAN, DEL, REV and SEND are heard (the emulator's audio does not model track level).
- Knob feel: `COUNTS` and `ROW_COUNTS`.
- Double-press timing of PLAY MODE.
- Meters while a pattern plays.
