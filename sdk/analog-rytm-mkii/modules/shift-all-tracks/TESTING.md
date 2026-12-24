# Testing (rytm-emu, OS 1.74; not on a unit)

Image SA01: PF10's modules with Improved EFGH (as EG02) and this module. Lock identical to EG02's.

- FUNC + UP leaves the pattern byte for byte as stock's FUNC + RIGHT does when pressed on all 13 tracks in turn. The pattern had locks, conditions, micro timing, a mute, accent and slide, and track lengths of 16, 18 and 64.
- The opposite key restores every byte: 1, 3 and 16 steps, also with a Euclidean track and with retrigs on the FX track.
- Euclidean: pulses 1 5 9 13 move to 2 6 10 14 and back; 16 steps on a 16 step track is where it began.
- Improved EFGH's groove stays whole right after the shift, FX track 16 and 64 steps long, 1, 5 and 16 steps.
- Playing: all tracks change together; later repeats one step, earlier skips one (3 phases each way).
- Nothing shifts with recording off, in LIVE RECORDING, STEP RECORDING or CHROMATIC mode, or with a TRIG held. The ACCENT and SWING windows and the menus tried behave as without the module.
- Saved over power off and on, read back the same by this build and by PF10.
- 28 random key runs of 12 s with RECORD and these keys: all end playing.
- Not tested: a unit, SONG mode, external clock, a shift while a pad is held in recording.
