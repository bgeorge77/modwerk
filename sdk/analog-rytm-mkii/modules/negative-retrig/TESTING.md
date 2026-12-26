# Testing

Emulator only (rytm-emu), not yet on a unit. Scripts are in the project's negative-retrig/tests folder.
Hits were read as the sequencer's level writes against its musical clock.

- Hit times and levels: LEN -1/32 to -1/1, RATE 1/16 to 1/80, VEL -100 to +127.
- Track VEL lowered, VEL lock on the trig.
- Earlier trigs, trigs side by side, nudged and swung trigs, a run-up into step 1.
- Conditions 1:2, 2:2, 1ST, PRE and their opposites, probability on trig and track.
- Track speed 2x and 1/2x, a 12-step track, Euclid, pattern change, STOP and PLAY, pause,
  page loop, FUNC loop, page roll.
- Knobs D, E, H, A and UP, DOWN on both sides of zero.
- Copy and paste of a trig, power off and on.
- A demo pattern and a random pattern of ordinary retrigs play the same as without the module.
- Random keys, RECORD included, over patterns full of negative trigs.

0.1.1 (tests/v011), against 0.1.0 in the same set of modules:

- Random patterns, two to six picks at random moments, last bar against plain playing:
  0.1.0 loses run-ups in 5 of 7 DIRECT START and 5 of 7 DIRECT JUMP runs, 0.1.1 in 0 of 20.
- Two-hit flams on nudged trigs, 12 picks a run: 0.1.0 has a flam that runs on (up to 67
  hits) in 6 of 6 DIRECT JUMP and 2 of 6 DIRECT START runs, 0.1.1 in none.
- No retrig starts later than its LEN any more, in any pattern mode.
- 230 s on 12 tracks, over the point where the clock wraps: no run-up lost.
- The checks above on levels, nudges, conditions and speeds give the same output as 0.1.0.
