# Testing (rytm-emu 2ac0f1f, 2026-12-24; not run on a unit)

RT03 = base 0a1bc0c4 + Chorus, Flanger, Phaser, Width, Wavefolder + LFO RND + this module. Trial set = PF07's modules (Quick Trig Conditions without its UP/DOWN site) + Live Rec Retrig Fix + this module. Same results on both:

- Window opened by RTRG, UP and DOWN; retrig switched on by UP, DOWN and knob A: LEN = the track's, RATE 1/16.
- Track LEN .75, 1/16, 1/8, INF; a trig's LEN lock, longer and shorter, wins over the track's.
- Left alone: a set-up retrig, one already on, a LEN or RATE turned before switching on, a LEN set by knob D through off and on.
- Two trigs held with different LENs: each takes its own. A trig placed and opened in one hold.
- Trig + FILL and the track's RETRIG menu work as before. Copy and paste, live recording (plain hit, RTRG + pad roll).
- Played hits at LEN 1/16: one at RATE 1/16, two at the next rates.
- Random keys with RECORD, 8 runs each.
- Not tested: a real unit, sound by ear, project load, song mode.
