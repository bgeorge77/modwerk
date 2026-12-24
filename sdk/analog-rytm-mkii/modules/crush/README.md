# Crush

An Analog Rytm MKII mod by bgeorge77. Version 0.1.0-experimental, OS 1.74, core-ar2 0.7.

## Overview

BR on the SAMPLE page becomes one crush control. Bit depth and sample rate fall together along one curve, from clean, through an old 12-bit sampler, to grunge. Quiet tails fade out instead of turning into a buzz.

| BR | Bits | Rate |
| --- | --- | --- |
| 0 | clean (stock's own path, untouched) | 48 kHz |
| 16 | 12.5 | 42 kHz |
| 32 | 11 | 36 kHz |
| 48 | 9.5 | 31 kHz |
| 64 | 8.5 | 27 kHz |
| 80 | 7 | 23 kHz |
| 96 | 5.6 | 11.5 kHz |
| 112 | 4.3 | 5.7 kHz |
| 127 | 3 | 3 kHz |

The bit depth falls from the start, so the crunch comes early; the sample rate stays high until about 80 and falls quickly after it, so the buzz of a low sample rate comes late. The table is `crush_curve` in `src/crush.s`, a knot every 16 BR.

Values between glide. BR keeps its parameter: it saves with the sound and the kit, and takes locks, scenes and LFOs as on stock.

## How it differs from stock's BR

- **Rounds to the nearest step.** Stock rounds down, so anything under one step flips between zero and one full step below zero until the sample ends: a faded tail turns into a loud buzz. Here silence stays silent.
- **Lowers the sample rate too.** A sample and hold in front of the bit reduction. Stock has none.
- **Follows the pitch.** From BR 32 up the hold rate follows the sample's pitch: tuned down an octave, the rate halves, as on a sampler that plays slower to tune down. Below 32 this comes in gradually, so low settings stay close to clean. Tuning up never raises the rate above the table's.
- **A gentler curve.** Stock jumps to about 10 bits at BR 1 and ends near 1 bit. This starts at 16 bits and ends at 3.
- **A smoothed hold.** At 24 kHz and below, the output sample in which the held value changes is a mix of the old and the new value, by where in it the change falls. A plain hold changes a little early or late each time, which adds a buzz of its own.

## Changes to stock flows

- **BR sounds different.** What changes: every BR value above 0. Why: the owner found stock's BR to be noise more than character. What you hear: the table above. A sound saved with BR above 0 on stock plays with this curve here, and back with stock's on stock OS. It applies only in a build with this mod.

## How it works

One site in stock's sample engine, 0x4011cecc, in the gain stage that ends each voice's block. With BR 0 stock's code runs untouched. Otherwise `src/crush.s` is the gain stage: stock's level ramp and output scale, with the hold and the rounding added. It runs inside stock's sample engine, not on `ev_render_in`.

## Cost

By instruction count, for each voice in each audio block: stock's gain stage is about 290. With BR at 0 this adds 4. With BR above 0 the stage is about 350 to 520, most where the rate is high (more samples to quantise). A voice's settings are worked out only in a block where its BR or pitch has changed (about 75 instructions more, with two multiplies and at most one divide); otherwise they are read from its record. On the owner's unit six crushed voices with a send effect ran at about 88 % of the block whatever the BR value (CR02, 23 December 2026).

## Limits

- Emulator only so far; not heard on a unit.
- Not tried beside Improved SMPL, whose RATE can stop a sample: the hold then keeps its value until the sample moves again.
