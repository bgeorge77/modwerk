# Improved GRID REC Indicators testing

## 0.2.0-experimental, 24 December 2026

rytm-emu only, build CL02: the PF09 performance set with this version, against PF09 with the same keys. The lockfile is identical.

| Check | Result |
| --- | --- |
| Retrig on, off, with the trig held | Deep red at once, red at once |
| Retrig on, then a condition added | Amber |
| Lock trig with retrig on | Yellow |
| Trig with a lock and retrig on | Blinks deep red |
| Playhead, FUNC loop, PAGE held, mixer open | Deep red and amber come back |
| Live-recorded rolls, then GRID RECORDING | New trigs red (retrig off on them), the rest unchanged |
| LED INTENSITY middle and low (setting written in memory) | Dimmer |
| Trigs, conditions and retrig flags after each check | Same as PF09 |
| Random key runs, 8 of 14 s, RECORD included | No CPU exception |

Not tested: a unit, EUC pulses on the lights.

## 0.1.0-experimental, 24 December 2026

rytm-emu only, in the performance set (PF06's modules, Fill Rec 0.2.1), against PF06 with the same keys.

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
