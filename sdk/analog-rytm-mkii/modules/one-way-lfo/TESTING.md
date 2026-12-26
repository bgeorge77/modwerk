# One-Way LFO testing

Version 0.1.0-experimental, 26 December 2026. rytm-emu only (JIT off for the measurements), linked after PF18's modules (OW01), compared with PF18. Not run on a unit.

- Every LFO output for 700 ms, DEP above and below 0: TRI+, SQR+, SAW+ within 1 of the formula at a depth of 8190, SIN+ within 6 (stock's SIN is within 10). None crosses the knob's value. Stock's waves match their formulas, and end where PF18's do in ONE and HALF, both directions.
- MOD FREE, TRIG, HOLD, ONE, HALF; FAD in and out; SPH; RND+ with slew.
- Cost, all 13 LFOs, instructions a block for the whole LFO routine: TRI 1872, SIN 2111 as PF18; RND 2019 (PF18 1954); TRI+ 1832, SIN+ 2211, SQR+ 1862, SAW+ 1836, RND+ 2060.
- WAV on a voice track and the FX track, locked on a trig (both ways: stock wave locked over a one-way one and the reverse), kit save and reload, power off and on, the same project in PF18 (WAV shown as RND) and back.
- 32 random key and knob runs with RECORD and the LFO pages: no crash.

Not tested: a unit, by ear, scenes and performance macros on WAV, MIDI CC, beside Improved Modulation.
