# Grit

One knob, GRIT, on the FX track's DISTORTION page (knob F). It crushes what comes back from the delay and the reverb. The dry drums, the delay's feedback and the delay-to-reverb send stay clean.

| GRIT | Bits | Hold rate |
| --- | --- | --- |
| 0 | off, the returns are not touched | |
| 32 | 12 | 26 kHz |
| 64 | 9 | 11 kHz |
| 96 | 6 | 4.6 kHz |
| 127 | 3 | 2 kHz |

The steps follow the level of the echo, so a fading tail stays crushed instead of vanishing, and ends in silence.

GRIT is an ordinary parameter in FX track word 29: it is kept with the kit, takes step, scene and performance locks, and is on the FX LFO's destination list as DIST:Grit. It needs no storage of its own.

It cannot be combined with `audio-in-fx`, which uses the same knob and the same word. A kit saved with that module will load its AUDIO IN level as GRIT.

The work is in `src/crush.s`, called from `src/grit.c` at `ev_render_out`, never in `ev_render_in`. It is assembly to keep the dearest audio block short. `tests/reference.h` is the same crush in C, and `tests/compare.c` checks that the two agree bit for bit. The curve is in the two tables at the top of `grit.c`. Low settings cost the most, because nearly every frame is rounded again.
