# Modulation Page: test report

All in rytm-emu, on WC10's whole set plus this module. Nothing here was run on a unit. The project lock is identical to WC10's.

| Check | Result |
|---|---|
| FUNC + FIX one to four times, 200 runs with varied timing (on WC09's set) | velocity, aftertouch, closed, velocity: 200 right |
| LEFT, RIGHT, NO; FUNC + FIX held down | pass; a long hold opens the first page only |
| Knobs E to H: up, down, limits, FUNC + turn = 0 | pass |
| Knobs A to D on both pages: turn, push, YES keeps, NO restores, another knob keeps the first | pass |
| List open, then the other page or another track | list closes, old parameter back |
| Fixed velocity: DOWN, LEVEL, AUTO, FIX on and off with the box | pass |
| Aftertouch amount set here, then SOUND SETTINGS > AFTERTOUCH | same parameter and amount |
| Velocity mod set here, then the ACCENT page and its list | same; its list is left alone |
| Tracks BD, SD, CB; FX track | as designed; stock's box on FX |
| From the mixer, under a bank lock, while playing | pass; the mixer is back after NO |
| With Improved Modulation 0.8.0 linked too | links; FIX + knob and CHRO + knob links show on the pages; FIX held in the box leaves the knobs here |
| 0.2.0: pad and arrow at pressure 0, 80 and 127 | same pixels as the approved mockup |
| 0.2.0: MIDI channel pressure while the page is open | arrow, pad and number follow; back to rest at 0 |
| 0.2.0: LEVEL up, down, limits, FUNC + LEVEL; UP and DOWN, tapped and held | pass; fixed velocity unchanged by them |
| 0.2.0: pressure set by hand, then the other page, NO, or another track | back to 0 |
| 0.2.0: pressure set by hand, then MIDI pressure | MIDI's value stays, nothing written over it |
| 0.2.0 on WC12's set: every check above again except the ones named for WC09's set | pass; lock identical to WC12's |
| 0.2.0: random keys with RECORD, 6 runs, and with Improved Modulation 2 runs | no exception, all answer |
| Random keys, 14 s each with RECORD: 8 runs opening this page or ACCENT every 1.2 s, 4 general | no exception, all answer |
| Same with Improved Modulation: 4 + 2 runs | no exception, all answer |

Not tested: a real unit, real pad pressure (the emulator's pads have none; MIDI pressure stood in for it), SONG mode, project load with the box open, sound pool, knob feel, CPU load on the unit (the module runs on the UI only).
