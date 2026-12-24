# Rec Trigs

Trigs that start the sampler, for the Analog Rytm MKII on OS 1.74. Idea: bgeorge77.

## Use

1. On a spare track, open the machine list (FUNC + SRC) and choose REC, below DISABLE. The track makes no sound.
2. Its SYNTH page has three knobs:
   - **A, SRC:** what is recorded, the same list as on the SAMPLING page. Starts on MAIN.
   - **B, LEN:** the length, 1 to 128 sixteenths at the tempo. Starts on 16.
   - **C, SLOT:** the empty project sample slot the recording appears in, 1 to 127. Starts on 127. A `!` after the number means the slot holds a sample, which is left alone.
3. Put a trig on the REC track. Each one starts a new recording over the last.
4. On any other track, SAMPLE page: turn SMP to the same slot and **push the knob**. NO, or leaving the page before that, puts the old sample back (stock does this with empty slots).

A trig later in the pattern than the rec trig plays what was just recorded. A trig on the same step as the rec trig plays the take from the loop before.

SRC and LEN take parameter locks. Trig conditions, FILL, probability, retrigs and mutes work as on any track: mute the REC track to keep the take. Its pad starts a recording too.

To keep a take, press SAMPLING, trim and save. No new take starts while that page is open.

## Limits

- One recorder: mono, 33 seconds, shared with sampling by hand. A take made by hand is not recorded over until it is saved or discarded.
- The take is lost at power-off unless saved. Projects keep the REC track and its settings.
- MAIN records the playing track too, so a loop can build up.
- A take is not normalized, unless it ends with the SAMPLING page open.

## How it works

No storage. The machine uses hidden slot 43. At `0x40120a66`, the end of each track's part of the audio block, a trig on a REC track is noted and taken from the voices. At `0x4013f738` stock's recorder runs later in the same block; the module starts it there, lends it SRC and stops it at LEN. The UI tick points the empty slot's sample table entry at the recorder's memory, and clears that memory after power-on.
