# Shift All Tracks

Analog Rytm MKII, OS 1.74, core-ar2 0.7. By bgeorge77. Tested in rytm-emu only.

For the live recording that grooves but sits a step off: move the whole pattern at once.

- In GRID RECORDING, FUNC + UP moves every track one step later, FUNC + DOWN one step earlier. The screen says SHIFT ALL TRACKS. The opposite key is the undo.
- FUNC + LEFT / RIGHT still shifts the active track only, as on stock. Outside GRID RECORDING nothing is shifted.

## Details

- It is stock's own track shift, done for the 12 tracks and the FX track. Trigs move with their locks, conditions, retrigs, micro timing, trig mutes, accents and slides. Swing trigs stay on their steps.
- A track wraps within its own length. A track at another speed moves by one of its own steps.
- Euclidean tracks: TRO turns by one too, so the pulses come along (stock's shift moves only the trigs and locks under them).
- FX track: retrig settings of steps without a retrig stay in place. Improved EFGH keeps SWING's groove there, and the groove stays on its steps.
- While playing, a shift later repeats one step once, a shift earlier skips one.
- With a TRIG held UP and DOWN are stock's retrig keys. In CHROMATIC mode FUNC + UP / DOWN are stock's octave keys: press CHRO to leave it first. Windows that use UP and DOWN keep them.

## How it works

One word: the key slot of the sequencer's main view (0x401cc934). UI task only, no storage.
