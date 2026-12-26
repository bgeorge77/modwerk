# One-Press Retrig

Analog Rytm MKII, OS 1.74, core-ar2 0.7. By bgeorge77. Tested in rytm-emu only.

Hold a trig in GRID RECORDING and press UP: its RETRIG window opens and retrig is on. On stock the first UP only opens the window, and it takes a second one to switch retrig on.

| With a trig held | Stock | This module |
|---|---|---|
| UP | opens the window, retrig as it was | opens the window, retrig on |
| UP again | retrig on | RATE one step faster |
| DOWN, or RTRG | opens the window | the same as stock |

- Several held trigs are all switched on.
- With the window open every key and knob is stock's: once retrig is on, UP and DOWN step RATE, and RTRG or knob A switches retrig off.
- To open the window without switching retrig on, use RTRG or DOWN.
- Quick Trig Conditions 0.2.0 takes UP on a held trig for itself. Beside it this module does nothing.

## How it works

One stock site, 0x4003d390, where stock asks whether the window is up already, just before it opens it. UI task only, nothing added to storage.
