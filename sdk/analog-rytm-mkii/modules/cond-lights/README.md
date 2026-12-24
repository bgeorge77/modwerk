# Improved GRID REC Indicators

Clearer TRIG key lights in GRID RECORDING. Version 0.2.0-experimental, for the Analog Rytm MKII on OS 1.74. The module id is still `cond-lights`. It changes the trig lights only. Emulator only.

| Light | Meaning |
| --- | --- |
| Red | A plain trig, as on stock |
| Amber | The trig has a trig condition (FILL, 1:2, 33%, PRE and so on) |
| Deep magenta red | The trig's retrig is on |
| Yellow, purple, white | Lock trig, Euclidean pulse, playhead, as on stock |

## How it behaves

- A trig with both a condition and its retrig on is amber.
- Any condition set with TRC counts, NOT FILL and 100% included.
- Retrig counts when RETRIG is on for that trig. Its LEN, RATE and VEL do not matter, and neither does the track's own RETRIG menu.
- The light changes as soon as the setting does, while the trig is held.
- A trig with locks still blinks, in its color.
- Lock trigs stay yellow and Euclidean pulses purple, with or without a condition or retrig.
- A PRB (probability) lock is a lock, not a condition: the trig blinks, as on stock.
- Works on the pads' tracks and the FX track, and follows LED INTENSITY.

## How it works

One site, `0x4003c4ee` (6 bytes), where stock's grid view pushes the level and hue for a key. For a red trig with a condition or retrig the mod pushes palette entry `0x72` or `0x73` instead, and sets that entry through stock's own routine (`0x40095ed4`), which sends it to the panel only when it changed. Stock leaves both entries unused. The colors are the `colors` table in `src/main.c`: red, green and blue, 0 to 31, for the three LED INTENSITY settings. Retrig on is bit 1 of the step's word, a condition is the step's byte at 576 in the track.

It runs in the UI task when the grid's lights are redrawn. Nothing in the audio, nothing saved.
