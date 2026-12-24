# Fill Rec testing

## 0.2.1-experimental, 24 December 2026

Fixes a freeze in 0.2.0: FUNC held + a TRIG key that already has a trig, in GRID RECORDING, stopped the machine. Stock's FUNC + TRIG code jumps to `0x4003d710`, which was inside the six bytes 0.2.0 replaced at `0x4003d70c`. The site is now `0x4003d712`. No other site of this module, or of the modules it was linked with, has a stock branch into it.

rytm-emu, builds PF07 (test) and FR05 (`4be46717...`): FUNC + TRIG on trigs, lock trigs, empty steps, two keys at once and with FILL held, stopped and playing: every track the same as on stock 1.74. The grid and live recording checks give the same trigs and conditions as FR04. Random key runs (14 s each, RECORD included): 12 on PF07, 6 on FR05, no CPU exception; seed 4 froze 0.2.0.

## 0.2.0-experimental, 24 December 2026

rytm-emu, build FR04 (`5e7895b5...`): the 0.1.2 set below plus Quick Trig Conditions 0.2.0. GRID RECORDING, trigs and conditions read from the pattern in memory.

| Check | Result |
| --- | --- |
| FILL held, TRIG on an empty step, on two steps, with a long hold, on the FX track | New FILL trigs |
| FILL held, TRIG on a plain trig, on a trig with a ratio | Kept, condition is FILL |
| FILL held, TRIG on a FILL trig | Comes off; placed again without FILL it has no condition |
| FILL held, TRIG on a lock trig | A FILL trig |
| EUC on: a pulse with no trig, with a trig, tapped twice | FILL, and stays |
| FILL held after MUTE, CHRO or TEMPO was pressed | FILL trig |
| FUNC + TRIG with and without FILL, latched fill, not recording, STEP RECORDING, QPER held | As stock |
| Quick Trig Conditions: TRIG held, then FILL once, twice, three times; two trigs; a ratio; an EUC pulse | FILL, NOT FILL, none; both; FILL; FILL |
| Fill while playing | FILL first plays it, TRIG first does not |
| TRC on screen | Shows Fill |

With the base's SEND page or SEND FX page open: FILL held, latched and for one loop in LIVE RECORDING (0.1.2 and 0.2.0, page opened before or during the fill, knob turned while recording, pads, TRIG keys, CHROMATIC), and both GRID RECORDING gestures: FILL trigs every time. A user reports that 0.1.2 stops working on a unit with the SEND page open; not reproduced.

The live recording checks below were run again on FR04, with the same trigs and conditions as FR03.

## 0.1.2-experimental

Reported by bgeorge77 on an Analog Rytm MKII, 24 December 2026: FR03 works in use. No list of checks.

Version 0.1.2-experimental, 23 December 2026. rytm-emu only, build FR03 (`02e06356...`): Modwerk's send-bus base `9e3a63be`, Chorus, Flanger, Phaser, Wavefolder and LFO RND 1.2.1, linked on RR08's lockfile. Scripted keys; trigs and conditions read from the pattern in memory. Audited by two independent model reviews. 

All of these ran on the final FR03 and passed:

- FILL held, latched, one loop (16-step, 18-step and page-looped tracks), and one-loop fill set with the sequencer stopped
- One-loop fill's first and last steps, hits 3 to 30 M clocks either side of both ends, hits quantised onto step 1
- Existing trigs, trigs and lock trigs with a condition: kept. A removed trig's old condition: replaced
- FX track, two tracks at once, 40 fast hits, muted track, two track speeds (poked), pages 2 to 4 of 64 steps
- Pattern change while recording, latched and with a one-loop fill
- CHROMATIC mode, RTRG rolls, MIDI notes, tracks with EUC on (left as stock)
- GRID RECORDING and LIVE RECORDING without a fill: as stock's recorder
- Fill trigs play with fill on only; power off and cold boot keep them

Cost, measured on 0.1.1: about 110 to 190 instructions a recorded note without a fill, about 8,000 with one, nearly all in stock's own condition setter. 0.1.2 adds a little to that and about 16 instructions a track a loop in the sequencer.

Fixed on the way: 0.1.0 put FILL on Euclidean pulses; 0.1.1 took a one-loop fill's start and end a step early.

Not tested: a unit, external MIDI clock, SONG mode and chains, beside other modules that change live recording (Live Rec Retrig Fix, Silent Pad+Trig).
