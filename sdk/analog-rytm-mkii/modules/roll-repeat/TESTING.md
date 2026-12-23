# Roll Repeat testing

Version 0.1.0-experimental, 22 December 2026. rytm-emu only (`2ac0f1f`), booted from a build of this folder on Modwerk's plain base `1ff3ad57` and stock OS 1.74, compiled with m68k-linux-gnu GCC 13.3. **Nothing has run on a unit.**

"Same as without the roll" compares the steps each track plays, its step and loop counts, and where noted the trigs queued, against the same run without the trig key.

| Check | Result |
| --- | --- |
| TRIG 13, 14, 15, 16 on a 16-step pattern | 1, 2, 4 and 8 steps repeat, one step apart; back in time |
| 16, 15, 14, 13 added in one hold; 13 let go with 16 held | Each narrows inside the last; 16 takes over again |
| Page playback on page 2 of 32 steps, with 13, 15 and 16 | The page loop returns, same as without the roll |
| PAGE + NO during a roll | Ends the page loop, the roll goes on |
| Pattern lengths 3, 5, 12 and 64; tracks of 5, 12, 16, 7, 64 and 2 | Same as without the roll afterwards |
| Track speeds 2X to 1/8X | Expected step counts; back in time |
| A pad left out before a roll, and out and in during one | That track plays on; it joins again |
| 1:2, 2:2, 1ST, not 1ST and other A:B trigs, 50 steps after the roll | Same trigs queued as without the roll |
| A pattern with swing, 64-step tracks and advanced lengths | Swing kept in the roll; same trigs afterwards |
| Cued fill during a roll | Runs for as long as without the roll |
| STOP and a pattern change during a roll | The roll ends, the step lists are empty |
| GRID and LIVE RECORDING | The keys stay stock's |
| RECORD pressed during a roll, PAGE already let go | The roll ends, TRIG 13 places no trig |
| TRIG 13 pressed 60 ms after PAGE; PAGE let go first | Rolls; ends with the trig key |
| Lights | 13 to 16 dim purple with the page screen, the held one bright, off after PAGE |

Not tested: a unit, sound, micro timing and retrigs inside a roll, song mode, chains, MIDI clock, project load during a roll, the audio load, and other modules beside it.

## Nearest step and running light (RR03, 22 December 2026)

The same emulator, on Modwerk's send-bus base `9e3a63be` with Chorus, Flanger, Phaser and Wavefolder. The table's checks were run again and passed.

| Check | Result |
| --- | --- |
| TRIG 13 at 60, 90, 120, 170 and 200 BPM, at about ten points in a step each | Repeats the nearest step every time, one step apart |
| Running light: no roll, 13 and 14 held, page playback on page 2 of 4, STOP, PAGE let go | On the step heard; still on the repeated step with 13; red and purple return; off after STOP and PAGE |
| Each of the four effects selected, with 13 and 15 | Rolls; same trigs afterwards as without the roll |

An earlier build (RR02) ran on one Analog Rytm MKII: rolls work and leave out pads that are not green; TRIG 13 was hard to aim, which this build changes.

## Range loop (RR04, 22 December 2026)

rytm-emu, send-bus base `9e3a63be`, the four send effects and LFO RND 1.2.1, linked on RR03's lockfile. The roll checks above gave the same results as RR03. bg reports that RR03 works as intended on an Analog Rytm MKII; RR04 has not run on a unit.

| Check | Result |
| --- | --- |
| 5+8, 8+5, 5+7, 5+6, 14+16, 9+12, 1+16; page 2 of 32 steps; page playback on | The right steps loop; same as without the loop afterwards |
| Patterns of 12 and 8 steps with keys past the end | Stops at the last step; no loop when all of it is past the end |
| 10 added to 5+8, then 8 and 10 let go | Widens in place, stays, ends |
| Tracks of 5, 7, 12, 64 and 2 steps; speeds 2X to 1/8X | Each loops its own steps of the same stretch; same as without the loop afterwards |
| A pad left out before, and out and in during a loop | Plays on; joins again in step |
| 1:2, 2:2, 1ST and other conditions | Same trigs afterwards as without the loop |
| GRID, LIVE, RECORD during a loop, STOP, pattern change, a roll straight after | No loop in recording, no trig placed; loop ends; roll works |
| LFO RND on BD's FRQ in a 1 to 4 loop | A new value on each hit |
| BD with a retrig on every step or beat, rolled and not | The same trigs; main mix identical, analog voices one sample apart |


