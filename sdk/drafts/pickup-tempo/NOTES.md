# Pickup Tempo & Future Standalone Tape Machine — Engineering Notes

Running log of hardware observations, baby-step checks, and architectural notes toward a dedicated tape-style looper machine on Elektron Octatrack MKII (OS 1.40C, Modwerk release base 0.8.4).

> Compliance note: zero stock firmware bytes are recorded here — addresses and behavior notes only.

---

## 1. Hardware Trial Log

### v0.3 (`853ffa424f625424...`, 10 sites)
- 180s RAM trial passed (`refusals 0`, no crash/stall/freeze).
- `TMPO` (`GRAB` / `OFF`, Page 2 slot A) stops Pickup from overwriting project BPM.
- `TSTR` (`OFF` / `AUTO` / `NORM` / `BEAT`, Page 2 slot E) unlocks raw unstretched playback on Pickup.
- Overdub worked with `TMPO = OFF` + `TSTR = AUTO` + `PTCH = 0`, but triggered `P%d DUB ABORTED` with `TSTR = OFF`.

### v0.4 (`ae06f7df3cf1283a...`, 11 sites)
- Added `pt_dub_check` detour at `0x40006C92` (10 bytes): when effective `TSTR == OFF` (`0x1c(%a5) == 0`, or `AUTO` with `SampleSettings->tstr == 0`), skips stock's tempo-nudge (`0x40006c98`) and `bpm24 == tempo24` (`0x40006c9c`) overdub-abort checks while keeping the `PTCH == 0x4000` (`0x40006ca8`) check.
- Trial 1 (180s RAM trial): passed (`ticks 496009`, `refusals 0`, rolled back cleanly).
- Trial 2 (180s RAM trial): passed (`ticks 581585`, `refusals 0`, rolled back cleanly).
- Trial 3 (180s RAM trial): passed (`ticks 145885`, `refusals 0`; `enter: unsafe` while unit was still playing at 180s, then auto-rolled back cleanly to `running: null`, `generation: 2`).
- Trial 4 (180s RAM trial): passed (`ticks 170573`, `refusals 0`).
- Trial 5 (180s RAM trial): passed (`ticks 239188`, `refusals 0`, rolled back cleanly, `generation 6`).
- **Observed on MKII:**
  - Initial recording (`REC1`) works with any `PTCH` setting; with `TSTR = OFF` and `PTCH` lowered, the loop plays back slow and lowered in pitch (true varispeed, no timestretch).
  - Overdub works cleanly at `PTCH = 0` with `TMPO = OFF` + `TSTR = OFF`.
  - Attempting to overdub with `PTCH != 0` (or changing `PTCH` while overdubbing) still triggers `P%d DUB ABORTED` (expected — stock's overdub writer at `0x400072c8` writes 1:1 at 1.0× speed; initial `REC1` works at any `PTCH`, subsequent overdub requires `PTCH = 0`).
  - **Baby Step 1 PASSED (Trial 2):** With `TMPO = OFF` + `TSTR = OFF` + `PTCH = 0`, changing project TEMPO up/down during playback and while actively overdubbing works cleanly with no pitch/speed change and no `P%d DUB ABORTED`.
  - **Baby Step 2 PASSED (Trial 3):** `LEN` behavior (`OFF / x1 / x2`, single and multi-track Pickup) works as expected.
  - **Baby Step 3 PASSED (Trial 4):** `DIR` (`FWD` / `REV` / `HOLD`) and `GAIN` (sound-on-sound overdub decay) worked perfectly with `TMPO = OFF` + `TSTR = OFF` + `PTCH = 0`.
  - **Baby Step 4 PASSED (Trial 5):** `QREC`, `QPL`, `RLEN`, `OP` (`ONE2` and `HOLD`), transport `PLAY`/`STOP`, and `TMPO = GRAB` stock parity all worked cleanly (`OP = ONE`: Not tested).

### v0.4.1 (`7edecf222c229b17...`, 11 sites — widget-only UI tweak)
- Changed only the `TMPO` Page 2 slot A widget pointer (`0x400d3776`) from `0x40045a2c` (PICKUP `OP` custom icon) to `0x40046f10` (`MODWERK_PAGE_SWITCH`, stock's simple 2-position selector matching `TSTR`'s `0x40046c28` style). Zero code or behavior changes.
- **90s RAM trial PASSED:** `ticks 285880`, `refusals 0`, rolled back cleanly (`generation 8`). Visual check confirmed the new `TMPO` selector icon looks clean.
- **Kept on MKII (`--accept`):** `ticks 300711`, `refusals 0`, `accepted`, `normal, generation 9, active 7edecf222c229b17…` (verified via `status` at `ticks 301770`) for deeper real-world testing before publishing.
- **Next step:**
  - Deep real-world testing on the MKII, then **Baby Step 5** (package `pickup-tempo` as a Modwerk module draft PR) or starting the standalone Tape Machine.

---

## 2. Baby-Step Plan (Extending Stock PICKUP First)

1. **Baby Step 1 — Project TEMPO & Nudge Stability (DONE — passed on v0.4 Trial 2):**
   - With `TMPO = OFF` + `TSTR = OFF` + `PTCH = 0`, changing project TEMPO up/down while playing and while actively overdubbing passed with no pitch/speed change and no `P%d DUB ABORTED`.

2. **Baby Step 2 — `LEN` Parameter & Multi-Track Pickup Behavior (DONE — passed on v0.4 Trial 3):**
   - **OS 1.40C `LEN` mechanics (Page 1 slot C, `0..4` = `OFF / x1 / x2 / x4 / x8`, read at `0x40006378`):**
     - Master Pickup state lives in `0x400d7c4c` (master track index, `-1` if none), `0x461054f0` (master loop length in samples), and `0x461054ec` (bitmask of slave/active Pickup tracks).
     - Slave lock (`0x400069fc..0x40006b08`): when a second Pickup track records with `LEN != OFF` and a master Pickup exists (`0x461054f0 > 0`, `track != master`), stock forces its loop length to `master_len << (LEN - 1)` and copies the master's `bpm24` (`+0x114`) and `bars*100` (`+0x11c`) into the slave's `SampleSettings`.
     - Master reassignment (`0x40006730`): when the master Pickup track stops/clears, stock reassigns master to the next active Pickup track in `0x461054ec` (or clears `0x400d7c4c = -1`, `0x461054f0 = 0`).
   - **Hardware result:** Single-track and 2-track `LEN` behavior worked as expected.

3. **Baby Step 3 — `DIR` (`FWD` / `REV` / `HOLD`) & `GAIN` (sound-on-sound overdub decay) (DONE — passed on v0.4 Trial 4):**
   - `DIR` (`FWD` / `REV` / `HOLD`) and `GAIN` (sound-on-sound decay) worked perfectly with `TMPO = OFF` + `TSTR = OFF` + `PTCH = 0`.

4. **Baby Step 4 — `QREC`, `QPL`, `RLEN`, `OP`, transport `PLAY`/`STOP`, and `TMPO = GRAB` stock parity (DONE — passed on v0.4 Trial 5):**
   - `QREC`, `QPL`, `RLEN`, `OP` (`ONE2` and `HOLD`), transport `PLAY`/`STOP`, and `TMPO = GRAB` stock parity all worked cleanly (`OP = ONE`: Not tested).

5. **Baby Step 5 — Scope & Packaging of `pickup-tempo` v1.0:**
   - Package `pickup-tempo` cleanly as a focused stock PICKUP Modwerk draft PR before starting a standalone Tape Machine.

---

## 3. Trail of Notes: Creating a Separate Tape Machine

Long-term goal: a dedicated tape-player / tape-looper **track machine** in the Octatrack machine chooser alongside FLEX / STATIC / PICKUP, without overloading stock PICKUP.

### A. Modwerk Track Machine Registration (`docs/module-guides/machines.md`)
- Register in the USB base's `ot_machines` table (chooser rows 5–12; chooser scrolling is handled by the base).
- Build parameter page descriptors with `modwerk_page_control()` (`sdk/machines/octatrack/include/modwerk_page.h`) — switches for small ranges, knobs for 128-value controls; set `SETUP_ALL` if SRC SETUP uses encoder E, and `LIST` if the machine has no sample pool (double-tap opens the machine list).
- Contribute a custom `START` callback via `ot_machine_starts` (`MODWERK_MACHINE_START`), respecting `ev_trig_muted`.
- Implement a ColdFire `render(track, ping, start, end)` callback writing to the packer cursor (`*(uint32_t *)0x80001c80`, Q26 rate `0x04000000`, L/R 16-bit samples in high halfwords) so stock's filter, AMP, LFOs, scenes, and FX1/FX2 follow automatically.
- Profile with DTCN3 to stay within the base's 80% (~290 µs) frame guard and declare `resources.cpuPrice`.
- Cover parameter locks, LFO destinations, Part save/reload, safe fallback when the module is removed, and verify neighboring stock tracks remain untouched.

### B. Core Tape-Machine Mechanics to Own
1. **Buffer ownership / recording source:**
   - Decide between reusing the track's existing Recorder Buffer (`R1..R8`, slots `128..135`) vs a dedicated DRAM tape buffer.
   - Reusing `R1..R8` gives hardware REC SETUP input routing (`INAB`, `INCD`, `SRC3`), RAM management, Audio Editor visibility, and Save Sample Copy for free.
2. **Continuous varispeed playback head:**
   - Fractional phase accumulator advancing by `rate` per sample (`PTCH` + fine tune + optional wow/flutter LFO, smooth reverse through zero, start/stop inertia).
   - Smooth interpolation (linear or cubic/Hermite) + short loop-splice crossfade so free-length loops never click.
3. **True tape-style varispeed overdub (solving the `PTCH != 0` limitation):**
   - Stock Pickup's overdub (`0x400072c8`) writes 1:1 (16 samples/frame) at fixed 1.0× speed, which is why `PTCH != 0` aborts.
   - In a standalone tape machine, lock the **write head to the playback head's fractional position and direction** with resampling/decimation at the active varispeed rate (so overdubbing at `-12` stays 100% in sync and jumps `+12` when pitched back to `0`), support reverse overdub, and apply sound-on-sound decay (`old * decay + new_in`).
4. **Independent free-length loops:**
   - Free per-track loop lengths with no forced project BPM hijack or Master/Slave length lock unless explicitly opted in.
5. **Panel UX, transport & page layout:**
   - Because stock Pickup `REC1`/`REC2` shortcuts only activate on `machine_type == 4`, plan panel key hooks or trig/encoder controls for Record / Overdub / Play / Stop / Clear.
   - Candidate Page 1 (`SRC`): speed/pitch (`PTCH` / `SPD`), `DIR` (FWD/REV/STOP), `SOS`/`GAIN` (overdub feedback), `STRT`/`LEN` (loop window/splice), `WRBL` (wow/flutter), tape `MODE`.
   - Candidate Page 2 (`SRC SETUP`): tape quality/slew, splice crossfade, sync/quantize (`QREC`/`QPL`), input routing mode.
