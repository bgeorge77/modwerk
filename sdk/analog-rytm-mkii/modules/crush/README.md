# Crush

An Analog Rytm MKII mod by bgeorge77. Version 0.2.0-experimental, OS 1.74, core-ar2 0.7.

## Overview

BR on the SAMPLE page becomes one crush control. Bit depth and sample rate fall together along one curve, from clean, through an old 12-bit sampler at 32, to grunge. The steps follow the sound's own level, so a tail stays as crushed as the hit instead of buzzing or cutting off. The curve and the level-following steps are GRIT's, so the two sound alike.

| BR | Bits | Rate |
| --- | --- | --- |
| 0 | clean (stock's own path, untouched) | 48 kHz |
| 16 | 14 | 35 kHz |
| 32 | 12 | 26 kHz |
| 48 | 10.5 | 17 kHz |
| 64 | 9 | 11 kHz |
| 80 | 7.5 | 7 kHz |
| 96 | 6 | 4.6 kHz |
| 112 | 4.4 | 3 kHz |
| 127 | 3 | 2 kHz |

The table is `crush_curve` in `src/crush.s`, a knot every 16 BR. Values between glide. BR keeps its parameter: it saves with the sound and the kit, and takes locks, scenes and LFOs as on stock.

## How it differs from stock's BR

- **Rounds to the nearest step.** Stock rounds down, so anything under one step flips between zero and one full step below zero until the sample ends: a faded tail turns into a loud buzz.
- **Steps follow the level.** The bits in the table are counted from the voice's own level, not from full scale: a followed peak of the sample layer (before LEV), which falls by 1/64 each audio block and starts afresh on a new note. A quiet tail keeps the same number of steps as the hit. Up to 0.1.0 the step was a fixed size, so a tail went clean, then coarse, then silent.
- **Lowers the sample rate too.** A plain sample and hold in front of the bit reduction, with hard edges. Stock has none. (0.1.0 softened the edges at 24 kHz and below; 0.2.0 does not, the owner preferred GRIT's sound.)
- **Follows the pitch.** From BR 32 up the hold rate follows the sample's pitch: tuned down an octave, the rate halves, as on a sampler that plays slower to tune down. Below 32 this comes in gradually. Tuning up never raises the rate above the table's.
- **A gentler curve.** Stock jumps to about 10 bits at BR 1 and ends near 1 bit. This starts at 16 bits and ends at 3.

## Changes to stock flows

- **BR sounds different.** What changes: every BR value above 0. Why: the owner found stock's BR to be noise more than character. What you hear: the table above. A sound saved with BR above 0 on stock plays with this curve here, and back with stock's on stock OS. It applies only in a build with this mod.

## How it works

One site in stock's sample engine, 0x4011cecc, in the gain stage that ends each voice's block. With BR 0 stock's code runs untouched. Otherwise `src/crush.s` is the gain stage: stock's level ramp and output scale, with the level follower, the hold and the rounding added. It runs inside stock's sample engine, not on `ev_render_in`.

## Cost

By instruction count from the code, for each voice in each audio block: stock's gain stage is about 290. With BR at 0 this adds 4. With BR above 0 the stage is about 360 at BR 127, 500 at BR 32 and 630 just above 0 (each sample the hold takes costs 9). Of that the level follower is about 85, with one divide. A voice's hold rate and step share are worked out only in a block where its BR or pitch has changed (about 60 more); otherwise they are read from its record. 0.1.0 was 350 to 520. Not measured on a unit.

## Limits

- 0.2.0 is emulator only so far; not heard on a unit.
- Not tried beside Improved SMPL, whose RATE can stop a sample: the hold then keeps its value until the sample moves again.
