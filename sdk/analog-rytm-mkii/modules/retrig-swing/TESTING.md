# Testing (rytm-emu 2ac0f1f, 2026-12-25; not run on a unit)

QS01 = PF17's modules and base + this module. Same project lock as PF17. Hits read from the engine itself, in clock units.

- 11 rolls at once (LEN 1 to 16 steps, RATE 1/8 to 1/80, triplets) at 50, 57 and 75 %: every hit where expected, same number of hits as stock.
- 11 rolls at 1/80 from the same step. SWING grooves with late and early steps. Micro timing. Pattern speed 2x and 3/4x. LEN INF, LEN running into the next trig, ADVANCED track lengths 7 and 5.
- Box unchecked: 147 hits, the same times as PF17.
- Pad rolls, played and live recorded: same hit times and the same recorded pattern as PF17. A pad roll over a running trig roll takes over and hands back as on PF17.
- LEFT and RIGHT while rolls play: the roll goes straight and swings again from the next hits.
- Unchecked, power off, PF17 started on the same card, power off, QS01 again: still unchecked.
- Audio block cost against PF17: idle within 0.1 %. Eleven different rolls swinging: mean +0.3 %, peak +2.3 %. Eleven rolls at 1/80: mean +0.7 %, peak +0.8 %.
- 16 random key runs with RECORD, RTRG, the SWING window and the menu row: no crash. The six that ended silent or nearly so end the same way on PF17.
- Patched sites: no overlap with any library module or stock branch found.
- Not tested: a real unit, its CPU load, SONG mode, external clock.

0.1.1 only rewords the menu row, from QUANT RTRG SWING to QUANT RTRG TO SWING. Linked on PF17's set (QS02, not sent out): the row selected and not, YES, LEFT, RIGHT, and the 11 rolls at 50, 57 and 75 % again.

0.1.2 leaves Negative Retrig's run-ups alone: they are already spaced evenly back from the swung trig.
