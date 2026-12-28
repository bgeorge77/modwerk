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

Header with a kit name (source after RR09, 23 December 2026, emulator): RR09 kept stock's header whenever the title reached column 52, and stock shows the kit's name there a few seconds after a page key, so the mark was mostly missing. Now the name is cut (K001:RYTMLINE shows K001:RYTMLI), with the mark and pages beside the tempo, PAGE held or not. VELOCITY and ATTACK TIME fit whole while their knobs turn. All earlier cases give RR09's output.

## Dice in the header (RR11, 23 December 2026)

Emulator only. Replaces RR09's and RR10's loop mark and digits; the tempo box and the title no longer change.

| Check | Result |
|---|---|
| All four pages; 1 and 2; 3; 1, 2 and 4 | Those dice at columns 113 to 119, rows 1 to 7; the rest of the header stock's |
| Kit name in the title, a knob's name while turning, FILTER page | Title whole, dice shown |
| PAGE held | No banner |
| No loop; stopped with a loop | Stock header |
| Rolls, FUNC loop, conditions, fills | Same steps as RR10 |

## Digits in a black corner, page lights (RR12, 23 December 2026)

Emulator only. Replaces RR11's dice.

| Check | Result |
|---|---|
| All four pages; 1 and 2; 3; 1, 2 and 4 | Columns 112 to 127 black, those digits white, play arrow white; tempo and title stock's |
| No loop; stopped with a loop | Stock header |
| PAGE held: TRIG 1 to 4 | 0x38 light yellow; 0x1f green once chosen, also when stopped |
| Lights sampled every 3 to 4 units from PAGE down and from a page key's press | Never stock's red (0x08, 0x0f) |
| TRIG 13 to 16 under PAGE; a held roll key | 0x58; 0x5f |
| Rolls, FUNC loop, conditions, fills | Same steps as RR11 |

## Tiny digits with a pixel under looping pages (RR13, 23 December 2026)

Emulator only. Replaces RR12's black corner; the lights are RR12's.

| Check | Result |
|---|---|
| All four pages; 1 and 2; 3; 1, 2 and 4 | Columns 112 to 127, rows 1 to 7 black; 1 2 3 4 white in rows 2 to 4; a white pixel in row 6 under those pages; rows 0 and 8 white |
| Kit name, a knob's name while turning | Title and tempo stock's |
| No loop; stopped with a loop | Stock header |
| Rolls, FUNC loop, conditions, fills | Same output as RR12 |

## 1 2 3 4 whenever PAGE is held (RR14, 23 December 2026)

Emulator only.

| Check | Result |
|---|---|
| PAGE held, no page chosen, playing and stopped | Strip with 1 2 3 4, no pixels, no banner |
| PAGE let go, none chosen | Stock header, with its play or stop mark |
| Pages 1 and 2 chosen, PAGE let go | Strip stays with pixels under 1 and 2 |
| Both unchosen under PAGE, then let go | Pixels go at once; stock header on letting go |
| Stopped, page 3 chosen, PAGE let go | Strip stays with a pixel under 3 |
| Rolls, FUNC loop, conditions, fills | Same output as RR13 |

## Audit: fixes and processor cost (RR15, 24 December 2026)

A second reviewer read the source cold. Emulator only; instruction counts are for `roll_repeat_block`, once an audio block (1,500 blocks a second), counted from its first instruction to its return.

| Instructions a block | RR14 | RR15 |
|---|---|---|
| No roll | 103 | 106 |
| Roll or range held, usual block | 735 to 753 | 542 to 557 |
| Roll or range held, mean | 757 to 793 | 545 to 586 |
| Block of a roll key's press, 16 or 64 steps | 4,734 to 5,761 | 4,698 to 5,621 |
| Block a 12-step range is caught | 8,395 | 8,142 |
| Heaviest found: 16-step range, 64-step tracks at seven speeds | 18,927 | 17,644 |
| Header strip, a screen frame (UI thread) | 4,755 | 2,556 |
| Tick, UI thread, 20 a second: idle, PAGE held, range | 375, 1,275, 2,568 | 383, 1,342, 2,576 |

Changed:

- A rolling track whose counter has not moved is left alone; the list is rewritten only when the counter wraps or is cut, not on every step; page counts are worked out without a loop; the header's pixels go straight into the bitmap.
- State left by a roll or range that no track took (every pad left out) is cleared, and a project load clears the range too.
- A missed key release hands over to a roll key still held, as a seen one does.
- The page lights are not put on after a key that closed stock's PAGE screen. No pattern playing is guarded where the lists and page colours are read. The view's table is copied once.

