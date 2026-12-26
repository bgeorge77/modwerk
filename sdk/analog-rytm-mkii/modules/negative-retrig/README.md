# Negative Retrig

A trig's retrig can run up to the trig instead of away from it: a roll into the snare, or
with two hits a flam, from one trig that stays on the beat. The steps before stay free.

For the Analog Rytm MKII, OS 1.74.

## Use

1. In GRID RECORDING hold a trig and tap RTRG (or press UP or DOWN).
2. Turn knob D (LEN) left. At one hit it stops for a moment; keep turning and LEN goes
   negative. Further left is a longer run-up, to -1/1. Turn right to come back out.
3. RATE and VEL are what they always were. VEL is how much the level changes over LEN going
   away from the trig, so a VEL below 0 starts quiet and swells into the trig.

Levels follow the trig, the track's VEL and accents. A flam is the shortest run-up:
LEN -1/32 at RATE 1/64, for example.

## Good to know

- An earlier trig on the same track cuts the run-up short.
- A run-up reaches back over the loop's end into the last pass. On the first pass after PLAY
  there is none into step 1. When you change patterns, step 1 of the new one gets only what
  fits in the step before it: a flam, or a roll's last hits. In a chain or a song the old
  pattern's run-up into step 1 plays over the change.
- Right after a DIRECT START or DIRECT JUMP the first run-up has only the hits there is still
  time for.
- A trig's condition or probability is decided once, for the run-up and the trig together.
- RATE 1/1 and 1/2 have no negative.
- A step that repeats by itself (a roll) plays without its run-up.
- Without this module the trig plays once, on its step.

## How it is stored

In the step's own retrig bytes: RATE 17 to 31 stands for a negative LEN, 15 more than the
real RATE. Stock uses 0 to 16 and saves five bits. Nothing else changes in a pattern.

## Two things stock does

- After DIRECT START and DIRECT JUMP, `0x412f5a03` (the pattern to come) goes on naming the
  pattern that plays, until STOP. Only another pattern there is still to come.
- A retrig whose start is further back than its LEN never ends: the time left (`0x42ade0e4`)
  starts at zero or below, which stock takes for INF. So no run-up is placed in the past.

## Code

`src/engine.c` plays it, in the sequencer's interrupt. `src/window.c` is the RETRIG window.
Works with or without Retrig LEN in Hits. With Quantize Retrig to Swing in the same build, that
module should leave events alone whose byte 29 is 0xff: a run-up is already evenly spaced
back from the (swung) trig.
