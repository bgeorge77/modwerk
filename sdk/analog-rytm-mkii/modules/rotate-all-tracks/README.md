# Rotate All Tracks

An Analog Rytm MKII mod by @bgeorge77. Version 0.2.3-experimental, for OS 1.74 on the Modwerk base (core-ar2 0.7). No mod storage: it saves nothing of its own. What has been tested where is in [TESTING.md](TESTING.md).

## Overview

A live recording can come out as a good groove that sits a step early or late. Stock's FUNC + LEFT and RIGHT in GRID RECORDING move one track by a step, so putting it right means doing that on every track. This mod does all twelve tracks and the FX track with one press, and can set the pattern's first beat by ear.

## Controls

In GRID RECORDING:

| Keys | What it does |
| --- | --- |
| FUNC + UP | Rotates every track one step later |
| FUNC + DOWN | Rotates every track one step earlier |
| FUNC + LEFT or RIGHT | Rotates the active track only, as in stock |

The screen says `ROTATE ALL TRACKS` each time. The opposite key takes it back. Outside GRID RECORDING nothing is moved.

While the pattern plays, DOWN can also set the first beat:

| Keys | What it does |
| --- | --- |
| FUNC + DOWN, hit on the ONE and held | Four boxes count ONE two three four. On FOUR the step that played at the hit becomes step 1 of every track, and the screen says `FIRST BEAT SET` |
| Let DOWN go before FOUR, or press NO | Nothing changes. FUNC + NO also does what it does in stock |

FUNC can be let go once DOWN is down. A tap on DOWN (under about 0.3 s) rotates one step earlier, when the key comes up. Stopped, DOWN acts at once and repeats, as UP always does.

## Usage

Trigs take everything on their step along: parameter locks, conditions, retrigs, micro timing, trig mutes, accents and slides. Swing trigs stay on their steps, as with stock's keys.

### Quick tutorial

1. Press RECORD for GRID RECORDING, with a pattern that has trigs on a few tracks.
2. Hold FUNC and press UP. The screen says ROTATE ALL TRACKS, and every trig sits one step later.
3. Hold FUNC and press DOWN. Everything is back where it was.
4. Press PLAY. Hold FUNC and hit DOWN where you hear the ONE, and keep DOWN down while four boxes count the beats.
5. On FOUR the screen says FIRST BEAT SET: the step you hit is now step 1 of every track. Let go before FOUR and nothing changes.

A track rotates within its own length, so what falls off its end comes back on its first step. Tracks of different lengths each wrap at their own end.

## How it works

One word of the OS changes: the key routine of the sequencer's main view (`0x401cc934`). FUNC + UP or DOWN turns each of the thirteen tracks' steps with their locks. Every other key goes on to stock.

Setting the first beat turns each track by its own number of steps, so that the step nearest to the hit becomes its step 1, and moves the sequencer's position by the same number. Each track is changed with interrupts masked, so the same hits go on and nothing jumps. Swing stays on its steps: when the ONE was an odd number of steps in, hits that were late come on time from FOUR on, and the others come late. The count follows the sequencer's own pulses, and runs on `ev_tick` and `ev_draw`.

- **Euclidean tracks:** TRO turns too, so the pulses move with the rest.
- **FX track:** the retrig settings of a step without a retrig stay on that step. Stock plays nothing from them.
- **Page loop:** setting the first beat turns the looped steps only: the ONE becomes the loop's first step.

## Changes to stock flows

FUNC + UP and FUNC + DOWN do nothing on the main screen in GRID RECORDING on stock OS 1.74, pressed or held, so no stock gesture is replaced and there is nothing to switch off. Against 0.1.0 one thing differs: DOWN held while the pattern plays counts to set the first beat, where it repeated before. Checked in rytm-emu, and left to stock:

- A held TRIG: UP and DOWN open its retrig menu.
- CHROMATIC mode, where FUNC + UP and DOWN move the pads by an octave. Press CHRO to leave it first.
- STEP RECORDING, LIVE RECORDING and recording off.
- The windows and menus that use UP and DOWN, such as ACCENT, SWING, SCALE and the lists.

## Compatibility and limitations

OS 1.74 only. No other library module changes `0x401cc934` or takes these keys on the main screen. Improved Machine Browser and Improved SMPL use FUNC + UP and DOWN in their lists, which take the keys first.

- A track at another speed moves by one of its own steps, so its place in time changes by more or less than the others'.
- While the pattern plays, rotating later repeats one step once and rotating earlier skips one.
- UP kept down repeats, and so does DOWN while stopped, about 13 steps a second, as stock's FUNC + LEFT and RIGHT do. During a long hold the loading icon can show beside the kit name while the unit saves the pattern in the background.
- There is no separate undo. The opposite key takes a step back; after FIRST BEAT SET, UP or DOWN while stopped can turn the tracks on, but tracks of different lengths may have moved by different amounts.
- The count is four beats at every pattern length. When the master length is shorter than a track, only the steps you hear turn, and the rest stay where they are.
- A trig before the ONE moves to the end of the loop, so with an A:B condition it plays on the other pass.
- The count needs the edited pattern to be the one playing. The pattern's end moves with the ONE, so a track or page loop that the pattern length cuts short is cut at another place.
- In SONG mode the count sets the ONE of the pattern that plays; the row then ends at the new ONE. If the song moves to another pattern before FOUR, nothing changes.
- SONG mode and external clock are tested in the emulator only. Not tested: rotating while a pad is held in recording.

## Tests and measurements

Memory: 10,864 bytes of the shared mod area, most of it room to prepare a track's steps aside. Load: none in the audio path. [TESTING.md](TESTING.md) has the tests and what is still open.

## Screens and audio

![The main screen in GRID RECORDING with the ROTATE ALL TRACKS message](media/rotate-banner.png)

![SET THE ONE with two of four boxes filled](media/count-two.png)

![The main screen with the FIRST BEAT SET message](media/first-beat-set.png)

Captured in rytm-emu ([capture record](media/capture.json)). It moves trigs and makes no sound of its own, so there is no audio preview.

## Authorship and licences

Idea and design by @bgeorge77. Original work, GPL-3.0-or-later. Addresses of the stock OS are cited, never its bytes. The captures show Elektron's interface: see [media/LICENSE.md](media/LICENSE.md).