| Check | Result |
|---|---|
| Rolls, FUNC loop, catch, conditions, fills, lengths, speeds (suite, suite2, s3, cr, rg, catch) | Same steps as RR14. One trace line differs by when it was sampled, within a block of the key press |
| The eleven PAGE screens of RR14 | Same pixels |
| Lights: PAGE held, pages chosen, roll held, range, after STOP, after PAGE let go | Same as RR14; the page keys go dark within 90 ms of PAGE up |
| Roll keys let go in odd orders (16, 15, 13 down; 16, 15, 13 up) | Pattern ends where it would have been |
| Range, STOP, PLAY, range again | Second range caught and looped |
| Every pad left out, range, pads back, range again | Second range caught, not jumped to |

Not tested: a project load during a roll or range; the same pattern chosen again during a roll; external MIDI clock; FUNC + two trigs inside a menu. Only a unit can show whether the heaviest press block is heard.

## Trig lights given back after a range (RR16, 24 December 2026)

Found by the combined test: in pattern select (BANK held, or bank lock), RR15 left all 16 trig keys dark after a FUNC range. Emulator only.

| Check | Result |
|---|---|
| BANK A held, FUNC + TRIG 5 + TRIG 8, let go | Keys outside the range stay red throughout; 5 to 8 purple with the running light; all 16 as before once it ends |
| Range in the normal view, sampled every 62 ms; PAGE held during a range | Same lights as RR15 |
| Rolls, FUNC loop, catch, conditions, fills (suite, suite2, s3, cr, rg, catch) | Same output as RR15 |

## Brighter lights, knobs during a roll (RR17, 24 December 2026)

bg on the unit with RR16: the display works; the green page keys and TRIG 13 to 16 looked faint. Green was already the palette's brightest (0x1f), so the yellow went down (0x38 to 0x34) and the purple up (0x58 to 0x5c). Emulator only.

| Check | Result |
|---|---|
| PAGE + TRIG 13, 15 or 16 held on TRIG, SRC, FLTR and LFO, all nine knobs turned | Every track's steps the same as without turning; pattern ends where it would have been |
| Knobs under PAGE + roll, FLTR | Values change as without a roll; the title shows the parameter; the 1 2 3 4 strip stays |
| Rolls, FUNC loop, catch, conditions, fills | Same output as RR16 but for the two colours |

## Page keys under PAGE (RR18, 24 December 2026)

bg on the unit: with PAGE held on FLTR, SRC did not open SRC, it only left PAGE. Stock 1.74 does the same in the emulator: its PAGE screen takes the six page keys and closes. The PAGE screen's key routine now passes them on to the page underneath. Emulator only.

| Check | Result |
|---|---|
| PAGE held on FLTR, then each of TRIG, SRC, SMPL, FLTR, AMP, LFO | The page opens, drawn as without PAGE; the 1 2 3 4 strip and the PAGE lights stay |
| AMP twice under PAGE | The page behind AMP, as without PAGE |
| 1/4 roll held, SRC, LFO, a knob turned | Every track's steps the same as with no page key; pattern ends where it would have been |
| Roll started after a page key; a page chosen after a page key | Rolls; the page key lights green |
| Rolls, FUNC loop, catch, conditions, fills, range lights in pattern select | Same output as RR17 |

## Reminder and tappable pads (RR19, 0.2.0, 24 December 2026)

rytm-emu (`2ac0f1f`) only, on the send-bus base `0a1bc0c4` with bg's send effects and LFO RND, and in PF09's set. **Not run on a unit.** Lockfile identical to PF09's.

| Check | Result |
| --- | --- |
| FUNC held: playing, stopped, GRID REC, MUTE mode, mixer open, a BANK key held, SWING and TRIG MUTES windows | Purple only while playing over a page; each key gets its colour back |
| Catch loop: pads and FX tapped out and in, before and after FUNC is let go, in MUTE mode, under a held BANK key | Green and unlit follow; the track leaves and joins the loop; pads get stock's lights back |
| FUNC + two TRIG keys in the TRIG MUTES, ACCENT, SWING, SLIDE and SCALE windows | Same screen and TRIG lights as stock, no loop |
| Tapped pad: analog voices recorded, selected track | Sample for sample as without the tap; the selection stays. FUNC + pad alone is stock's |
| Page loop on, catch loop waiting or running, a pad tapped out, back in, all out | Lists right during and after |
| PAGE pressed during a catch loop | Stock's PAGE screen, the loop goes on, pads go on switching |
| 15 roll, loop, page and STOP/RECORD/pattern change scenarios against RR18's source on the same base, at two times each | Same sequencer state and step lists |
| Random keys with RECORD: 19 runs alone (13 of them loop-heavy) and 16 in PF09's set (13 loop-heavy) | No CPU exception; the unit goes on playing and answering, except where stock 1.74 in the emulator stops at the same keys (a pattern copy or paste box) |

