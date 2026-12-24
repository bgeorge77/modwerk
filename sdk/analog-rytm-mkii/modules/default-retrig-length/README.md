# Default RETRIG Length

Analog Rytm MKII, OS 1.74, core-ar2 0.7. By bgeorge77. Tested in rytm-emu only. Was One-Step Retrigs in RT01.

Switch a trig's retrig on and it lasts as long as the trig. LEN starts as the trig's own LEN: its lock if it has one, else the LEN on the TRIG page. It is never shorter than one step (1/16), so stock's default trig LEN of .75 still gives a full step to split. RATE starts at 1/32: two hits a step. On stock every trig's retrig starts at LEN 1/4, RATE 1/16.

| Control (a trig held in GRID RECORDING, RTRG tapped) | Action |
| --- | --- |
| UP, DOWN or knob A | Retrig on, with the trig's LEN |
| Knob E (RATE) | In one step: 1/48 three hits, 1/64 four, 1/80 five |
| Knob H (VEL) | Velocity change spread over LEN |
| Knob D (LEN) | As stock |

UP, DOWN and every other control work as on stock.

## Details

- The LEN is read when retrig is switched on. Changing the trig's LEN later does not change the roll.
- A retrig you have set up (LEN, RATE or VEL changed) keeps its values when switched off and on.
- A trig in an old pattern that still holds stock's defaults takes the new ones when its retrig is switched on. One whose retrig is already on is left alone.
- LEN INF on the trig makes a roll that lasts until the track's next trig.
- Trigs held together each take their own LEN.

## How it works

Two constants in stock's step reset (0x400c0b76, 0x400c0b82), and the two calls that switch retrig on in the trig's RETRIG window (0x400e2f26 for UP and DOWN, the pointer at 0x400e3698 for knob A) go through retrig_length_flag (src/main.c). UI task only, nothing added to storage.

- A live RTRG + pad roll records its own LEN and RATE, as stock. With Live Rec Retrig Fix, trigs recorded from slow rolls carry the new values with retrig off.
- The track's own RETRIG menu is untouched.
