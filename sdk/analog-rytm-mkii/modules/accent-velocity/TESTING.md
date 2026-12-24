# Accent Velocity: test report

All in rytm-emu, linked with PF09's whole set (send-bus base 0a1bc0c4, SF effects, private LFO RND). Nothing here was run on a unit. The project lock is identical to PF09's.

| Check | Result |
|---|---|
| Drawing: BD, SD, CB, FX track (stock's box), stopped, playing, page loop mark in the header | as designed |
| Knobs E to H: up, down, limits -128 and 127, push + turn, FUNC + turn = 0 | pass |
| Knobs A to D: turn, push, YES keeps, NO restores, another knob keeps the first | pass |
| Track changed with the list open | list closes, old parameter back |
| Settings made here, then SOUND SETTINGS > VELOCITY MOD | same parameter and amount |
| Sound: FILT FRQ -48, trig velocity 100, accent 122 | plain hit -37.5, accented -48 |
| Placing, copy, paste, clear of accents, and the FX track | pattern bytes of all 13 tracks identical to PF09 |
| Opened from the mixer, and under a bank lock (lock still there after) | pass |
| Linked with Improved Modulation 0.8.0 too | links; a FIX + knob assignment shows here; FIX held in the box leaves knobs here |
| Random keys, 14 s each with RECORD: 8 runs opening the box every 1.2 s, 4 general | no exception; all answer. One ends on PASTE PATTERN?, which never finishes in the emulator on stock either |
| Same with Improved Modulation: 4 + 3 runs | no exception, all answer |

Not tested: a real unit, song mode, project load with the box open, sound pool, how the knobs feel, CPU load on the unit (the module runs on the UI only).
