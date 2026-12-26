# One-Way LFO

Five more waves on the LFO page's WAV knob that move only one way from the parameter's value: TRI+, SIN+, SQR+, SAW+, RND+. Version 0.1.0-experimental, for the Analog Rytm MKII on OS 1.74. Emulator only.

## Tutorial

1. Open a track's LFO page (the FX track's too) and turn WAV right, past RND: TRI+, SIN+, SQR+, SAW+, RND+. The picture sits on a floor line.
2. Turn DEP right of 0: the LFO only adds to the destination. Left of 0: it only takes away.

## How it behaves

Stock's TRI, SIN, SQR, SAW and RND swing to both sides of the knob; EXP and RMP already go one way. The new five have stock's speeds, so the tempo sync settings mean the same.

- TRI+ and SIN+ start at the knob's value, reach DEP half way and come back. SQR+ is on for the first half. SAW+ starts at DEP and falls to the knob's value. RND+ picks between 0 and DEP; SPH is its slew, as with RND.
- MOD ONE ends at the knob's value (SAW+ backwards ends at DEP, as EXP does). MOD HALF stops where the wave is half way: TRI+ and SIN+ stay at DEP, SQR+ at the knob's value, SAW+ half way.
- WAV can be locked on trigs and is saved with the kit, as on stock. On stock firmware or a build without the module the five play as RND.

## How it works

Eight sites and one table value. Stock's LFO routine looks waves up by number; the module gives it longer tables (`0x4009e8c8`, `0x4009e8f2`, `0x4009e8fc`, `0x4009ea0a`) and raises its limit (`0x4009e88c`). RND+ is stock's RND, lifted at `0x4009ea9e`. `0x400fb5ea` and `0x400fed82` add the names and pictures, `0x401c09a4` is WAV's highest value.
