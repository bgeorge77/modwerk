# Condition Lights

In GRID RECORDING, a trig with a trig condition (FILL, 1:2, 33%, PRE and so on) lights amber on the TRIG keys instead of red. Version 0.1.0-experimental, for the Analog Rytm MKII on OS 1.74. Emulator only.

## How it behaves

- Any condition set with TRC counts, FILL and NOT FILL and 100% included. Take the condition off and the trig is red again.
- A trig with locks still blinks, in amber if it has a condition.
- Lock trigs stay yellow and Euclidean pulses purple, with or without a condition.
- A PRB (probability) lock is a lock, not a condition: the trig blinks, as on stock.
- Works on the pads' tracks and the FX track, and follows LED INTENSITY.

## How it works

One site, `0x4003c4ee` (6 bytes), where stock's grid view pushes the level and hue for a key. For a red trig with a condition the mod pushes palette entry `0x72` instead, and sets that entry through stock's own routine (`0x40095ed4`), which sends it to the panel only when it changed. Stock leaves `0x72` unused. The colors are the `amber` table in `src/main.c`: red, green, 0 to 31, for the three LED INTENSITY settings.

It runs in the UI task when the grid's lights are redrawn. Nothing in the audio, nothing saved.
