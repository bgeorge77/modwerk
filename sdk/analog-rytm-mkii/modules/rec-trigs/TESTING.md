# Testing

## 0.9.1-experimental, 26 December 2026

A test. rytm-emu, build RE13 (WC14 with this version). Fixed: a take made by hand kept the rec trigs waiting (`WAIT`) after it was saved, until it was discarded too.

- Saved: once the SAMPLING page is left, all rec trigs record again. Not saved, or saving given up at the name: they wait, as before. A new take by hand after a saved one makes them wait again.
- Three REC tracks: one discard, on the SAMPLING page or with SAMPLING + NO, stopped or playing, frees them all.
- ARM checks of 0.9.0 repeated: the same. 16 random key runs of 16 s with RECORD, 12 of them with three REC tracks: no crash, all sound.

Not tested: a unit, SONG mode, external clock.

## 0.9.0-experimental, 26 December 2026

A test. rytm-emu, build RE12 (the performance build WC14 with this version). New: knob D is ARM, the same switch as SYN on the TRIG page; a trig with it off records nothing.

- ARM turned off shows SYN off on the TRIG page, SYN turned on shows ARM on. With a TRIG held in GRID REC, D sets that step's own SYN bit; turned back on, the step records again.
- ARM off, for the track or for the step: no take is made, the track's sample plays as with ARM on (outputs correlate at 1.0). The pad does the same. SYN and SMP both off: silent, no take.
- While playing with LIVE REC on, D changes the track's ARM. Knob D on other machines is unchanged, and ARM is not offered as an LFO destination.
- 8 random key runs of 16 s with RECORD: no crash; seed 5 ends silent, as in earlier versions.

Not tested: a unit, SCENE locks on D, SONG mode, external clock.

## 0.8.0-experimental, 26 December 2026

A test. rytm-emu, build RE10 (the performance build WC13 with this version, nothing else changed). New: a trig on a REC track also plays the track's own sample; SMP OFF gives the recording alone, as before.

- SMP on a loaded slot: each trig records and plays; WC13 plays nothing there. STOP silences it, MUTE mode mutes both.
- SMP OFF: the track is silent and records.
- SMP OFF locked on one of two trigs: only the other one plays, both record.
- SMP on the slot the track records to: it plays the take before, with no more jumps in the sound than a loaded sample.
- Without a sample, against 0.7.1: the outputs differ by at most one step of 24 bits (a release now reaches the voice).
- 8 random key runs of 16 s with RECORD: no crash; seed 5 ends silent, as in earlier versions.

Not tested: a unit, SONG mode, external clock.

## 0.7.1-experimental, 25 December 2026

rytm-emu, build RE09. New: REC's icon in the machine list, nothing else.

- The machine list on all twelve tracks at eight places each, 96 screens, against 0.7.0: the 37 that show REC differ in the icon's own 31 pixels, the others are identical.
- Saving two takes as in 0.7.0. 14 random key runs with RECORD, 8 of them mostly in the machine list: no crash.

Not tested: a unit.

## 0.7.0-experimental, 25 December 2026

rytm-emu, build RE08. New: save all takes at once.

- 2 takes (slots 126, 127) and 17 takes: files written, every slot holds its own sample, bit-identical to the take. After a power cycle the slots still hold them.
- Saving while the pattern plays: 4 s of all 16 output channels bit-identical to a run without saving.
- NO at the question, a single take, and a take by hand: stock's name screen and pad prompt.
- NO on the name screen, then saving again: works. A name that is in use: message, nothing written.
- A 74 character path: works.
- File writer, disk space and sample loading made to fail: "0 OF 2 TAKES SAVED, NO ROOM FOR THE REST", takes stay.
- Leaving the page and pressing SAMPLING + NO in mid-save: both takes are saved, playing goes on.
- 36 random key runs of 16 s with RECORD, 12 of them starting in the save: no crash, no overlapping takes. Five ended silent; four of those were run on RE07 with the same keys and end silent there too, the fifth did so in 0.6.0's own test.
- The checks of 0.6.0 repeated with the same results. Load: mean 68.3 against 68.0, dearest block 78.5 against 77.4 (model points).

Not tested: 0.7.0 on a unit, a +Drive that is really full, loading the project again after saving it.

## 0.6.0-experimental, 25 December 2026

rytm-emu, build RE07. New: FUNC + SAMPLING no longer changes the level of the takes, a message says why rec trigs wait, SMPL WAVEFORM shows the take and the playhead. 0.5.0 ran on a unit (bgeorge77).

