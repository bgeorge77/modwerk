# One-Step Retrigs

Analog Rytm MKII, OS 1.74, core-ar2 0.7. By bgeorge77. Tested in rytm-emu only.

On stock every new trig carries the retrig settings LEN 1/4, RATE 1/16, VEL 0, whatever the track's RETRIG menu says, so splitting one step means turning LEN down each time. With this module a new trig carries LEN 1/16, RATE 1/32. Switch its retrig on and the step plays two hits.

| Control (a trig held in GRID RECORDING, RTRG tapped) | Action |
| --- | --- |
| Knob A, or UP | Retrig on: two hits in the step |
| Knob E (RATE) | 1/48 three hits, 1/64 four, 1/80 five |
| Knob H (VEL) | Velocity change spread over LEN; at LEN 1/16 the whole fade falls inside the step |
| Knob D (LEN) | As stock, for longer rolls |

With Quick Trig Conditions installed, use knob A: it takes UP and DOWN on a held trig.

## What it changes

Two constants in stock's step reset, 0x400c0b18, which runs when a trig is placed or removed: 0x400c0b76 `pea 46` to `pea 14` (LEN) and 0x400c0b82 `pea 9` to `pea 12` (RATE). No code, memory, storage or hook.

## Limits

- Trigs already in a pattern keep their settings. To renew one, remove it and place it again.
- LEN 1/16 is one step at 1x track speed.
- Live-recorded trigs also start at the new values; a stock RTRG + pad roll still records its own LEN and RATE.
- With Live Rec Retrig Fix, trigs recorded from slow rolls (1/16 and slower) carry the new values with retrig off.
- The track's own RETRIG menu (RTRG + pad) is untouched.
