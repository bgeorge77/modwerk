# Testing (rytm-emu, OS 1.74; not on a unit)
- Timing from the analog output at 120 BPM: own shifts, knob, both and early swing within 0.5 ms of the sum; early step 1 plays before the loop point; tracks out play straight.
- With plain swing, slide end points and live recording offsets equal stock's.
- Groove survives power off and on, on this build, stock and PF10; save and reload; FX CLEAR TRACK and its undo; new FX trigs; shifting the FX track; pattern clear and its undo.
- An old pattern is unchanged by opening SWING and playing.
- Pads, lights, clear, hold to clear all, undo in the three mark windows; accent on and off by level.
- Random key runs with RECORD, 32 of 14 s with PF10's modules. One found a TRIG held from before SWING opened staying held; fixed, that run and 11 others repeated.
- 0.1.2, knobs A and D on SWING, with PF13's modules: A equals LEVEL, D moves the swing or the held steps by 1/384 a step, both stop at their ends, B does nothing; timing within 0.5 ms; power off and on, here and on PF13; FX clear, pattern clear and their undo; 28 random key runs with RECORD that turn A and D often: no crash, one stopped at COPY PATTERN, as PF13 does with the same keys (an emulator limit).
- 0.1.3, key lights, with PF14's modules: each BANK glow on and off with its feature, with tracks out, with several at once, playing, in GRID REC, in CHRO, with another pattern picked; stock's red wins (MUTE mode, current and held bank); the bank lock's key still flashes; stock's paler colors (set by hand); SWING knobs, groove and clear checks repeated; idle visits 0.2 % below PF14; 16 random key runs with RECORD, results as with 0.1.2.
- Not tested: pattern paste (the emulator cannot finish one), SONG mode, external clock, how the colors look on real lights.
