# Testing Grit 0.2.0 (DBIT and RBIT, OS 1.74, Analog Rytm MKII)

Emulator only (rytm-emu); nothing on a unit. Old build: WC03.

- `tests/compare.c`: 243,840 blocks, the assembly equals the C reference.
- Sound, a WC03 kit at 95: the new build at 95 and 95 differs from the build before the split by at most 7 of 32,768 (2 with both at 0). Changing RBIT makes the same difference whatever DBIT is, and the other way round.
- Load, a drum with both sends: 580 instructions a block for DBIT alone, 591 for RBIT alone, 1,171 for both, as GRIT. 90 a block more than WC03 with both at 0.
- Step locks (0 and 127 included, five loops), scenes, performance by pad pressure, kit save and reload: both knobs.
- LFO: at None, RBIT and DBIT stay exact at either sign of DEP (WC03's word 0 moved by up to 66); the DST page and list show None as stock; on DIST:Delay Bits, DBIT moves and RBIT does not.
- Kits: GRIT 17, 95 and 79 saved by WC03 come back on both knobs, by power-off and by a kit reload. RBIT set to 0 stays 0 through a WIDTH change and a power-off.
- WIDTH locks from WC03 on three steps (TIME; VOL; TIME, HPF and VOL): moved and played as before. RBIT locks of 64 and 65, which look like old marks, are left alone; a step may lock WIDTH and RBIT together.
- 24 random key runs with RECORD: no fault, no freeze.

Older results, of the single knob:

# Testing (build GR03, OS 1.74, Analog Rytm MKII)

Set: Chorus, Flanger, Phaser, Wavefolder 0.1.0, LFO RND 1.2.1, Grit. GR00 below is the same set without Grit.

## GR03: the crush in assembly, the same sound

- `tests/compare.c`, run as ColdFire code in qemu: 243,840 blocks at every GRIT value and level, full scale and silence included. Output and state identical to the C of GR02. Four deliberate faults in the assembly were all caught.
- Emulator, extra instructions over GR00 in the full pattern (GR02 in brackets): 38.6 M (63.0 M) at 11, 36.7 M (60.9 M) at 19, 34.4 M (58.2 M) at 31, 27.3 M (48.2 M) at 127, of 4,000 M. About 40 % less. Nothing extra at 0 beyond reading the knob.
- Emulator, repeated on GR03: scene, performance and step locks, kit save and reload read the same as on GR02 at every sample; GRIT 0 beside GR00 as below; one hit at 31 to 42 and at 127 gives the same return levels and hold rates as GR02.
- Not repeated on GR03: LFO on GRIT, power-off, PRE and POST, knob sweeps. None of that code changed except the crush, which is compared above.
- Unit: GR03 not run yet. An earlier GRIT build on the owner's MKII: dearest block per half second about 83.5 % with SEND and GRIT off, about 86.7 % with GRIT at full, so about 3 points; 93 to 98 % with SEND in use as well.

# GR02

Changes since GR01, after an independent review
- GRIT is an LFO destination (site 0x401c5650).
- The level error at the top of the knob is gone: up to -1.8 dB at 127 before, under 0.01 dB now, against an exact quantiser.
- The crush loop is about a third lighter.
- The first use after a boot no longer drops up to 0.5 ms.
- The left shift of a negative value is gone.

Host test of the same C code
- Hold rates 26.0, 10.8, 4.5 and 1.9 kHz at 32, 64, 96 and 127. A fading tail ends in silence.
- 406,400 fuzzed blocks, full scale included: UBSan and ASan clean. Largest deviation beyond the step itself about 0.03 % of the level, from the 15-bit scale.

Emulator (rytm-emu), GR02
- Scenes: kit 12, scene 1 = 104, scene 2 = 46; on, off and switched repeatedly, always back to 12.
- Performance: follows pad pressure up and down, back to 12 at pressure 0.
- Step locks 127, 0, 58, 127 on steps 1, 5, 9, 13, the same on every loop.
- Kit save, change, reload: value, scene and performance locks come back.
- LFO: DIST:Grit listed; a triangle moves GRIT around its set value. COMP:Threshold saved with GR01 still reads THR under GR02.
- GRIT 0 beside GR00, one hit: delay returns bit-identical, reverb within 1 LSB of 16 bits (stock against itself: up to 3).
- Full pattern, send effect, delay, reverb: no fault, no missed audio interrupt. Extra instructions over GR00: 0.03 % at 0, 1.6 % at 11, 1.5 % at 19, 1.2 % at 127 (GR01: 2.4 % at 11, 2.2 % at 19).

- Knob sweeps in a tail: never more than 2 LSB above the clean peak; back at 0 the last second is identical to a run without sweeps.
- DEL and REV on PRE and POST, all four pairs: the crushed return follows its switch, the unused pair is exactly 0.
- GRIT 22 came back after a power-off and a cold boot.
- Loudest returns run: the full pattern, about -12 dBFS. Full scale is covered by the host fuzz only.

Emulator, GR01 only
- Lock removal, returns up to -4.5 dBFS, the four send effect pages, LFO RND, a 59 s run.

Same on stock's AMT
- A pad hit within a fraction of a second of a fast turn leaves the sound on an earlier value.
- Loading a kit does not refresh the sound until the next hit.

Only a real unit can show
- Real processor load: the emulator counts instructions, not cycles.
- How it sounds, and whether the crushed noise floor is audible at high settings.

0.2.1: the same sound code. With both knobs at 0 it leaves the audio block after one test (0.04 points of a block for 0.11 in the emulator's load model). In WC14, emulator only.
