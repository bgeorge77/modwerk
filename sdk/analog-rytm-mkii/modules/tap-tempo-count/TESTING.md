# Tap Tempo Count testing

Version 0.1.0-experimental, 25 December 2026. rytm-emu only (`2ac0f1f`), linked after PF17's modules (TT01), compared with PF17. Not run on a unit.

- Taps at 40, 125, 140 and 280 BPM, loose taps, 20 taps in one hold, two holds, playing, with the mixer open: the tempo after every tap is PF17's, or within 3/120 BPM. PF17 differs from itself by up to 2/120 when the taps move by 0.4 ms.
- The TAP window at 3, 4, 7 and 16 taps.
- Random key runs with RECORD, full of FUNC + TEMPO: no crash, tap tempo still works after each.

Not tested: a unit, an external clock.
