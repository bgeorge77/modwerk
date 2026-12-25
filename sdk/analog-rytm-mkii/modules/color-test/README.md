# Color Test

COLOR TEST at the end of the GLOBAL menu puts a color on every pad and TRIG key, for choosing LED colors by eye on the unit.

1. Press GLOBAL, go down past SYSTEM to COLOR TEST and press YES.
2. UP and DOWN set the level, 1 to 30: how bright the colors look, not LED INTENSITY. Hold the key to run.
3. Tap a pad or a TRIG key. The screen names its color and shows the red, green and blue sent to the pad (0 to 15) and to the TRIG key (0 to 31).
4. NO goes back to the menu, and all lights are as they were. GLOBAL leaves it too.

Pads 1 to 12 and TRIG 1 to 12 have the same twelve colors: red, orange, amber, yellow, lime, green, teal, cyan, blue, purple, magenta, white. TRIG 13 to 16 are mint, sky, violet and pink.

While it is open the pads still play and PLAY and STOP still work. Every other key and the knobs wait.

## How the level works

Green light looks brighter than red, and red brighter than blue, so each color has its own gain (`colours` in `src/main.c`): blue 16/16, white and yellow 8/16. A color stops at full when its strongest part reaches 15 on a pad. The gains are a first guess.

## Sites

- `0x400a043e`, start of the routine that sends a light: a TRIG key's is held back while the test is open.
- `0x400a06da`, a pad's color on its way to the palette: held back and remembered.

The TRIG keys borrow palette entries 0x60 to 0x6f (Euclidean pulses), put back on the way out. No storage.