Includes the faster page list from the efficiency review.

## 1/32 to 1/4 and TRIG 12 triplets (RR20, 25 December 2026)

rytm-emu `2ac0f1f`, base `0a1bc0c4`, stock 1.74 at 120 BPM. The times are those of the events the audio block plays, in pulses (6 a step). Not run on a unit.

| Check | Result |
| --- | --- |
| 1/32, 1/48, 1/24, 1/12, 1/6 held for a bar | Every hit on its grid to the unit of stock's clock; swing of 0.84 pulse becomes 0.56 in triplets |
| Random holds of PAGE, TRIG 12 to 16, 2 s, then 1 s more: demo pattern, over the pattern's end, all 13 tracks full, random micro timing, conditions, 13 lengths and speeds | About 60 runs: the events afterwards, step, pass and loop counts, cued fills and speeds as without the roll. Exception: a track at 1/4X with a micro timed step can miss the one step that was due as the key went up |
| PRE, !PRE, NEI, !NEI | Can differ after a roll, as they look at the last hit |
| Pattern change in a 1/32, 1/48 and 1/12 roll | Hits go on to the last pulse of the old pattern, the new one starts in time, step lists put back |
| STOP and PLAY in a roll | As without |
| FUNC loops, page loops, RECORD, MUTE, BANK during them | Same as RR19 |
| Random keys with RECORD, 14 s | 16 runs, no exception; one ends in the emulator's own frozen screen, as stock does with the same keys |
| Audio block, all 13 tracks full, instructions | Dearest 63,848 without a roll, 63,615 at 1/16, 63,811 at 1/32 and 1/48. Mean 48,323, 48,988, 50,011, 50,814. Blocks over 58,000 in half a second: 35, 35, 67, 101. A key press on top of a full step: 66,900 (RR19: 67,200) |

Linked into PF14's set (base `c97cb067`, fifteen modules, lock unchanged) as RR20: the load table, pattern change, STOP and PLAY, 14 random hold runs and 12 random key runs with RECORD, same results.

## 0.3.2: 1/32 takes the front half (26 December 2026, emulator only)

| Check | Result |
| --- | --- |
| TRIG 13 pressed at 12 points across two 1/16s, all tracks at 1X | The step always repeats from its start, 3.0 pulses apart. Same in 0.3.1 |
| The same with tracks at 1X, 2X and 3/2X | 2X: 0.3.1 took the back half (steps 44, 46) at some points, 0.3.2 only front halves (odd step numbers). 1X and 3/2X as before |
| The same with TRIG 12 | 2.0 pulses apart, same steps |
| 10 random hold runs against no roll | After the release every hit and the sequencer's state are the same |
| 12 random key runs with RECORD | No crash, nothing left over; 503 and 508 end in the copy/paste box that freezes the emulator on stock as well |

## 0.4.0: speed keys, and roll changes spread over blocks (WC09, 26 December 2026, emulator only)

rytm-emu, stock 1.74, 127 BPM. Times are those of the events the audio block plays, in pulses. "Same" is against a run without the keys.

| Check | Result |
| --- | --- |
| NORMAL: TRIG 9, 10, 12 | Every track changes on the pattern's next step: 12, 8, 4 pulses a step |
| ADVANCED: each of the 7 track speeds with each key, LEN 16 and INF | Steps of the track's own length times the scale, thirds of a pulse kept |
| TRIG 11 after 1 to 10 random speed keys and rolls, full patterns, mixed lengths and speeds | 30+ runs: afterwards every hit and the sequencer's state are the same |
| The same with a pattern that has conditions | Steps right; A:B and 1ST can differ, as they count the loops really played |
| Rolls at each speed | Half, one, two, four steps of the pattern's scale |
| Pattern end (1/2X, 3/2X), pattern change (3/4X, 3/2X), STOP and PLAY (1/2X), pause and PLAY (3/2X) | In time, all tracks together |
| Catch loops, and two roll patterns, against 0.3.2 | Same hits, but for one more old hit in one of 427: a key in the last 2 ms of a pulse counts for the next |
| Key lights and the SCALE box, playing and stopped | As in the mockup |
| Random keys with RECORD, WC09 | 20 runs, no crash. 715 ends in the copy/paste box that freezes the emulator; WC08 does the same |
| Dearest audio block, instructions, against WC08 (0.3.2) | Rolls changing length: 69,051 to 64,862. Making a catch loop: 71,441 to 65,976. Without a roll: about 64,100 |

