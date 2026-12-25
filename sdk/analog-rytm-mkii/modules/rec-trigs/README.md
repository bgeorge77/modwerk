# Rec Trigs

Trigs that start the sampler, for the Analog Rytm MKII on OS 1.74. Idea: bgeorge77.

## Use

1. On a spare track, open the machine list (FUNC + SRC) and choose REC, below DISABLE. The track makes no sound.
2. Its SYNTH page has three knobs. SRC and SLOT show their value, LEN is a dial:
   - **A, SRC:** what is recorded, the same list as on the SAMPLING page. Starts on MAIN.
   - **B, LEN:** the length, 1 to 128 sixteenths at the tempo. Starts on 16.
   - **C, SLOT:** the empty project sample slot the recording appears in, 1 to 127. Starts on 127. A `!` after the number means the slot holds a sample, which is left alone. `WAIT` instead of a number means a take made by hand is not saved or discarded yet: rec trigs wait for it.
3. Put a trig on the REC track. Each one starts a new recording over the last.
4. On any other track, SAMPLE page: turn SMP to the same slot and **push the knob**. NO, or leaving the page before that, puts the old sample back (stock does this with empty slots).

A trig later in the pattern than the rec trig plays what was just recorded. A trig on the same step as the rec trig plays the take from the loop before.

SRC, LEN and SLOT take parameter locks. Each slot recorded to keeps its own take, so one trig can record to 127 and another, with SLOT locked to 126, to 126. A trig for another slot ends the take that is running. All 127 slots can hold takes and share the 33 seconds. A slot that needs a new place gets the memory after the last one given out, round and round, and the takes that lie there are emptied. A trig for a slot that holds a sample records nothing. Trig conditions, FILL, probability, retrigs and mutes work as on any track: mute the REC track to keep the take. Its pad starts a recording too.

To keep a take, press SAMPLING, trim and save. The page shows every slot's take, one after the other. No new take starts while that page is open.

## Limits

- One recorder: mono, 33 seconds, shared with sampling by hand. A take made by hand is not recorded over until it is saved or discarded.
- The take is lost at power-off unless saved. Projects keep the REC track and its settings.
- MAIN records the playing track too, so a loop can build up into noise when the player is loud. Record another source, or turn the player down.
- After a rec trig there is an unsaved take in the recorder, so FUNC + SAMPLING does nothing (as in stock). To record by hand, press SAMPLING, then FUNC + NO to discard, or save it.
- A take by hand uses the same memory, so the slots play whatever it left there until the next rec trig.
- A take is not normalized, unless it ends with the SAMPLING page open.

## How it works

No storage. The machine uses hidden slot 43. At `0x40120a66`, the end of each track's part of the audio block, a trig on a REC track is noted and taken from the voices. At `0x4013f738` stock's recorder runs later in the same block; the module starts it there, lends it SRC and stops it at LEN. Each slot gets a place in the recorder's memory, and its empty sample table entry points there. The value a take starts and ends on is taken off over 256 samples, so it does not click where it is cut and the attack stays. The start is faded 43 ms behind the recording and the end about 50 ms after it, so neither passes under a player nudged a little after the rec trig: with LEN as long as the loop, such a player gives the source through without a seam. Each block is written two blocks (1.3 ms) after it was recorded, so a player on the rec trig's own step stays in front of the recording and plays the take before, clean. The UI tick clears the memory after power-on (about a second; rec trigs wait for it).
