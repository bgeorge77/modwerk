# Retrig LEN in Hits

Analog Rytm MKII, OS 1.74, core-ar2 0.7. By bgeorge77. Tested in rytm-emu only.

Hold a trig in GRID RECORDING, tap RTRG, and turn knob D: LEN moves by one RATE at a time, so each move adds or takes away one hit. RATE stays where you set it. On stock the same knob moves LEN in small fractions of a step that rarely fit the RATE.

LEFT and RIGHT do the same: each press takes away or adds one hit, and a key kept down repeats. So with a trig held, UP and DOWN step RATE and LEFT and RIGHT step LEN. On stock LEFT and RIGHT switched from this window to MICRO TIMING; let the trig go, hold it again and press LEFT or RIGHT for that, or hold FUNC with them.

Push knob D and turn it for the fine steps, the ones stock gives without the push. Stock's own push and turn, which moved LEN eight times faster, is gone.

| RATE | LEN goes |
|---|---|
| 1/16 | 1/16, 1/8, 3 steps, 1/4 ... |
| 1/32 | 1/32, 1/16, 1.50, 1/8, 2.50 ... |
| 1/64 | 1/64, 1/32, .750, 1/16, 1.25 ... |
| 1/24 | .625, 1.31, 1/8, 2.63 ... |

## Details

- LEN has fixed settings. When none fits exactly, as with 1/24, it takes the longest one that still plays that many hits.
- A LEN that is not on a whole hit goes to the nearest whole one in the direction you turn. The shortest is one hit, and INF comes after 128 steps.
- For very long rolls LEN's settings are far apart, so a move can add more than one hit.
- With several trigs held, each moves by its own RATE.
- Turning RATE does not change LEN. The track's RETRIG menu (RTRG + pad) is unchanged.

## How it works

With Negative Retrig in the build, LEFT at one hit goes on to a negative LEN, and RIGHT comes back, as with the knob.

Two stock sites in the RETRIG window's knob handler, both for LEN only: the knob reading (0x400e34de) and the pointer to the setter (0x400e34a4). A third, where the window hands on keys it does not use (0x400e3326), turns LEFT and RIGHT into a turn of knob D. UI task only, nothing added to storage. It works with or without Default RETRIG Length.
