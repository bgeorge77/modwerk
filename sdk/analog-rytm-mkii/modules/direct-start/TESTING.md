# Improved DIRECT START testing

Version 0.1.0-experimental, 24 December 2026. rytm-emu only (`2ac0f1f`) since the split from Bank Lock. The code before the split ran on one unit ("HUGELY improved from stock").

Images: PF09 (before the split), PS01 (PF09's set, split), DS01 (this mod with the send effects and LFO RND, no Bank Lock), NONE (DS01 without this mod, so stock timing).

| Check | Result |
|---|---|
| Picks at 12 points of a step with BANK held, and 12 through CHOOSE PTN, MIDI clock out on | PS01: same pattern, step, pulse, sequencer time and number of clock bytes as PF09, 24 of 24. DS01: the same pattern, step, pulse and clock bytes, 24 of 24 |
| The same with Bank Lock on | PS01 as PF09, 12 of 12 |
| Picks with a PAGE roll held, with a FUNC loop held, a second pick 10 and 25 ms later, STOP 25 ms later, a pick of the playing pattern: 6 points each | PS01's whole sequencer state equals PF09's, 36 of 36 |
| SEQUENTIAL, DIRECT JUMP, TEMP JUMP, 6 points each | PS01 and DS01 as stock. PF09 was a 16th ahead of stock in DIRECT JUMP for 3 of 6 points |
| Random key runs, RECORD included: PS01 10 runs, DS01 8 | No crash. Two DS01 runs end paused or stopped; NONE ends the same way on those keys |

From Bank Lock 0.1.0, same code:

| Check | Result |
|---|---|
| Stock, picks at 12 points in a step | Restart when the step counter next moves on, one pulse before the 16th sounds; a pick in the counter's first pulse waits a whole step |
| This build, picks in the counter's pulses 3 to 5 | As stock: same restart, same position 1 s later, same clock bytes |
| Picks in pulses 0 to 2 | Restart on the next pulse; 1 s later the pattern is exactly one step ahead of stock's, on the same pulse; the same number of clock bytes at the same times |
| Pick before the 16th sounds (pulse 0) | The old pattern's hit on that 16th does not sound; the new first step does |
| Pick of a pattern with another tempo | Clock goes straight to the new tempo, no gap, no doubled byte |
| With the lock on; through CHOOSE PTN | Same |
| A second pick 10 ms later, before the restart | Stock's timing for the second pattern, on the grid |
| A second pick 25 ms later, during the catch-up | The first restarts at once, the second on the next 16th, on the grid |
| STOP 15 to 35 ms after the pick | Stops; clock bytes as stock's; the clock setting is back |

Not tested: a unit since the split, pattern speeds other than 1x, an external clock (the code leaves it to stock), SONG mode.

## 0.2.0: repeat with FUNC held (25 December 2026, rytm-emu only)

Image DR02 = PF16 + this version and Bank Lock 0.2.1. ND02 = the same without this mod.

| Check | Result |
|---|---|
| Repeat with BANK held, through CHOOSE PTN, under Bank Lock | The first step sounds every 6.0 pulses, steps 2 on do not |
| FUNC let go at 12 points of a step | Always one last step 1, then step 2 a 16th later |
| Other TRIG keys tapped during it, 60 to 700 ms apart | The repeat moves to the new pattern, on its tempo |
| STOP, then PLAY with FUNC still down | Stops, and plays normally without a repeat |
| Plain picks, late picks, DIRECT JUMP, SEQUENTIAL, a PAGE roll, a catch loop without pattern select | As PF16 |
| Audio interrupt, instructions a block, patterns A01 to A03 | Not repeating: as PF16. Repeating: mean -0.2 to +1.0 %, dearest block -3.6 to +3.8 % against the same pattern playing; mean below the 1/16 PAGE roll |
| A knob turned during it | Keeps its value |
| 16 random key runs with RECORD | No crash; one ends silent, on PF16 too with the same keys |
| ND02 | FUNC + TRIG under a lock stays hidden from stock, as in PF16 |

Under a lock in DIRECT START, FUNC + two TRIG keys now picks the first key's pattern before the catch loop starts. At other pattern speeds the repeat follows the pattern's own step. Not tested: a unit, an external clock, chains, SONG mode.

0.2.2: the same, but with nothing to do it leaves the audio block after one test (3 instructions for 12, 0.01 points of a block for 0.10 in the emulator's load model). In WC14; four picks in DIRECT START, hits as in WC13. Not tested on a unit.
