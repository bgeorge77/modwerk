# Condition Lights testing

0.1.0-experimental, 24 December 2026. rytm-emu only, in the performance set (PF06's modules, Fill Rec 0.2.1), against PF06 with the same keys.

| Check | Result |
| --- | --- |
| Conditions set with FILL held, TRIG held + UP, TRIG held + FILL, the TRC knob; percentages and ratios in the factory pattern | Amber |
| Condition taken off, trig removed and placed again | Red |
| Lock trig, with and without a condition | Yellow |
| Trig with a lock | Blinks, amber or red |
| Playing: white playhead passes over amber | Amber comes back |
| FUNC loop (purple range) and PAGE held, then released | Amber comes back |
| Mixer open, bank lock on and off, STEP RECORDING, FX track, GRID RECORDING off | As PF06, but for the amber |
| LED INTENSITY low, middle, high (setting written in memory) | Dimmer amber |
| Random key runs, 12 of 14 s | No CPU exception; 6 compared with PF06 (before the Fill Rec fix), same tracks |

Not tested: a unit, EUC pulses on the lights, the look of the color.
