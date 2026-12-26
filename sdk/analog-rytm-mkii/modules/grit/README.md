# Grit

Two knobs on the FX track's DISTORTION page: DBIT (E) crushes what comes back from the delay, RBIT (F) what comes back from the reverb. Until 0.2 one knob, GRIT, did both. The dry drums, the delay's feedback and the delay-to-reverb send stay clean.

| DBIT, RBIT | Bits | Hold rate |
| --- | --- | --- |
| 0 | off, the returns are not touched | |
| 32 | 12 | 26 kHz |
| 64 | 9 | 11 kHz |
| 96 | 6 | 4.6 kHz |
| 127 | 3 | 2 kHz |

The steps follow the level of the echo, so a fading tail stays crushed instead of vanishing, and ends in silence.

Both are ordinary parameters of the FX track, DBIT in word 29 (GRIT's own) and RBIT in word 0. Both are kept with the kit and take step, scene and performance locks. DBIT is on the FX LFO's destination list (DIST:Delay Bits); RBIT is not, since index 0 is the list's None. Stock's LFO really adds to word 0 when it is set to None, so `src/lfo.s` skips that store on the FX track, and `grit.c` gives word 0's entry in stock's index table back to None.

Kits from before the split: the first time such a kit is loaded, RBIT takes GRIT's value, so it sounds as before. A mark in the kit bits of the send effect's knob F, which WIDTH does not use, says that this has been done. Locks made on GRIT move DBIT only. Needs WIDTH 0.3.1 or later: earlier ones keep their lock marks in word 0. WIDTH is not on this branch.

It cannot be combined with `audio-in-fx`, which uses the same knob and the same word. A kit saved with that module will load its AUDIO IN level as DBIT.

The work is in `src/crush.s`, called from `src/grit.c` at `ev_render_out`, never in `ev_render_in`. It is assembly to keep the dearest audio block short. `tests/reference.h` is the same crush in C, and `tests/compare.c` checks that the two agree bit for bit. The curve is in the two tables at the top of `grit.c`. Low settings cost the most, because nearly every frame is rounded again.
