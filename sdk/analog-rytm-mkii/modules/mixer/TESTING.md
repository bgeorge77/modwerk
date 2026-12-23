# Testing

Emulator only (rytm-emu, stock OS 1.74 plus the linked set). Nothing has run on a unit.

Checked on two sets: send-bus base with four send effects, LFO RND and Roll Repeat; and the plain base with the mixer alone.

- Boots, plays, no faults.
- PLAY MODE twice 0.2 s apart opens the page. One tap, or two taps 1.25 s apart, does not.
- Knobs A to H change LEV, AMP, PAN, DEL, REV and SEND of the right tracks. After leaving, stock's footer bar and AMP page show the new values.
- LEV calls the routine stock's LEVEL knob calls (0x400a7b12).
- Pair press: both, first only, second only; labels CH/OH, CH/--, --/OH. One click is one step, also when the knob slips 3 counts during the push; a push with a 24-count turn turns and does not step.
- Pairs draw two small faders with the two tracks' own values.
- Trig blink: stock's pad flash counts (3, 2, 1 after a trig) were read while a pattern played, and with the meter forced to 0 in a test build the dot showed on the trigged tracks only. A really silent track could not be made in the emulator.
- Linked with Roll Repeat RR09: both boot and play; the mixer draws rows 9 to 54 only, so RR09's header is not drawn over. The page-loop mark itself was not brought up in these runs.
- PLAY MODE, a page key and FX close the page. GLOBAL hides it and NO brings it back.
- No send effect: five rows, five dots, LEVEL stops at REV, no SEND read or write.

On a unit (bg, MX01, 23 December 2026, reported): the page works; a pair's click needed several pushes, which `CLICK_SLACK` is meant to cure (not yet confirmed on the unit).

Not checkable in the emulator, to check on the unit:

- That LEV, AMP, PAN, DEL, REV and SEND are heard (the emulator's audio does not model track level).
- Knob feel: `COUNTS` and `ROW_COUNTS`.
- Double-press timing of PLAY MODE.
- Meters while a pattern plays.