## Lighter audio block (RR05, 23 December 2026)

bg reports a crackling stutter on audio sent to the send effects as soon as a 1/4 roll is held, on an Analog Rytm MKII. RR05 is meant to fix that. **It has not run on a unit.** rytm-emu, RR04's set and lockfile, compared with RR04 on one pattern of eleven tracks, all sending.

| Check | Result |
| --- | --- |
| Instructions a block during a 1/4 roll | Mean 754 (RR04 2,179), most 1,301 (RR04 5,643). The block a key is pressed or let go in still does all tracks at once |
| Instructions a block with no roll | Mean 110 (RR04 410) |
| The PRE return with the processor slowed to 96M and 88M instructions a second | A 1/4 roll breaks up throughout on RR04, not on RR05. An occasional break at the busiest moments is left on both, with or without a roll |
| Every step prepared, pass and loop count, against RR04: 15, 14 and 13 in one hold; 15 and 16, and the range loop 5+8 with 10 added, on tracks of 2 to 64 steps at mixed speeds; pads out and in during a roll; rolls and a range at 300 BPM | The same, 5,966 steps |

A pattern change, STOP then PLAY, and FILL with RECORD pressed during a roll also gave the same steps and counts as RR04.

Not repeated from the tables above: conditional trigs, page playback and the lights.

## Range loop caught, not jumped to (RR08, 23 December 2026)

Emulator only, with the four send effects and LFO RND. "Pressed at" is the sounding step.

| Check | Result |
|---|---|
| 9 + 11 pressed at 5 | 5 6 7 8 9 10 11 9 10 11 |
| 4 + 9 pressed at 5, inside | 5 6 7 8 9 4 5 6 7 8 9 |
| 2 + 4 pressed at 5, already past | On to 16, 1 2 3 4 2 3 4 |
| 2 + 4 on page 2 of 32 steps | On to 32, round page 1, caught at 18 |
| Keys let go, STOP, PAGE or a roll before the loop is reached | Pattern unchanged; a roll takes over as usual |
| Tracks of 2 to 64 steps and all speeds | Each caught over the same stretch of time |
| After letting go: step, pass and loop count | Same as never having looped |
| Rolls 13 to 16, conditions, fills | Same steps as RR04 |

## Block work moved to ev_render_out (RR08, 23 December 2026)

On a unit, rolls and range loops clicked on each 16th in everything fed from the voices' digital copy (delay, send effects), not in the dry sound, and not in stock page loops. `ev_render_in` runs before stock reads the receive DMA's position (0x4011fb8e), which stands on a slot boundary at the interrupt. More than one frame (20.8 us) later stock takes the slot still being filled. With 0.1 us charged per cache miss (an assumed cost) in rytm-emu, the old build took a wrong slot at steps in a roll (12 jumps in 3.75 s, up to 37 us) and on nearly every step of a range loop (46 jumps), none without a roll; this build none (up to 1.9 us). Steps, pass and loop counts equal the same source on `ev_render_in` in nine scenarios (8,674 steps), 300 BPM included. Not run on a unit.

## Page loops in the header (RR09, 23 December 2026)

Emulator only, in the RR08 set.

| Check | Result |
|---|---|
| PAGE held, no loop, playing | No banner; stock header |
| PAGE + TRIG 1, held and after letting go | No banner; loop mark and 1 after the tempo |
| Pages 1, 2 and 4 | 1 2 and 4 in their places, 3 blank |
| First frame after PAGE goes down | No banner |
| FILTER page with page 1 looping | Same header |
| Stopped with a page loop | Stock header with the stop square |
| Rolls, FUNC loop, conditions, fills (all earlier cases) | Same output as RR08 |