Not tested: a unit, SONG mode, external clock, live recording while an ADVANCED pattern is scaled, pattern copy and paste.

## 0.4.1: one job a block (WC12, 26 December 2026, emulator only)

bg's unit read end handlers of 10 to 13 % in the dearest block after WC09 was out (build not stated), against 2 to 5 % on average. Per-block profile with the cache model of `cpu-budget` (16 KB, 1.5 cycles an instruction, 25 a miss; points of a block, not the unit's): most of the cost is fetching the code, about 200 lines a block.

| Dearest block of roll-repeat, model points | 0.4.0 | 0.4.1 |
| --- | --- | --- |
| 1/32 held | 7.1 | 5.0 |
| 1/16 and 1/32 in turn | 7.2 | 5.4 |
| Rolls and speed keys together | 9.0 | 5.6 |
| Making a catch loop | 7.5 | 5.6 |
| Nothing held | 1.2 | 1.2 |

Up to about 185 BPM a block now looks at one track or prepares one step, never both. The second step a block is only for hits due on the next pulse.

| Check | Result |
| --- | --- |
| Rolls in turn, random rolls, random rolls and speed keys, at 127, 172, 217 and 252 BPM, 8 catch loops | Every hit the same as 0.4.0 |
| Own speeds, pattern end, pattern change, stop, pause | Same as 0.4.0 |
| 15 random speed key runs, then TRIG 11 | Same as without the keys afterwards |
| 24 random key runs with RECORD | No crash. 809 and 825 end in the COPY PATTERN box that freezes the emulator on stock too |

## 0.5.0: a speed of its own, SCALE left alone (WC13, 26 December 2026, emulator only)

rytm-emu, stock 1.74, 127 BPM. Real times, from the count of audio blocks, in pulses of the BPM; one block is 0.03 of a pulse.

| Check | Result |
| --- | --- |
| NORMAL at SCALE 1X, 3/2X, 1/2X, 1/8X with TRIG 9, 10, 12 | Steps of SCALE times the speed to a block, from the next step on (3/2X and 3/4: 5.33 pulses) |
| ADVANCED, own SCALE from 2X to 1/4X | The same for each track |
| MIDI clock out | Same pulses, same times, at every speed |
| MIDI clock in, 120 BPM with 0.6 ms of jitter | Follows at 1/2, 3/4, 3/2; TRIG 11 back on the step |
| TRIG 11 after 1 to 10 random speed keys and rolls | 22 runs, NORMAL, ADVANCED and 252 BPM: afterwards the same steps at the same times as without. With A:B conditions the steps' times are the same but not which of them play |
| Pattern change at 3/4 and 3/2, also NORMAL to ADVANCED | In time; TRIG 11 puts the new pattern on the beat |
| STOP and PLAY, pause and PLAY, speed set while stopped, TRIG 11 while stopped | Right speed from the first step |
| Retrigs, with a run-up of Negative Retrig too | Spaced by the speed; a run-up ends on its trig |
| Live recording, BD tapped at each speed | Trigs on the steps heard |
| 8 catch loops against 0.4.1 | Every hit the same |
| Lights and the SPEED box | PAGE teal, green, teal with both, dark after TRIG 11 |
| Random keys with RECORD | 22 runs of 14 s, no crash, no light left over |
| TRIG 13 to 16 at each of the four speeds | Half, one, two and four steps of that speed, back in place after |
| Load, model points, against 0.4.1 | Mean with nothing held 0.66 (0.61), dearest block with rolls and speeds 5.1 (5.6), catch loop 5.4 (5.6) |

Not tested: a unit, SONG mode, sync over DIN 24 or 48, pattern copy and paste.

## 0.5.1: once a sequencer pulse, not every block (WC14, 26 December 2026, emulator only)

Nothing new to use. `roll_repeat_block` is a test of a few instructions; the work is done in the first blocks after each sequencer pulse, and after a key, a change of stock's step lists or, in a roll, the UI's tick. The emulator's load model, points of a block, means over 2.4 s:

