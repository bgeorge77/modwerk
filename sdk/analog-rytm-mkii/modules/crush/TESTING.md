# Crush: testing

## 0.2.1

One instruction removed: a voice's new note is its own bit in stock's trig word at 0x80005868 (as stock's gain stage tests bit `voice` in the next word, and as writes to the word show in rytm-emu; found by the WIDTH thread). Up to 0.2.0 the next voice's bit was read, so the hold and the followed level started afresh on the neighbour's notes. Checked on WC04's set: BR 0 identical to stock, BR 32, 93, 124 on the tone identical to 0.2.0 (first note after power on), 24 random key runs with RECORD, no crash. The restart on a voice's own second note was not measured.

## 0.2.0 (CR05), in the set WC04

rytm-emu, OS 1.74, not on a unit. The code was not read by a second reviewer.

- BR 0: identical to stock and to WC03, sample for sample (220 Hz full-scale sine on BD's sample layer).
- BR 16, 32, 63, 93, 109, 124: value changes at 35.4, 26.0, 11.2, 4.9, 3.4 and 2.8 kHz; peak within 1 % of the clean tone up to 109, 3 % over at 124.
- Tail of a fading tone at BR 93 and 124: about 240 and 100 different values in every 50 ms all the way down, where 0.1.0 thinned out to none and went silent.
- A two-second drum loop at BR 32, 64, 96, 127 beside 0.1.0: crush-CR05-before-after.mp3.
- 104 random key runs of 10 s with RECORD, BR turned and pads hit on the SAMPLE page in many of them, FUNC + BANK E to H: no crash, the sequencer runs after each.
- Not tested: a unit, BR under an LFO or a scene, a parameter lock, loop and reverse (same code as 0.1.0 around the hold), eight crushed voices at once, Improved SMPL beside it.

## 0.1.0 (CR02 to CR04)

All in rytm-emu on stock OS 1.74 with the set CR04 (send-bus base 9e3a63be, Phaser, Chorus, Flanger, Wavefolder, LFO RND 1.2.1, Crush). Not tested on a unit.

The code was reviewed by a second reader with a bit-level model of the routine and of stock's gain stage, over every BR word and extreme pitch steps and samples. Three findings were fixed: a note could start on an older note's held value; the loop read each EMAC result straight after its multiply; the level stepped between neighbouring BR values above about 104.

A 220 Hz full-scale sine on BD's sample layer, LEV 100, read from the voice's DAC word (16-bit capture), CR03:

- BR 0: identical to stock, sample for sample.
- BR 17, 48, 78, 94, 109, 124: hold rates of about 41, 30, 22, 15, 9 and 6 kHz (counted from value changes, which reads a few percent low); level within 0.2 % of the clean tone; offset under 0.02 %.
- Tail: at BR 109 the fading tone steps down evenly and goes silent.
- BR turned while a note sounds (48 to 53): the step and rate follow, no jump.
- The build with per-voice records gives the same output, sample for sample, as the build that worked the settings out every block, at all seven settings.
- No fault in any run.

Tested on CR02, same code paths except the curve and the smoothed hold: pitch (TUN -12 halves the rate), loop past the sample's end, reverse, a parameter lock on one step beside an unlocked step.

On the owner's unit (CR02, 23 December 2026): sounds good; six crushed voices on one performance knob with a send effect, about 88 % load whatever the BR value, 91 % just after the sequencer starts. The buzz came in too early (from about 40), which CR03's curve and smoothed hold address; not yet heard.

CR04 changes only the curve's rows from BR 64 up (7 bits and 23 kHz at 80, 3 bits and 3 kHz at 127). Its sweep: BR 0 identical to stock; BR 63, 78, 94, 109, 124 hold at about 26, 22, 11, 6 and 3.3 kHz; level within 1 % of the clean tone; no fault.

Not tested: CR03 or CR04 on a unit, BR under an LFO or a scene, eight crushed voices sounding at once, Improved SMPL beside it.
