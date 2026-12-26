# Testing (rytm-emu 2ac0f1f, 2026-12-25; not run on a unit)

RH01 = base 0a1bc0c4 + Chorus, Flanger, Phaser, Width, Wavefolder + LFO RND + Default RETRIG Length 0.4.0 + this module. Trial set = PF16's modules and base + this module (PF16 itself was rebuilt byte for byte first). Compared with the same images without it (RT04, PF16). Same results on both, project lock unchanged:

- Turns up and down at RATE 1/32, 1/24, 1/16, 1/80 and 1/1, from whole and odd LENs, to the shortest, to INF and back.
- Pushed turns equal the image without the module, not pushed, within one step.
- Two trigs with different RATEs held: each by its own.
- Knob E still sets RATE only. Knob D without the window changes no retrig.
- Played hits after turning: 3 at 1/24, 4 and 5 at 1/32, 5 at 1/40, 7 at 1/64, 9 at 1/80, as LEN / RATE says.
- Random keys with RECORD, knob D and its push, 8 runs each.
- Not tested: a real unit, the feel of the knob, song mode.

RH02 = RH01 with Default RETRIG Length 0.5.0; this module is unchanged. A trig at LEN 1.06 starts at 1/16 and knob D goes on to 1.50 and 1/8.

## 0.2.0 (OW04 = PF18's set + one-way LFOs + One-Press Retrig, 2026-12-26; not run on a unit)

- LEFT and RIGHT with the window up, opened by UP or DOWN: one hit a press, at RATE 1/40 and 1/64, repeating while kept down. Same LENs as knob D, and the two mix.
- With Negative Retrig: LEFT at one hit goes to -.750, on to -1.56, RIGHT back out.
- Two trigs held move together. Values are still there when the trig is opened again. An arrow let go after the trig, and one pressed before UP: nothing left over.
- Without the window, and with FUNC held, LEFT and RIGHT are stock's MICRO TIMING.
- Random keys with RECORD, arrows, UP, DOWN, RTRG and knobs on held trigs, 12 runs. Project lock unchanged.
