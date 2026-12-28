# Rec Trigs

Trigs that start the sampler, for the Analog Rytm MKII on OS 1.74. Idea: bgeorge77.

## Use

1. On a spare track, open the machine list (FUNC + SRC) and choose REC, below DISABLE, with the five bars of the SAMPLING key as its icon. With a sample on its SMPL page each trig plays that sample too; with SMP OFF the track makes no sound.
2. Its SYNTH page has three knobs. SRC and SLOT show their value, LEN is a dial:
   - **A, SRC:** what is recorded, the same list as on the SAMPLING page. Starts on MAIN.
   - **B, LEN:** the length, 1 to 128 sixteenths at the tempo. Starts on 16.
   - **C, SLOT:** the empty project sample slot the recording appears in, 1 to 127. Starts on 127. A `!` after the number means the slot holds a sample, which is left alone. `WAIT` instead of a number means a take made by hand is not saved or discarded yet: rec trigs wait for it, and the first one that has to says so on the screen, with the keys that end it.
3. Put a trig on the REC track. Each one starts a new recording over the last.
4. On any other track, SAMPLE page: turn SMP to the same slot and **push the knob**. NO, or leaving the page before that, puts the old sample back (stock does this with empty slots).

SMPL on that track, pressed again for its second view, shows the take's waveform and the playhead, live while it is recorded. A quiet take is drawn up to 16 times taller than it is, so the picture shows its shape, not its level.

A trig later in the pattern than the rec trig plays what was just recorded. A trig on the same step as the rec trig plays the take from the loop before.

SRC, LEN and SLOT take parameter locks. Each slot recorded to keeps its own take, so one trig can record to 127 and another, with SLOT locked to 126, to 126. A trig for another slot ends the take that is running. There is one recorder: when several REC tracks fire on the same step, only the last of them, counted from BD to CB, records. All 127 slots can hold takes and share the 33 seconds. A slot that needs a new place gets the memory after the last one given out, round and round, and the takes that lie there are emptied. A trig for a slot that holds a sample records nothing. Trig conditions, FILL, probability, retrigs and mutes work as on any track: mute the REC track to keep the take. Its pad starts a recording too.

To keep the takes for good:

1. Press SAMPLING. The running take ends and no new one starts while the page is open. The page shows every slot's take, one after the other.
2. Press YES (save). With takes in two or more slots it asks `SAVE ALL 4 TAKES?`. YES saves each one to its own slot. NO goes on as in stock, with one file of what is between the trim points.
3. Give one name, such as FLAMING COUCHES, and press YES. The slot number is added: FLAMING COUCHES 124 to FLAMING COUCHES 127, in `/recorded` on the +Drive.
4. When it says `4 TAKES SAVED TO SLOTS 124 125 126 127`, save the project.

The slots hold those samples from then on, so the players play on as before, and `!` shows on the REC track: rec trigs leave a slot with a sample alone. To record again, choose another empty slot or empty this one. With a single take, saving is stock's: name it, then hit a pad to assign it. If trimming comes first (YES with moved trim points), the question follows on the next YES.

## Limits

- Saving all takes never writes over a file: with a name that is in use it says so and saves nothing. If the +Drive or the project's sample memory is full it stops and says how many takes it saved; an incomplete file can be left behind.
- One recorder: mono, 33 seconds, shared with sampling by hand. A take made by hand is not recorded over until it is saved or discarded.
- With SRC on MAIN the REC track's own sample is in the take, as any playing track is.
- The take is lost at power-off unless saved. Projects keep the REC track and its settings.
- MAIN records the playing track too, so a loop can build up into noise when the player is loud. Record another source, or turn the player down.
- FUNC + SAMPLING is stock's DIRECT SAMPLING: it starts and stops a take by hand from any page. While a rec trig records, it ends that take. After it there is an unsaved take in the recorder, so it does nothing (as in stock). With the recorder empty it starts a take by hand, and rec trigs wait: FUNC + SAMPLING stops it, then SAMPLING held + NO discards it, from any page. To record by hand, press SAMPLING, then FUNC + NO to discard, or save it.
- A take by hand uses the same memory, so the slots play whatever it left there until the next rec trig.
- Takes of rec trigs are not normalized. A take by hand is, as in stock.

## How it works

No storage. The machine uses hidden slot 43. At `0x40120a66`, the end of each track's part of the audio block, a trig on a REC track is noted, and taken from the voices when the track's SMP is OFF. At `0x4013f738` stock's recorder runs later in the same block; the module starts it there, lends it SRC and stops it at LEN. Each slot gets a place in the recorder's memory, and its empty sample table entry points there. The value a take starts and ends on is taken off over 256 samples, so it does not click where it is cut and the attack stays. The start is faded 43 ms behind the recording and the end about 50 ms after it, so neither passes under a player nudged a little after the rec trig: with LEN as long as the loop, such a player gives the source through without a seam. Each block is written two blocks (1.3 ms) after it was recorded, so a player on the rec trig's own step stays in front of the recording and plays the take before, clean. The UI tick clears the memory after power-on (about a second; rec trigs wait for it).

Stock's job at the end of a take raises the whole memory to full scale; at `0x4013fc16` it leaves the takes of rec trigs alone. The waveform is worked out in the UI, 12 columns each time the page looks for the playhead (`0x400d1f70`), and stock's own routine draws it (`0x4006cb64`); `0x400d2590` tells the page that the slot is not empty. The message is stock's message box; with SAMPLING held it lets NO through, so the discard works while it is up.

Save all: at `0x4013566c` the page's YES, with nothing left to trim, asks the question before stock's name screen. Stock's background job then writes the file at `0x401347e0`; the module writes one per slot there with stock's own writer (`0x4009d1c2`), looks each up (`0x4007fb64`) and loads it into its slot (`0x400b719a`). One pass for each time you ask for it.

The icon: stock's list draws one beside each group of machines by its section and nothing for a machine without one; at `0x400de700` REC gets its own picture.