| Pattern | 0.5.0 | 0.5.1 |
| --- | --- | --- |
| This module, no roll | 0.66 | 0.23 |
| This module, TRIG 14 held | 1.79 | 0.61 |
| This module, TRIG 13 held | 2.06 | 1.08 |

Its dearest block is as before (4 to 5). Against 0.5.0 every hit is the same in 8 catch loops, random rolls and speed keys, page loops, pads and pause during a roll, STOP and PLAY, a pattern change (two patterns). A roll key let go on the edge of a pulse can fall to one side or the other, as before. 32 random key runs with RECORD: no crash.

STOP while a roll key is held, then PLAY: the first hit is the rolled step, not step 1 (in 0.5.0 too; fixed in 0.5.2). Not tested: a unit, SONG mode.

## 0.5.2: STOP or pause in a roll, then PLAY (26 December 2026, emulator only, first in WC15)

At STOP and at pause stock prepares the events PLAY begins with (0x4009c02a), and it did so before the roll was off the step lists, so the first hit after PLAY was the rolled step. The roll is now taken off first, at the start of that routine (one new site, 0x4009c02a, 8 bytes).

Checked on WC14's set with this module, the first two steps of every track after PLAY against the same keys without the roll: 36 cases each with 13 tracks of their own SCALE (LEN INF and 16) and with SCALE 1/2X: TRIG 13, 14 and 16, let go before STOP, at speed 3/2, over a page loop; STOP and pause at three moments. All the same; 0.5.1 differs in 34 of the 36 (LEN 16). A catch loop needs FUNC held and ends with it; FUNC + STOP and FUNC + PLAY are stock's. Rolls, page loops, pads, speed keys and catch loops: the hits of 0.5.1. 16 random key runs with RECORD: no crash. Not tested: a unit, SONG mode, STOP from MIDI clock.

## 0.5.3: Rotate All Tracks beside it (WC15, 26 December 2026, emulator only)

New: `roll_repeat_moved(master, earlier)`, which rotate-all-tracks 0.2.0 calls (weakly) when it sets the ONE. TRIG 11's way back and a page loop's place move along. It must run in the same masked section as the change of the master counter: a pulse between the two moved TRIG 11's places twice (1 run of 3 at another speed; none of 16 after the change).

FUNC + DOWN held to the ONE against the same keys without DOWN, every hit compared for 4 s or more, each at several moments: plain, tracks at their own speeds with LEN INF, speeds 3/2 and 3/4, a page loop, a page loop at 3/2, TRIG 11 afterwards, a roll after leaving GRID REC, DIRECT START afterwards: the same. With a master length and tracks at other speeds the pattern starts over at the new ONE, so those tracks differ from there on. At 1/2 the count follows the slowed beat.

With WC15's set against WC14's: page loops and rolls, speeds, 8 catch loops, pads: the same hits, but for one value of one hit after STOP in a roll, which the fix of 0.5.2 changes; 42 STOP and pause cases as without a roll. 32 random key runs with RECORD, UP and DOWN: no crash; two stop answering keys after COPY PATTERN with a paste or a clear, as the stock OS does in the emulator. Not tested: a unit, SONG mode, external clock.

## Held speeds, the lock and the PAGE banner (0.6.0, RR30, 27 December 2026)

rytm-emu only, this module alone on Modwerk's plain base `8c2aecf9`. **Not run on a unit.**

| Check | Result |
| --- | --- |
| Random speed keys and rolls let go, or a lock and its unlock, on four patterns; the hits afterwards against a run without the keys | Same hits at the same times, 24 of 24 on this image, 36 of 36 on one before the PLAY fix |
| The same following MIDI clock at 100 BPM with 0.6 ms jitter (140 BPM before the PLAY fix) | Same, 6 of 6 and 6 of 6 |
| 15 orders of pressing and letting go of PAGE and the speed keys | Locks only when PAGE goes clearly first; 30 and 60 ms apart does not |
| Lock, STOP twice, PLAY, unlock; and with a pause | Off within 0.4 s and in the right place, 6 of 6; 4 of 4 with a pause before the last relink |
| PLAY with a speed locked, 60 random pasts | Without the fix in `speed_play` one start in 60 counted from the old beat and unlocking took seconds; with it 0 of 90 |
| Page loops, rolls and catch loops without speed keys against 0.5.3 | Same hits in 18 cases |
| Random keys and knobs with RECORD, 13 s each | 20 of 20 without a crash, sequencer plays afterwards, nothing left on but a lock |
| Banner and boxes | Up at half a second, gone after a knob or pad, back on the next hold |

