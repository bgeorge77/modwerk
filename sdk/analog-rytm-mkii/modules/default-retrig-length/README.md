# Default RETRIG Length

Analog Rytm MKII, OS 1.74, core-ar2 0.7. By bgeorge77. Tested in rytm-emu only.

On stock a trig's retrig always starts at LEN 1/4, four steps, and RATE 1/16. With this module LEN starts at the track's LEN from the TRIG page (1/16 unless you have changed it), and RATE at half of that, so the roll plays two hits. A trig with its own LEN lock goes by that. VEL and every key and knob are stock.

| LEN | RATE starts at |
|---|---|
| 1/32 | 1/64 |
| 1/16 | 1/32 |
| 1/8 | 1/16 |
| 1/4 | 1/8 |
| 1/2 | 1/4 |
| INF | 1/16, stock's |

## Details

- A LEN up to an eighth over a clean one starts as the clean one, because its half would fall between two RATEs: 1.06 and 1.13 start as LEN 1/16, RATE 1/32; .563 as 1/32; 2.13 and 2.25 as 1/8; 4.25 and 4.50 as 1/4; 8.50 and 9 as 1/2; 17 and 18 as one bar; 34 and 36 as two bars. All others keep their LEN.
- When half of the LEN is not one of the RATE settings, it takes the next slower one, which still gives two hits: LEN 1.50 gives 1/20.
- LENs of .313 (5/16 of a step) and up to two bars give two hits. Below that some give one, as 1/80 is the fastest RATE. Longer ones give more, as 1/1 is the slowest.
- LEN and RATE are filled in when the trig's RETRIG window opens. After that they are the retrig's own: changing the track's LEN does not change them.
- Only a retrig that still holds stock's untouched values (LEN 1/4, RATE 1/16, VEL 0) is filled in. One that is on, or that you have set up, is left alone. LEN 1/16 with RATE 1/32 and VEL 0 on a retrig that is off counts as untouched too (RT01 and RT02 gave that to trigs).
- A trig whose window was opened under RT03 keeps RATE 1/16. Remove the trig and place it again to get the new RATE.
- The track's own RETRIG menu (RTRG + pad) and live-recorded rolls are untouched.

## How it works

Three stock sites: the call before the window opens (0x4003d37e), and the two that switch retrig on (0x400e2f26 for UP and DOWN, the pointer at 0x400e3698 for knob A), which fill in a trig that joined after the window opened. UI task only, nothing added to storage.
