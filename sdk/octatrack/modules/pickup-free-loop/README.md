# Pickup Free-Loop

Version 0.2.0-experimental · author: [@bgmw](https://github.com/bgeorge77) (`bgeorge77`)

## Overview

Pickup Free-Loop lets Octatrack Pickup machines grab a loop at the tempo you feel (in 3/4 or half time too) or loop without forcing their recorded tempo onto the project, and lets any Pickup track play back raw and unstretched. It adds a `TMPO` (`4/4` / `3/4` / `2/4` / `OFF`) control to slot A of PICKUP Page 2 (`SRC SETUP`) and unlocks `OFF` in `TSTR` (slot E) independently of `TMPO`.

Existing Pickup tracks keep stock defaults (`TMPO = 4/4`, `TSTR = AUTO`), so projects and stock workflows stay untouched until you change them.

## Controls

- **TMPO** (`PICKUP SRC SETUP`, encoder A): `4/4` / `3/4` / `2/4` / `OFF` (default `4/4`).
  - `4/4`: stock Octatrack behaviour; finishing or syncing a Pickup recording updates the project BPM. Stock guesses the tempo from the loop's length as a power-of-two number of 4/4 bars.
  - `3/4`: multiplies the tempo stock grabbed by 3/4, for loops in three. Two bars of 3/4 at 120 BPM are 6 beats, which stock reads as two bars of 4/4 at 160; `3/4` sets 120. Exact for 1, 2, 4 or 8 bars of 3/4.
  - `2/4`: halves the tempo stock grabbed (half time), never below 30 BPM. Two bars felt at 78 BPM, which stock reads as one bar at 156, set 78.
  - `3/4` and `2/4` scale the loop's own `BPMx24` and `AED:ATTR` `ORIGINAL TEMPO` together with the project tempo, so timestretch keeps the loop at its recorded speed. As in stock, only the recording that sets the project tempo changes it.
  - `OFF`: prevents Pickup record/sync paths from changing the project BPM and calls stock `set_sample_tempo` so the loop's internal `BPMx24`, tempo ratio table, bars metadata, and `AED:ATTR` `ORIGINAL TEMPO` all match the actual project tempo rather than a length-estimated perceived tempo.
- **TSTR** (`PICKUP SRC SETUP`, encoder E): `OFF` / `AUTO` / `NORM` / `BEAT` (default `AUTO`).
  - Adds `OFF` below `AUTO` on Pickup tracks. Only explicit `TSTR = OFF` bypasses stock's Pickup `NORM` clamp (`0x40007D9C`) to play unstretched and skip stock's tempo-nudge and `bpm24 == tempo24` overdub-abort checks while still enforcing unity `PTCH` (`0.0`). `TSTR = AUTO` keeps stock behaviour (even if a short recording's buffer has `TIMESTRETCH = OFF`).

## Usage

1. Assign an audio track to a **PICKUP** machine.
2. Hold **FUNC** and press **SRC** to open **PICKUP SRC SETUP** (Page 2).
3. Turn encoder **A** (`TMPO`) to **3/4** for loops in three, **2/4** for loops that grab at double the tempo you feel, or **OFF** so Pickup recordings do not modify project tempo.
4. Turn encoder **E** (`TSTR`) to **OFF** for raw, unstretched playback and free-running overdub.

## Quick tutorial

1. Set the project tempo (for example 120 BPM) and assign Track 1 as a PICKUP machine.
2. Open FUNC + SRC (SRC SETUP) and set TMPO = OFF and TSTR = OFF.
3. Record a free-length loop at an unquantized length (RLEN = MAX, OP = HOLD or ONE2), overdub onto it, and change project tempo: the project BPM stays independent and the loop plays unstretched.
4. For a waltz, set TMPO = 3/4 before recording two bars of 3/4: the project tempo is set to the tempo you played, not 4/3 of it. For a loop that grabs at double the tempo you feel, use TMPO = 2/4.
5. Set TMPO = 4/4 and TSTR = AUTO to return to stock Pickup behaviour.

## Stock-page change

- **What changes:** Adds `TMPO` (`4/4`/`3/4`/`2/4`/`OFF`, default `4/4`, drawn with stock's 3/4-position switch like `TSTR`) on PICKUP Page 2 (`SRC SETUP`) slot A, and lowers slot E `TSTR` minimum from `1` (`AUTO`) to `0` (`OFF`) so PICKUP Page 2 offers `OFF`, `AUTO`, `NORM`, and `BEAT`.
- **Why:** Lets Pickup grab 3/4 and half-time loops at their felt tempo, record and loop independently of the project tempo (`TMPO = OFF`), and play unstretched (`TSTR = OFF`).
- **Scope:** All UI pokes and runtime detours apply only while Pickup Free-Loop is installed; defaults remain `TMPO = 4/4` and `TSTR = AUTO` (including short `<= 0.71 s` buffers under `TSTR = AUTO`), leaving stock flows untouched until a track changes them.
- **Neighbouring flows checked:** Stock `TMPO = 4/4` / `TSTR = AUTO`, `NORM` / `BEAT`, `OP` (`ONE`, `ONE2`, `HOLD`), `LEN`, `DIR`, `GAIN`, `QREC` / `QPL`, `RLEN`, `PTCH`, and `AED:ATTR` `ORIGINAL TEMPO` (verified on 0.1.0; 0.2.0 not yet tested, see `TESTING.md`).

## Saved Parts

- Slot A stores `0` = `4/4`, `1` = `3/4`, `2` = `2/4`, `3` = `OFF`. A Part saved under 0.1.0 with `TMPO = OFF` stored `1`, so it opens as `3/4`; set it back to `OFF`.
- Saving a Part with `TMPO` other than `4/4` (nonzero in PICKUP Page 2 slot A) or `TSTR = OFF` (`0` in slot E, below stock's minimum `1`) stores those bytes in the stock Part record.
- Opening a Part saved under 0.1.0 on MKII **with Pickup Free-Loop removed** (Modwerk base `117eb07f2ebc8040`) or on **official stock OS `1.40C`**:
  - Slot A is empty (`---`, stock tempo-grab restored) and `TSTR` initially displays `OFF` while the byte remains `0`.
  - Pickup plays back with normal stock timestretch (`AED:ATTR` shows `NORMAL`).
  - All other settings in the Part remain intact.
  - Nudging encoder E (`TSTR`) snaps it back into stock `AUTO / NORM / BEAT` (unable to return to `OFF`).

## Compatibility and limitations

- Claims **PICKUP Page 2 slot A (`TMPO`)** and **PICKUP Page 2 slot E (`TSTR = OFF`)** (`11` stock-code sites: `4` detours, `1` symbol reference, `6` pokes).
- **MKI:** Not tested. Tested only on Octatrack MKII running OS 1.40C.
- Overdub with raw `TSTR = OFF` skips tempo-nudge and `bpm24 == tempo24` checks, while preserving the unity pitch (`PTCH = 0.0`) guard.

## Tests and measurements

See [TESTING.md](TESTING.md).

## Authorship and licences

Original ColdFire assembly, manifest, and documentation written by `bgeorge77` (`@bgmw`) under the [MIT License](LICENSE).

## Screens and audio

Captures below are from 0.1.0, when TMPO read `GRAB` / `OFF`.

![PICKUP SRC SETUP showing TMPO on GRAB in slot A and TSTR on AUTO in slot E.](media/ot-location.png)

![PICKUP SRC SETUP with TMPO switched to OFF in slot A and TSTR switched to OFF in slot E.](media/ot-controls.png)

These are actual headless `ot_emu` LCD captures (2x monochrome greyscale), not hardware results. See [TESTING.md](TESTING.md), [capture provenance](media/capture.json), and [media rights](media/LICENSE.md).

## Develop

- Hear it: `npm run module:dev -- pickup-free-loop` builds it and loads a RAM trial onto a connected Octatrack over USB.
- Check it: `npm run module:doctor -- --draft pickup-free-loop` validates the draft checks; `--release` validates publication readiness.
