# Default RETRIG Length

Analog Rytm MKII, OS 1.74, core-ar2 0.7. By bgeorge77. Tested in rytm-emu only.

On stock a trig's retrig always starts at LEN 1/4, four steps. With this module it starts at the track's LEN from the TRIG page (1/16 unless you have changed it). A trig with its own LEN lock starts at that. Everything else is stock: RATE starts at 1/16, VEL at 0, and every key and knob does what it did.

At LEN 1/16 and RATE 1/16 a step plays one hit, so turn RATE up to split it: 1/32 two hits, 1/48 three, 1/64 four, 1/80 five.

## Details

- The LEN is filled in when the trig's RETRIG window opens, so the window shows it, and again when retrig is switched on there. After that it is the retrig's own: changing the track's LEN does not change it.
- Only a retrig that still holds stock's untouched values (LEN 1/4, RATE 1/16, VEL 0) is filled in. One that is on, or that you have set up, is left alone. Trigs placed under RT01 or RT02 (LEN 1/16, RATE 1/32) count as untouched too.
- LEN INF on the track makes a retrig that lasts until the track's next trig.
- The track's own RETRIG menu (RTRG + pad) and live-recorded rolls are untouched.

## How it works

Three stock sites: the call before the window opens (0x4003d37e), and the two that switch retrig on (0x400e2f26 for UP and DOWN, the pointer at 0x400e3698 for knob A). UI task only, nothing added to storage.
