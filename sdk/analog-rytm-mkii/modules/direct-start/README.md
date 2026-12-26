# Improved DIRECT START

In stock's DIRECT START mode, a pattern picked on the beat or a little after it starts at once and stays on the grid. Stock makes it wait for the next 16th. Version 0.2.1-experimental, for the Analog Rytm MKII on OS 1.74. Split off from Bank Lock 0.1.0, where it ran on one unit; emulator only since the split.

## Tutorial

1. Press FUNC + BANK B: PTN: DIRECT START, stock's own pattern mode.
2. Press PLAY, hold a BANK key and press a TRIG key on the beat.
3. The new pattern starts at once, on the grid, even if the press came a little late.

## Repeat while FUNC and TRIG are held

1. In DIRECT START mode, playing, hold a BANK key, then hold FUNC and a TRIG key, in either order. REPEAT STEP 1 shows.
2. The picked pattern's first step sounds on every step for as long as both are down (every 16th at pattern speed 1x). With FUNC still down, press the TRIG key again, or another one after letting go of the first, to repeat again.
3. Let go of either one: the pattern runs on from step 1.

BANK goes down before FUNC, as FUNC + BANK picks the pattern mode. Two TRIG keys down at once end the repeat. STOP ends it. With Bank Lock 0.2.1 the lock stands in for the BANK key.

## Always on

There is nothing to switch on: with the mod installed, DIRECT START works this way however the pattern is picked in pattern select (BANK held, CHOOSE PTN, or Bank Lock if it is installed).

## How it behaves

Stock restarts on the next 16th, counted from one pulse (1/24 of a quarter note, about 20 ms at 120 BPM) before a 16th sounds. A pick that close before a 16th, or any time after it, waits for the following one, so a tap on the beat that comes a little late restarts a whole 16th late.

With this mod, a pick from one pulse before a 16th to two pulses after it counts for that 16th:

- Before the 16th sounds: the new pattern's first step sounds on it, in place of the old pattern's.
- After it: the new pattern's first step sounds at once (within a pulse) and the pattern runs as if it had started on that 16th, so its second step falls on the next 16th. Nothing drifts.
- Later in the step, the pick is stock's: the restart is on the next 16th.

MIDI clock out is not disturbed. On an external clock nothing changes. SEQUENTIAL, DIRECT JUMP and TEMP JUMP are stock's. (Inside Bank Lock 0.1.0 this code also caught DIRECT JUMP, and an early pick there left the new pattern a 16th ahead. That is gone.) Song mode, chains and MIDI program changes do not pass through it.

`LATE` in `src/main.c` sets the share of a step that counts for the 16th just passed (2 = the first half of the counter's step).

## How it works

One site: `0x4003e9d0`, where stock's pattern select asks the sequencer for the change (`0x4009c608`). The mod asks as stock does and, inside the window, sets stock's own countdown (`0x405c8d94`) to one pulse, so stock restarts by itself. For the few milliseconds after it, a routine at the end of the audio block (`ev_render_out`) gives the sequencer its next quarter pulses early, moving the sequencer's time on with them, until the pattern has made up the pulses it started late, and holds MIDI clock off for exactly those pulses. Outside those milliseconds the routine is three tests. While the repeat is on, it asks stock for the next restart whenever none waits, so every restart is stock's own and on its grid. No storage.
