# Testing (rytm-emu 2ac0f1f, 2026-12-24; not run on a unit)

RT01 = base 0a1bc0c4 + Chorus, Flanger, Phaser, Width, Wavefolder + LFO RND + this module. RT00 = the same without it. The two OS images differ in two bytes, 0x400c0b79 and 0x400c0b85. A trial set of PF07 + Live Rec Retrig Fix differs in the same two bytes with and without the module.

- New trig, retrig on: LEN 14, RATE 12, two hits at one velocity (RT00: LEN 46, RATE 9, four hits).
- Remove and place again: new values. Copy and paste a trig: the copy keeps the source's values.
- Live recording: a plain hit gets the new values with retrig off; an RTRG + pad roll records the same trig as RT00.
- A pattern saved under RT00 (power off) read by RT01: its trig keeps LEN 1/4, RATE 1/16.
- Random keys with RECORD, about 15 s each: 8 runs on RT01, 8 on the trial set; all end playing.
- Not tested: a real unit, sound by ear, project load, song mode.