| Check | Result |
| --- | --- |
| FUNC + SAMPLING while a rec trig records | Take ends, peak stays 6406 (0.5.0: every slot's take rose to 32538, about 14 dB) |
| SAMPLING page opened during a take | Peak stays 6406 |
| A take by hand | Raised to full scale as in stock (6969 to 32768) |
| Message | Once while the take by hand runs, once when it waits; closes by itself |
| FUNC + SAMPLING, and SAMPLING + NO, with the message up | Both work at once; NO alone closes the message only |
| After the discard | The next rec trig records |
| SMPL WAVEFORM on slot 127 while recording and playing | Waveform and playhead, follow the recording |
| Work with that view up, against the knob view | 0.8 % more instructions in all, none of the module's in the audio interrupt |
| Load, dearest block of the busy pattern | 77.4 (0.5.0: 77.2) |
| Start and end cuts, same-step player, SLOT turned through all slots, two players, LEN 128, take by hand, frozen slot, power off and on | As in 0.5.0 |
| Random keys with RECORD, 24 runs, half of them mostly SAMPLING, FUNC, NO and SMPL | No crash; the same two silent ends (seeds 5, 10) as in 0.5.0 |

Not tested: 0.6.0 on a unit, stereo samples beside it, Improved SMPL in the same build.

## 0.5.0-experimental, 25 December 2026

rytm-emu, build RE06: a take is written two blocks late, and the fades run later. This answers a crackle reported from a unit (bgeorge77): a looped player of the slot and the rec trig both on step 1; less with the rec trig nudged -1/384 or -1/192, almost none at -1/128.

| Check | Result |
| --- | --- |
| The report's steps on 0.4.0 | Reproduced: in each block of 32 samples about 28 came from the new take and 3 to 4 from the old. Jumps of the second difference over 25 in 110 ms: 384 |
| The same on 0.5.0 | 37, as with the rec trig nudged (42 to 48) |
| Rec trig nudged -1/384, -1/192, -1/128 at 127 and 114 BPM | No splices. 0.4.0's start fade bent the start of the loop by up to 100 at 114 BPM; gone |
| The take against 0.4.0's, 24 bits | The same to within the source's own differences (mean 2 to 19 of 2^23) |
| Start cut at -175, end cut at -183 | Both on 0, largest step in the fades 5 |
| Two slots with a player each; a slot no longer recorded; 112 slots swept; LEN 128 on several slots; SAMPLING page; a take by hand | As in 0.4.0 |
| Load, a rec trig on every step (cache model) | Dearest block 77.2 %, 0.4.0 77.3 %; mean 67.8, 67.6 |
| Random keys with RECORD, 16 s each | 16 runs, no crash; the same two silent ends as before |

A player tuned slightly down crosses the recording once a loop and can crackle for a moment there. Power off and on: settings kept, records and plays. Not tested: 0.5.0 on a unit.

## 0.4.0-experimental, 24 December 2026

rytm-emu, build RE05: the fades at a take's start and end run later, out of the block in which a step fires. The build also has a new base (`c97cb067`: a change of sends waits two blocks before it takes the bus's longer path) and a finer Phaser. 0.3.0's parts on 0.2.0's successor base (RE04) ran on a unit (bgeorge77): the CPU sign still blinks with Flanger, a little crackle.

| Check | Result |
| --- | --- |
| Dearest block in 1 s, Flanger, a rec trig on every step (cache model, not a unit) | 77.3 % of a block; RE04 81.1 % |
| The same, no rec trigs | 76.3 %; RE04 79.2 % |
| Take cut at -175 at its start | Starts at 0, largest step inside 5, the same sound from sample 256 on |
| Take cut at -183 at its end (LEN 1) | Ends on 0, largest step in the fade 5, the same sound before it (within 1) |
| Two slots with a player each; a slot no longer recorded; 112 slots swept; LEN 128 on several slots; SAMPLING page; a take by hand | As in 0.3.0; no takes overlap |
| Power off and on | REC, LEN, SLOT and SMP kept, records and plays |
| Random keys with RECORD, 16 s each | 20 runs (8 with Flanger or Phaser playing), no crash. 4 end silent: two known from 0.2.0, two that RE04 ends silent on with the same keys |

Not tested: 0.4.0 on a unit; FILL, MUTE mode, 30 BPM and the comparison with a build without the module were not run again.

## 0.3.0-experimental, 24 December 2026

rytm-emu, build RE03. New: SRC and SLOT as values, takes in all 127 slots, a lighter fade at the cuts. 0.2.0 ran on a unit (bgeorge77): locks on SRC and SLOT work; load up to 87 / 98, highest block 100; once a harsh noise with a trig and a rec trig on one step, gone after a power cycle. **Not reproduced** in the emulator on 0.2.0 or 0.3.0 (rec trig and player on every step with SLOT turning, 16 s; player at full level, MAIN, up to eight loops): no noise in the player or in any take.

