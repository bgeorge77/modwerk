# Bank Lock testing

Version 0.1.0-experimental, 23 December 2026. rytm-emu only (`2ac0f1f`), build BL04 (the earlier builds' tests run again on it, same results but where the design changed): Modwerk's send-bus base `9e3a63be`, Chorus, Flanger, Phaser, Wavefolder and LFO RND 1.2.1, linked on RR08's lockfile, compiled with m68k-linux-gnu GCC 13.3. Keys were scripted; results read from the key lights, the screen and the mod's state. **Nothing has run on a unit.**

| Check | Result |
| --- | --- |
| Double tap on BANK A, B, D, E, H | Locked, no CHOOSE PTN window; still locked after 30 s |
| Presses 100, 300 and 450 ms apart | Locked |
| Presses 600 ms apart; BANK A then BANK B | Stock: not locked |
| Third quick tap | Stays locked |
| Picks A02, BANK B, B03, BANK A, A04 | Each pattern chosen, lock kept |
| NO | Lock ends; a TRIG key then selects its track, pattern unchanged |
| NO, then a tap; NO, then a double tap on BANK B | CHOOSE PTN as on stock; locked on B |
| FUNC + BANK C; FUNC + BANK A, either key let go first | Mode changes (C); lock kept |
| FIXED VELOCITY, GLOBAL, TEMPO, trig mutes, mode message, then NO | The window closes, lock kept; a second NO ends it |
| PLAY, a pick, STOP; RECORD, PAGE, MUTE | Lock kept; the pattern changes |
| NO with a TRIG key held | Lock ends |
| CHAIN + NO, FUNC + NO | Stock's; lock kept |

| Presses 500 and 600 ms apart | Stock: not locked |
| Two patterns chained (TRIG 2 held, TRIG 3), and with the CHAIN key, then NO | Chain made as on stock; lock kept until NO |
| SONG mode key, a pick, NO | Lock kept, then ends |
| GRID RECORDING: double tap, NO, TRIG 6 | Locks; after NO the key places a trig |
| LIVE RECORDING: double tap, a pick, NO | Locks, ends |
| Playing in DIRECT START, DIRECT JUMP and TEMP JUMP, with picks | Patterns change; lock kept |
| NO with another BANK key held; double tap with NO held | Lock ends; locks |
| FUNC held for both taps; FUNC pressed between the taps | Stock: not locked |
| Double tap with GLOBAL or FIXED VELOCITY open | Locks (CHOOSE PTN opens over them on stock too) |
| Tap, a pick, tap | Stock: not locked |
| FILL, FX, PLAY MODE, the save kit screen (FUNC + TRK, NO) while locked | Lock kept |

| Double tap while locked; then TRIG 5 | Lock ends; the key selects its track |
| Tap, tap and hold 1.5 s with a pick, locked before or not | The pattern is chosen; normal after the release, no CHOOSE PTN |
| Second tap held 250 ms; 400 ms | Locks; does not |
| Locked on A: tap B; tap B twice; tap B then A | Locked on B; lock ends; locked on A |
| Double tap out, double tap in again | Locked |
| FUNC pressed while the second tap of a double tap out is down | Lock ends |
| BANK key's light, sampled every 100 ms | 200 ms dark, 200 ms lit while locked; steady after NO or a double tap; moves with the bank |
| A08 held with A09, then A01; the same with BANK held on the same build | Chain A08 A09, then A01 A09: the same both ways |
| CHAIN + RIGHT once, twice, three times, then A01 | A08 A01 A09; A08 A01; A08 A09 A01 |

DIRECT START, playing, with MIDI clock out on, against stock on the same patterns:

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

An independent review of the source against the OS found no fault in the offsets, the replayed release or the return values. From it: the key handler now runs before other mods' (order 2), the view pointer is checked before each use, and the NO that ends the lock is taken with its release.

Cost: nothing runs in the audio interrupt. From the compiled code, about 4 instructions a UI tick (20 a second) unlocked and about 14 locked, about 12 a key event, and about 10 more for a key that reaches pattern select.

Not tested: a unit, DIRECT START on an external clock (the code leaves it to stock) or at pattern speeds other than 1x, the independent review (it read BL02; the DIRECT START code is newer), how the flashing looks on the real key, the feel of the half-second limit, a project load while locked (rytm-emu hangs on LOAD PROJECT with this card image, with or without the mod), the kit menu, other modules beside it.

Build PF03 (24 December 2026, rytm-emu only), in one set with Roll Repeat RR18, Mixer MX06, Fill Rec FR04, Quick Trig Conditions 0.2.0 and the private LFO RND copy:

| Check | Result |
|---|---|
| Lock on, FUNC + TRIG 5 + TRIG 8, in SEQUENTIAL, DIRECT START, DIRECT JUMP, TEMP JUMP | Steps 5 to 8 loop, the pattern stays (before this change DIRECT START and DIRECT JUMP went to pattern 5) |
| TRIG 3 alone after it | Picks pattern 3 |
| DIRECT START picks at 6 points of a step, bare, with a roll held, with a FUNC loop held | Same position as BL04 every time; the roll or loop ends with the old pattern |

Builds PF04 (old base 9e3a63be) and PF05 (base 0a1bc0c4 with GAIN STAGES), 24 December 2026, rytm-emu only: the stale TRIG key fix (README).

Random key runs of 20 s with PLAY and STOP among the keys had left the transport dead on BL04 (seeds 1, 2, 8), PF02 and PF03 (seed 2 from a playing pattern, seed 34 under DIRECT START): PatternSelectionView still in select mode, no BANK held, a bit left in its held TRIG list (view + 128), so PLAY never reached the transport's key routine (0x40041734: 0 visits). On PF04 and PF05 the same seeds (1, 2, 8, 3 playing; 34, 31, 32, 33 in DIRECT START) all end playing and answering. The PF03 table above was rerun on PF05 with the same results.

Build BL05 (24 December 2026, rytm-emu only): the bank lock alone again, with the two changes above, linked with SF01's Chorus, Flanger and Phaser and SF02's WIDTH in place of the packaged effects (old bus, layout as RR08's).

| Check | Result |
|---|---|
| The 100 key checks of BL04 | Same results |
| Lock on, DIRECT START, playing: FUNC + TRIG 5, FUNC + TRIG 8, then TRIG 3 alone | The pattern stays, then goes to pattern 3 (BL04 went to 5, then 8) |
| DIRECT START picks at 4 points of a step, MIDI clock on | Same positions as BL04, no clock byte lost |
| SEND FX page, each of the five effects chosen, playing | CHORUS, FLANGER, PHASER, WIDTH, WAVEFOLDER show; no fault |

The stale TRIG key was not reproduced on this build's own: random key runs written for it froze rytm-emu's UI on stock too (CLEAR PATTERN with this card image), so that change rests on the PF04 and PF05 runs above.
