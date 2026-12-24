# Testing (rytm-emu 2ac0f1f, 2026-12-24; not run on a unit)

RT02 = base 0a1bc0c4 + Chorus, Flanger, Phaser, Width, Wavefolder + LFO RND + this module. Trial set = PF07's modules (Quick Trig Conditions without its UP/DOWN site) + Live Rec Retrig Fix + this module. Same results on both:

- Retrig on by UP, DOWN and knob A: LEN 1/16, RATE 1/32, two hits played. Trig LEN 1.5 steps (locked by hand on the TRIG page): roll LEN the same, four hits.
- Trig LEN locked to 1/8, 1/4, shorter than a step; TRIG page LEN 1/8 and INF; a lock wins over the page.
- Two trigs held with different LENs: each takes its own.
- Stock defaults in an old trig are replaced on switching on; a set-up retrig is kept; a LEN set by knob D survives off and on.
- UP pressed again steps RATE, as stock. Trig + FILL still sets FILL in the trial set.
- Copy and paste, remove and place again, live recording (plain hit, RTRG + pad roll).
- Random keys with RECORD, 8 runs each: all end playing except seed 27, which stops at COPY PATTERN; it stops there without this module too (a known rytm-emu limit).
- Not tested: a real unit, sound by ear, project load, song mode.