| Check | Result |
| --- | --- |
| Page | MAIN, 127 and WAIT in large letters; AUD L+R (the widest) and CH/OH fit |
| A rec trig a step, LEN 1, SLOT turned through the range | 114 slots with takes, none overlap |
| Work per take | About 3,800 instructions, 11,300 in 0.2.0 (averages; peaks not measured) |
| Two slots with a player each, a slot no longer recorded, SAMPLING page, WAIT, occupied slot, FILL, MUTE mode, 30 BPM with LEN 128, power off and on, no REC track against the build without the module, start cut at -175 | As in 0.2.0 |
| Random keys with RECORD, 12 runs | No crash; same two silent ends as in 0.2.0 |

## 0.2.0-experimental, 24 December 2026

rytm-emu, build RE02. New: a take for each slot, SLOT locks, no click at the cut, `WAIT`. 0.1.0 ran on a unit (bgeorge77): records, plays, MUTE and FILL as expected; a start click on some material, no SLOT locks.

| Check | Result |
| --- | --- |
| SLOT 127, a trig on step 9 locked to another slot | Two takes, side by side |
| A track on each slot | Each plays its own take (correlation 0.995 and 0.997) |
| One slot no longer recorded | Its take stays the same, sample for sample, while the other goes on |
| LEN 128 on more slots than fit | The slot recorded longest ago is emptied; no takes overlap |
| Take cut at -175 in a ringing sound | Starts at 0; identical to the uncut sound from sample 256 on; largest step inside 5 |
| Take starting on a drum hit | Peak of the first 10 ms unchanged |
| SAMPLING page after two takes | Both shown |
| Take by hand | Rec trigs wait, SLOT shows WAIT when turned; not recorded over |
| SLOT on a slot in use | Left alone |
| FILL, MUTE mode, 30 BPM with LEN 128, power off and on | As in 0.1.0 |
| Other tracks with and without the rec trig, and without the module | Sample for sample the same |
| Random keys, 16 s each, with RECORD, 8 of them from a pattern with a SLOT lock | 12 runs, no crash. 10 play afterwards, one had cleared its pattern, one met stock's dead PLAY (below) |

Not tested: 0.2.0 on a unit, more than what is listed under 0.1.0.

## 0.1.0-experimental, 24 December 2026

rytm-emu, build RE01, four send effects and LFO RND beside it. Not tested on a unit.

| Check | Result |
| --- | --- |
| REC in the machine list; SRC, LEN, SLOT on the page | Shown |
| Trig on step 1, LEN 16, 127 BPM | 90,708 frames every loop; the step's sound starts 11 samples into the take |
| Another track plays the slot from step 9 of the same loop | The take, from its start |
| Player on the rec trig's own step | Silent on the first loop, then the loop before |
| Locks on LEN and SRC | Used |
| FILL condition | Records in a fill only |
| REC muted in MUTE mode | No new take |
| SLOT turned | New slot points at the take, old slot empty again |
| 30 BPM, LEN 128 | Stops at 33 s, inside the memory |
| SAMPLING page on a finished take, and opened during one | Waveform; naming box opened from the finished take. Writing the file not tested |
| Power off and on | Machine, SRC, LEN, SLOT and SMP kept |
| Other tracks with and without the rec trig | Sample for sample the same |
| No REC track, against the build without the module | Sample for sample the same |
| Cost with a take running most of the time | About 0.2 million instructions a second |
| SAMPLING page: a take made by hand, then rec trigs | The hand take stays |
| SLOT on a slot in use | The slot's entry is left alone |
| Random keys, 16 s each, RECORD, SAMPLING and REC's pad included | 12 runs, no crash. 10 play afterwards, one had cleared its pattern, one left PLAY dead (below) |

PLAY dead: in GRID RECORDING, hold a trig, press SAMPLING, press YES with an unsaved take there, release the trig. **Stock 1.74 does the same** with a take made by hand. Rec Trigs makes it easier to meet, because there is usually an unsaved take. STOP and PLAY do nothing until that trig key is tapped once.

Not tested: a unit, sound by ear, the `!` on screen, USB and AUDIO IN sources with a signal, probability and retrigs, kit and project load by hand, SONG mode, external clock, saving the file.

0.9.2 (27 December 2026, emulator, with WC15's modules, against 0.9.1): the block handler returns after one test while nothing records, waits or fades. Same keys on both, three REC tracks playing: takes and their places, fades, the SAMPLING page, discard, a take made by hand, WAIT and its clearing, saving that take and recording going on after it, STOP and PLAY: same states and same trigs at every stage (block-end counters at most one 32-sample block apart). 20 random key runs with RECORD: same patterns, screens and trigs. Idle cost 0.35 to 0.16 points of a block (cache model). Not tested: a unit, save all takes, a project load while a take runs.