Not tested: a unit, DIN sync, SONG mode, other modules beside this version. Copying a pattern and then pasting or clearing freezes the emulator on stock too.

## Speeds for the green tracks only (0.7.0, RR31, 27 December 2026)

rytm-emu only, stock OS 1.74 + plain base + this module. **Nothing has run on a unit.**

| Check | Result |
| --- | --- |
| Four tracks left out at random, 1/2, 3/4 and 3/2, two patterns | Left-out tracks never move; green ones play RR30's steps within 0.07 pulse |
| Random speed keys, locks and rolls: 16 steps, ADVANCED, SCALE 1/4X and 3/2X | Every hit back in place: 30 of 30 |
| The same on an external clock at 100 and 140 BPM | 12 of 12 |
| Key let go at 16 moments of a 16-step pattern, 3/2 | Last hit of the speed: 17 ms after at most, wrong or missing hits none after 20 ms (RR30: 188 and 228 ms) |
| The same with 1/2 | 0 and 20 ms |
| Pads in and out during a speed; pattern change with a speed on | In place; the change comes on time |
| STOP and pause during speeds and rolls, then PLAY | 12 of 12 in place |
| Page and catch loops, rolls without a speed, against RR30 | Same hits; after STOP or pause the start differs by about 0.03 pulse |
| Loops and rolls at a speed, against RR30 | Same steps; they end up to two steps sooner, and TRIG 14 rolls may start a step sooner |
| Random keys, RECORD among them, seeds 9 to 44 | No crash, the pattern plays (9 to 26 before the last change) |
| Dearest audio block | 68391 internal clock, 72899 external; the same patterns without a key 63139 and 67252 |

## Test version RR31t (27 December 2026)

rytm-emu only, stock OS 1.74 + plain base + this module + test-page. **Nothing has run on a unit.**

| Check | Result |
| --- | --- |
| START BEAT at 14 random moments, 16 steps, 1X | 13 as computed for all 13 tracks; one on the last step waits for step 1 |
| START BEAT against START STEP pressed just before that beat, ADVANCED patterns | Same steps and times in 5 of 6; one on the last step |
| 3/2 on MIDI clock at 120 BPM with 3 ms of jitter | Hits 6.0 ms apart at most from an even line (5.3 without a speed); with RR31 one of two presses was between the beats |
| Let go 11 ms before a step | That step sounds (RR31 lost it) |
| END NOW, STEP, BEAT | Back at once, on the next step, on the next beat |
| Speeds and rolls at random, four patterns, MIDI clock at 100 and 140 BPM | Back in place in 36 of 36 |
| Left-out tracks | Never move |
| Page loops, pads, catch loops, STOP, PLAY without a speed, against RR31 | Same hits |
| STOP and PLAY during speeds | 6 of 6 in place |
| PAGE lock: pads, pages, rolls, speeds, PLAY MODE, MUTE, BANK, RECORD, NO | As described (lights, choices and state read from memory; no pad was struck: the emulator has no strike) |
| Random keys with RECORD, double taps of PAGE, PLAY MODE and the test page, 17 runs | No crash; a speed left locked in RECORD unlocks after it |
| Dearest audio block | 69813 internal clock, 72617 external |

## 0.8.0 (RR32), emulator only

| What | Result |
|---|---|
| Live recorded hits against the step heard: no loop, page loops 1, 3, 2+3, 1+4, length 20, speeds 1/2, 3/4, 3/2 with and without a page loop, quantize on and off | 9 of 9 right in each case; stock writes them where the pattern would have been |
| A recorded hit is heard again | On the very next pass, also with a page loop, a speed, on an outside clock |
| PAGE held: stopped, playing, after STOP and PLAY, outside START and STOP, SONG mode after its end | TRIG 13 to 16 lit in all; until 0.7 they went dark while stopped |
| PAGE held for long | Pads stay pink (0.7 with the test page flickered between two colours) |
| Page loops, rolls, catch loops, STOP, PLAY against RR31 | Same hits |
| Random keys with RECORD, 8 runs; 12 runs before the light change | No crash |
| Dearest audio block | 69164 internal clock, 69393 external |

In SONG mode stock stops by itself at the end of the song. Not tested: a unit, MIDI notes in, EUC tracks, a whole song.
