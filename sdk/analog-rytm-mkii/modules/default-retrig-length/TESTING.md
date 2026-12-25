# Testing (rytm-emu 2ac0f1f, 2026-12-25; not run on a unit)

RT04 = base 0a1bc0c4 + Chorus, Flanger, Phaser, Width, Wavefolder + LFO RND + this module. Trial set = PF15's modules and base with this version of the module (PF15 itself was rebuilt byte for byte first). Same results on both, project lock unchanged:

- Window opened by RTRG, UP and DOWN; retrig switched on by UP, DOWN and knob A: LEN = the track's, RATE = half.
- Track LEN .125, 1/64, .750, 1/16, 1.50, 1/8, 3.00, 1/4, 1/2, 64, 128, INF; a trig's LEN lock wins over the track's.
- Played hits: two at LEN 1/32, .750, 1/16, 1.25, 1.50, 1.75, 1/8 and 3.00.
- Left alone: a set-up retrig, one already on, LEN or RATE turned before switching on (also LEN 1/4 turned back to RATE 1/16, which RT03's way of checking would have overwritten), values kept through off and on.
- Two trigs held with different LENs: each takes its own. A trig that joins an open window, and one placed and opened in one hold.
- Trig + FILL and the track's RETRIG menu as before. Copy and paste, live recording (plain hit, RTRG + pad roll).
- Random keys with RECORD, 8 runs each.
- SWING groove in the FX track (Improved EFGH): its steps never have VEL 0, so they are not filled in (by its source, not run).
- Not tested: a real unit, sound by ear, project load, song mode.

## 0.5.0 (RH02, with Retrig LEN in Hits; trial set = PF16's modules and base + both)

- Starting LEN and RATE for 23 track LENs from .438 to INF, and two trig LEN locks: one or two settings over 1/16, 1/8, 1/4, 1/2 and one bar (one over 1/32, two over two bars tried) start as the clean LEN; .625, 1.19, 1.50, 2.38, 3.00, 4.75 and 9.50 keep theirs. Two hits played in each case up to 9.50; longer rolls outlast the test's one second of playing.
- Random keys with RECORD, knob D and its push, 8 runs each. Project lock unchanged.
- The other checks above were run on 0.4.0 and not repeated.
