# Improved GRID REC Indicators

An Analog Rytm MKII mod by @bgeorge77. Version 0.3.0-experimental, for OS 1.74 on the Modwerk base (core-ar2 0.7). It saves one setting, with the project. What has been tested where is in [TESTING.md](TESTING.md).

## Overview

In GRID RECORDING stock lights every trig red, whether it plays each time, only on FILL, or as a retrig. To find out you hold the trigs one by one. With this mod a trig with a trig condition lights amber and a trig with its retrig on lights a deep magenta red. It changes the TRIG key lights and nothing else, and a tick box turns it off.

## Controls

| Setting | Where | Default |
| --- | --- | --- |
| **GRID REC COLORS** | GLOBAL > CONTROL > SEQUENCER CONFIG, after SAMPLE POS RES. YES toggles it, LEFT unchecks, RIGHT checks | Checked |

Unchecked, the lights are stock's. The setting belongs to the GLOBAL slot, like the rows above it, and is saved with the project.

The lights in GRID RECORDING with it checked:

| Light | Meaning |
| --- | --- |
| Red | A trig without a condition or retrig, as on stock |
| **Amber** | The trig has a trig condition: FILL, PRE, 1:2, 33% or any other |
| **Deep magenta red** | The trig's retrig is on |
| Yellow | A lock trig, as on stock |
| Purple | A pulse of a Euclidean track, as on stock |
| White | The step that plays, as on stock |

A trig with parameter locks still blinks, in its color.

## Usage

The color follows the setting at once, while the trig is still held, on all twelve tracks and the FX track.

### Quick tutorial

1. Press RECORD for GRID RECORDING and set three trigs. All three are red.
2. Press TRIG for the TRIG page, hold the first trig and turn TRC to 1:2. The trig turns amber.
3. Hold the second trig, press RETRIG and switch it on with knob A. The trig turns deep magenta red.
4. Press PLAY. The amber trig plays every other time, the magenta one rolls, and the red one plays each time.
5. To go back to stock's lights, uncheck GRID REC COLORS in GLOBAL > CONTROL > SEQUENCER CONFIG.

Good to know:

- A trig with both a condition and its retrig on is amber.
- Every TRC setting counts as a condition, NOT FILL and 100% included. To remove one, hold the trig and push the TRC knob.
- Retrig counts when it is on for that trig. Its LEN, RATE and VEL do not matter, and the track's own RETRIG menu does not change the light.

## How it works

Two places in the OS change. The first is `0x4003c4ee`, six bytes in the grid view, where stock passes on the color for one TRIG key. For a red trig the mod reads the step's condition and retrig switch with stock's own routines and passes on palette entry `0x72` or `0x73` instead. It sets those two entries with stock's palette routine (`0x40095ed4`), which sends a color to the panel only when it changed. Stock leaves both unused. The colors have three brightness steps for LED INTENSITY.

The second, `0x400ec234`, adds the row to SEQUENCER CONFIG. The setting is one spare bit of the GLOBAL slot (38, 0 means on), not declared to the linker, so a build keeps the project layout of bg's other builds. For bg's own builds only: a release has to declare it.

It runs when the lights are redrawn, on the UI task. Nothing is added to the audio, sequencer or tick paths.

## Changes to stock flows

- **What changes:** in GRID RECORDING, trigs with a condition are amber and trigs with a retrig are magenta red, where stock lights both red.
- **Why:** it is the mod's whole purpose. The screen shows these settings for one held trig at a time; the keys show sixteen at once.
- **What a musician does differently:** nothing. All keys and pages work as before.
- **How to turn it off:** uncheck GRID REC COLORS in SEQUENCER CONFIG. The lights are stock's again at once.
- **Neighbouring flows checked:** playing, live recording, the PAGE and MUTE keys, FUNC + TRIG, the FX track and Euclidean tracks, against the base without the mod. See [TESTING.md](TESTING.md).

## Compatibility and limitations

OS 1.74 only. No other library module changes `0x4003c4ee` or `0x400ec234`, or uses palette entries `0x72` and `0x73`.

- Lock trigs stay yellow and Euclidean pulses purple, with or without a condition or retrig.
- PRB (probability) as a parameter lock is a lock, not a condition: the trig blinks, as on stock.
- Improved Configs and Live Rec Retrig Fix add rows to SEQUENCER CONFIG too; all rows show and work together.
- Another module that wants palette entries of its own cannot use these two.

## Tests and measurements

Memory: 816 bytes of the shared mod area. Load: none in the audio path. [TESTING.md](TESTING.md) has the tests and what is still open.

## Screens and audio

![SEQUENCER CONFIG with GRID REC COLORS checked](media/setting-on.png)

![SEQUENCER CONFIG with GRID REC COLORS unchecked](media/setting-off.png)

The two stock pages where a trig gets its color:

![The TRIG page with a trig held and TRC at 1:2](media/condition.png)

![The RETRIG window with a trig held and retrig on](media/retrig.png)

Captured in rytm-emu ([capture record](media/capture.json)). It makes no sound of its own, so there is no audio preview.

## Authorship and licences

Idea and design by @bgeorge77. Original work, GPL-3.0-or-later. Addresses of the stock OS are cited, never its bytes. The captures show Elektron's interface: see [media/LICENSE.md](media/LICENSE.md).
