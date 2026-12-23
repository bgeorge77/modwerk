# Pickup Free-Loop testing

Record only observed results with exact build, machine, and test conditions.

## 0.2.0-experimental (TMPO `4/4` / `3/4` / `2/4` / `3/8` / `OFF`)

Package `13a0a195a585e202` (`Pickup FreeLoop`, module `9b8547d4`, 468 bytes of code and data, 11 stock-code sites, 1062 bytes, SHA-256 `13a0a195a585e2027e2841ef1667549e529efb58e387bf8b3539e9bbdf20d750`). Everything under "0.1.0" further down is evidence for 0.1.0 (`GRAB` / `OFF`) only.

- **Rebuilt from a clean commit, 2026-12-22:** `scripts/build-modules-isolated.sh` in the pinned `modwerk-source-tools` image on commit `19c3de220524`, merged with `main` at `c6ce27805`, then `modules:import` and `octatrack:module-packages`. The package is byte for byte the one bgeorge77 has tried and kept on the MKII since 2026-12-19, so those reports are about the package this version ships.
- **Not yet run on the unit for 0.2.0:** `npm run test:procedure -- pickup-free-loop` with its unit steps, and `npm run device:price`. Until they have, `resources.cpuPrice` and `tests.qualification` still hold 0.1.0's record.

### In the emulator, 2026-12-22 (not hardware evidence)

Adapted `ot_emu` (octabam `f7d72906`), MKII panel, development twin `117eb07f2ebc8040` of base `0.8.5`, package `13a0a195` in timed RAM tests. The performance and screenshot runs ended with a clean rollback and no crash, stall, freeze or skipped track logged; the tempo run's session was closed before its test ended, so it has no verdict.

- **Slot A:** `4/4`, `3/4`, `2/4`, `3/8` and `OFF` each draw with their own icon, and the encoder stops at `4/4` and at `OFF`. TSTR shows `OFF`, `AUTO`, `NORM`, `BEAT`.
- **Saved Part:** a Part saved (Part menu, SAVE) with `TMPO = OFF` (stored `4`) and `TSTR = OFF` (`0`), then changed to `4/4` and `BEAT`, came back as `4` and `0` after RELOAD, and stayed so after a change to Part 2 and back. No project save, card or power cycle was involved.
- **Grabbed tempo:** stock's `recorder_finish_tempo` (`0x40095ee0`), with the module installed, called for recorder 1 with each loop length written to its sample settings and the project tempo at 100 BPM. No audio was recorded. The project tempo and the loop's own tempo agreed in every case; the table gives that BPM.

| Loop | 4/4 | 3/4 | 2/4 | 3/8 | OFF |
|---|---|---|---|---|---|
| 4 beats at 156 | 156.0 | 117.0 | 78.0 | 117.0 | 100.0 |
| 2 bars of 3 at 120 | 160.0 | 120.0 | 80.0 | 60.0 | 100.0 |
| 1 bar of 3 at 120 | 160.0 | 120.0 | 80.0 | 120.0 | 100.0 |
| 1 bar of 3 at 120, 2% short | 81.62 | 122.46 | 40.83 | 122.46 | 100.0 |
| 1 bar of 3 at 90 | 120.0 | 90.0 | 60.0 | 90.0 | 100.0 |
| 1 bar of 3 at 60 | 160.0 | 120.0 | 80.0 | 60.0 | 100.0 |
| 2 bars of 3 at 60 | 160.0 | 120.0 | 80.0 | 60.0 | 100.0 |
| 4 bars of 3 at 60 | 160.0 | 120.0 | 80.0 | 60.0 | 100.0 |
| 1 bar of 3 at 50 | 133.33 | 100.0 | 66.67 | 50.0 | 100.0 |
| 1 bar of 3 at 42 | 112.0 | 84.0 | 56.0 | 42.0 | 100.0 |
| 2 bars of 3 at 42 | 112.0 | 84.0 | 56.0 | 42.0 | 100.0 |
| 4 beats at 63 | 126.0 | 94.5 | 63.0 | 47.25 | 100.0 |
| 0.70 s | 100.0 | 100.0 | 100.0 | 100.0 | 100.0 |

- **Procedure without the unit:** `npm run test:procedure -- pickup-free-loop --no-unit --package public/octatrack-modules/pickup-free-loop/0.2.0-experimental.mwrm --emulator … --twin …`, 115 s: steps 1 to 5 passed (software checks, beside every other module, name the build, cost model, emulator rehearsal). Steps 6 to 10 not run: no unit connected. Steps 11 and 12 still to do.
- **Saved Parts from 0.1.0:** `TMPO = OFF` was stored as `1`, which this build reads as `3/4`. That changes what a saved project does, which [updates keep saved work](../../../../docs/MODULE_AUTHOR_UPDATES.md#updates-keep-saved-work) does not allow in an update. Open: the author decides how to resolve it before submission.

### On the unit, reported by bgeorge77

- **Hands-on RAM trial of the first 0.2.0 build, reported by bgeorge77 (2026-12-19):** package `7c7e6a5d0ade88ab`, 20-minute trial on the author's MKII, twin `117eb07f2ebc8040` of base `0.8.5`, rolled back afterwards. Trial verdict: no crash, stall, freeze or skipped track logged. That build multiplied the tempo stock grabbed by 3/4 or 1/2. Reported by the author, playing by hand:
  - `TMPO = 3/4`: a single-bar loop at 120 BPM grabbed 60 BPM; two bars of 3/4 at 120 grabbed 120.
  - `TMPO = 2/4`: correct the first time; after grabbing a loop in `3/4` and switching back to `2/4`, a 63 BPM loop was grabbed at 88.
- **Rewritten after that report (second build).** `3/4` and `2/4` now take the tempo from the loop's length alone (1, 2, 4 … bars of three beats; half the beats stock counts), through stock's own routine. Read from stock's code, not measured: a bar of three at 120 BPM is 66150 samples, 1 % above the length (65536) below which a 4/4 grab counts two beats instead of four, so a bar ended slightly early was read at about 81 BPM and scaled to about 60. The `2/4` report has no confirmed cause: half of a 4/4 grab cannot exceed about 81 BPM, so 88 did not come from that path with a fresh grab. The first build did scale the project tempo itself when a loop was 0.71 s or shorter; the new one leaves such a loop to stock.
- **Hands-on RAM trial of the second 0.2.0 build, reported by bgeorge77 (2026-12-19):** package `015c6200bb774152` (`Pickup FreeLoop`, module `9b8547d4`, 448 bytes of code and data, 1042 bytes, SHA-256 `015c6200bb7741526c9bf3d7cdf8cdbadb50fe05c3eb83c1dd6c9666bd4c6128`; `TMPO` `4/4` / `3/4` / `2/4` / `OFF`), 20-minute trial on the author's MKII, twin `117eb07f2ebc8040` of base `0.8.5`. Trial verdict from the unit's log: no crash, stall, freeze or skipped track logged in 1,200 s, 0 refusals; rolled back, inventory empty afterwards. Reported by the author, playing by hand: "Seems to work ok".
  - `TMPO = 3/4`: one bar at 120 BPM grabbed correctly.
  - `TMPO = 2/4` after a `3/4` grab grabbed correctly.
  - A really slow loop in three with `TMPO = 3/4` grabbed at double speed. This is the build's rule, not a fault: `3/4` keeps stock's range of about 81 to 161 BPM.
- **`3/8` added after that report (third build, `13a0a195`).** `TMPO` gains `3/8` (`3/4` at half time) between `2/4` and `OFF`, so `OFF` is now stored as `4`, the position count is 5 and slot A is drawn by stock's 5-position select (`0x40046AB4`). The emulator's screen shows all five (above). From stock's code: that select is the 4-position one's twin, with the same arguments and drawing, a limit of 4 instead of 3 and its own table of five icons.
- **Hands-on RAM trial of `13a0a195a585e202`, reported by bgeorge77 (2026-12-19):** about 15 minutes on twin `117eb07f2ebc8040` of base `0.8.5`, ended by the author's power cycle; the unit's log showed 0 refusals and no crash, stall or freeze while the twin ran. Reported by the author: "Still some odd things going on, but … this is the basic setup I want though, and it works." The odd things are not described yet; more bug testing to follow.
- **Kept on the author's flashed base `0.8.6` (`e05aee5b4101d345`), 2026-12-19:** `npm run device -- try … --seconds 20 --accept` replaced the kept `0.1.0` (same module `9b8547d4`) with `13a0a195a585e202`: verdict clean, accepted, kept on the card; card set 7, 6 modules saved, 6 live, the other five kept modules (`DirectJmp Kyoti`, `Quick Fill Trig`, `RLEN PLEN`, `Bounce In Place`, `tiempos`) unchanged. `Mini Verb` `0.2.3` (`eea25e6c`) was then kept beside it the same way: 7 saved, 7 live. Persistence: after a physical power cycle the author reported the `3/8` build still in place (bgeorge77, 2026-12-19).
- **Still to check on the MKII:**
  - One bar and two bars of three at 60 BPM with `TMPO = 3/8` set 60; the same with a loop around 45 BPM.
  - A Part saved with `TMPO = OFF` reloads as `OFF`, also after a project save and a power cycle.
  - One and two bars of 3/4 at 120 BPM with `3/4` set 120, ended a little early and a little late, and `AED:ATTR` `ORIGINAL TEMPO` reads 120.
  - With `TSTR = AUTO`, a loop grabbed in `3/4`, `2/4` or `3/8` plays at its recorded speed.
  - A second Pickup recorded in `3/4` while another Pickup holds the tempo leaves the project tempo alone.
  - `4/4` behaves as stock, and `OFF` as 0.1.0's `OFF`.
  - What the "odd things" of 2026-12-19 were.

## 0.1.0-experimental on the unit

- **Shipped USB package verification (`public/octatrack-modules/pickup-free-loop/0.1.0-experimental.mwrm`, `Pickup FreeLoop`, module `9b8547d4`, SHA-256 `e9a1acc9a32d33333e065a13fad0268602d03fa29fae02fa9fec99542776953d`, MKII OS `1.40C`, twin `117eb07f2ebc8040` of base `0.8.5` `ddb56b72d1ac0b60`, commit `9e1bd63a75c1` / `89cfce277`, 2026-12-08 / 2026-12-09):**
  - `npm run test:procedure -- pickup-free-loop --package public/octatrack-modules/pickup-free-loop/0.1.0-experimental.mwrm ...` (`/tmp/pickup-free-loop-v2-hw-proc`, 394 s): passed steps `1`, `2`, `3`, `4`, `5` (adapted `ot_emu` rehearsal, 12/12 Part switches), `6` (read unit B01 Part 1), `7` (`device:test`: `selftest passed; modules 1/1 intact, 0 with DSP effects; longest frame 376 us`, CPU `400`, T1-4 peak `357`, T5-8 peak `466`, 12/12 Part switches), `8` (MIDI soak: `2,400` operations in `122 s`, `19.7 ops/s`, health median `12 ms`, p95 `13 ms`, max `27 ms`, CPU max `40.9%`, `0` crashes/stalls/freezes), `9` (`device:price --write`: `+0` frame interrupt, `-0.2` CPU, `+0` DSP), and `10` (put back: inventory `[]`, Part 1 `working = saved`).
  - `hw_perf.py` matched 2-token USB timing pairs (`encB+1 screen` `160.53–189.20 ms` vs `encA+8 screen` `168.67–191.62 ms` toggling `TMPO GRAB -> OFF`, resetting between pairs): deltas `0.00–31.09 ms` (median `1.38 ms`), conservatively bounded at `31.09 ms * 266 MHz = 8,269,940` cycles (`31%` of `26,600,000` cycle budget).
  - `hw_perf.py` 20 playing cycles (`PLAY w400 FUNC+SRC encA+8 encE-12 w150 encA-8 encE+12 NO w100 gap STOP w150 part2 w200 part1 w150`): every cycle answered, frame gaps `389–416 us`, `health` `errors: 0 -> 0`, `crash: 0 -> 0`, `stall: 1 -> 1` (0 new), clean rollback & Part restore.
  - **Performance remeasured 2026-12-09 on source commit `58be7e90a`** (the `proof_note` edit in `manifest.py` moved the source hash; package still byte-identical `e9a1acc9a32d3333`), same MKII and RAM-booted twin `117eb07f2ebc8040`, B01 Part 1, Track 1 on PICKUP, rolled-back trials under `npm run unit -- hold`, driven with `scripts/device-send.py`:
    - 8 matched pairs (`encB+1 screen` `152.90–165.57 ms` vs `encA+8 screen` `138.44–144.91 ms`, TMPO GRAB -> OFF confirmed by screenshot): every toggle answered faster than its baseline (deltas `-11.39` to `-23.21 ms`), bounded at `23.21 ms * 266 MHz = 6,173,860` cycles; the record keeps the first run's larger bound `8,269,940`.
    - 20 playing cycles (same sequence as below) in `64.4 s`: every cycle answered, frame gaps `391–430 us`, `health` `errors 0 -> 0`, `stalls 0 -> 0`, `crash 0 -> 0`, `stall 1 -> 1` (0 new); package still installed after the last cycle; clean rollback, inventory `[]`. Stamped with `npm run perf:audit -- check … --stamp`.
  - **Hands-on MKII trial (`bgeorge77`, 2026-12-08, RAM trial of `e9a1acc9a32d3333`):** verified `TMPO = OFF` + `TSTR = OFF` records the actual project BPM (`120.00`) in `AED:ATTR` `ORIGINAL TEMPO` instead of length-estimated perceived tempo (`121.70`), `TSTR = AUTO` keeps stock behaviour (including short loops), `OP = ONE` / `ONE2` / `HOLD` work as expected, and `PTCH != 0.0` still enforces the unity-pitch overdub guard. An initial backwards-playback occurrence right after recording was not reproducible on subsequent recordings or after a clean reinstall and appears to have resulted from the preceding MIDI soak flood.
  - **Saved Parts (`bgeorge77`, 2026-12-08, Part saved with `TMPO = OFF` and `TSTR = OFF` under `e9a1acc9a32d3333`):**
    - Reopened on **Modwerk base `117eb07f2ebc8040` with Pickup Free-Loop removed**: slot A was empty (`---`), `TSTR` displayed `OFF`, Pickup played back with normal timestretch (`AED:ATTR` showed `NORMAL`), all other settings in the Part remained intact, and nudging `TSTR` snapped back into stock `AUTO / NORM / BEAT` (unable to return to `OFF`).
    - Reopened on **official stock OS `1.40C`**: `TSTR` displayed `OFF`, Pickup played back normally with stock timestretch (slot A empty), all other settings in the Part remained intact, and nudging `TSTR` snapped back into stock `AUTO / NORM / BEAT` (unable to return to `OFF`).
  - **`Keep` + physical power cycle (`bgeorge77`, 2026-12-08):** replaced old `Pickup Tempo` (`dd50b22e`) with exact shipped `Pickup FreeLoop` (`e9a1acc9a32d3333`, `module 9b8547d4`) on flashed Modwerk base `34fe3dd966ef8c41` alongside `BBD Delay` (`16332a40`), `Mini Verb` (`3cbedc9c`), and `DirectJmp Kyoti` (`075d79a3`) (`accepted`, 0 faults); after a physical power cycle, `TMPO (GRAB/OFF)` and `TSTR = OFF` remained present on PICKUP Page 2 and USB `do inventory` confirmed all 4 kept modules.
- **Prior pre-rename functional MKII runs (`v0.4` `ae06f7df3cf1` & `v0.4.1` `7edecf222c22`, OS `1.40C`):** verified `TMPO = OFF` leaves project BPM untouched, `TSTR = OFF` plays unstretched and overdubs cleanly without `P%d DUB ABORTED`, plus TEMPO/nudge, `LEN`, `DIR`/`GAIN`, `QREC`/`QPL`/`RLEN`, `OP` (`ONE`, `ONE2`, `HOLD`), `PLAY`/`STOP`, `TMPO = GRAB` stock parity, and an overnight musical playing session by `bgeorge77`.
- **Not tested:**
  - **Octatrack MKI:** Not tested.
  - **Automated MAIN/CUE USB audio capture (`rec`):** Not run (live musical audio was listened to by `bgeorge77` on MKII hardware).

## Stock flows (0.1.0)

Compared on MKII against stock Pickup behaviour (`TMPO = GRAB`, `TSTR = AUTO`):

- Recording, overdub, `PLAY`/`STOP`, `LEN`, `DIR`, `GAIN`, `QREC`, `QPL`, `RLEN`, `OP` (`ONE`, `ONE2`, `HOLD`), and `TSTR = AUTO` (including short recordings under `TSTR = AUTO`) match stock behaviour when `TMPO = GRAB`.

## Performance

### 0.2.0, in the emulator, 2026-12-22

`npm run perf:audit -- check sdk/octatrack/modules/pickup-free-loop/evidence/performance.json --stamp`; how it was counted is in that file. Instructions in `ot_emu`, stock code included, not time on a unit. A TMPO turn itself took at most 49,026.

| Check | Result | Detail |
|---|---|---|
| `record` | `✓` | key-press coldfire record for `pickup-free-loop@0.2.0-experimental` |
| `cycles` | `✓` | worst event `190655` of `26600000` cycles (`1%`) |
| `stock benchmark` | `✓` | none: a key-press module adds nothing to the frame interrupt |
| `stress` | `✓` | `24` TMPO turns while playing, with a STOP and a Part change, no hang |

### 0.1.0, on the unit

- **Static ColdFire footprint (`pickup_free_loop.s`):** `352` bytes code/data, `0` bytes `.bss`, `0` relocations, `0` hooks, `11` stock-code sites.
- **At-rest unit cost (`npm run device:price -- --write` on `e9a1acc9a32d3333`):**
  - Before: frame `27%` (`max 38.3%`), CPU `39.6%`, DSP `34.6%` / `45.6%` (`67,310` frames, `0` skipped, 3 readings × 8 s).
  - At rest (installed, unused): frame `27%` (`max 38.7%`), CPU `39.4%`, DSP `34.6%` / `45.6%` (`67,318` frames, `0` skipped, 3 readings × 8 s).
  - Delta at rest: **`+0` frame interrupt**, **`-0.2` CPU**, `0%` DSP (`resources.cpuPrice.value = 0`).
- **Performance audit (`npm run perf:audit -- check sdk/octatrack/modules/pickup-free-loop/evidence/performance.json --stamp`):**

| Check | Result | Detail |
|---|---|---|
| `record` | `✓` | key-press coldfire record for `pickup-free-loop@0.1.0-experimental` |
| `cycles` | `✓` | worst event `8269940` of `26600000` cycles (`31%`) |
| `stock benchmark` | `✓` | none: a key-press module adds nothing to the frame interrupt, so there is no flood to compare under |
| `stress` | `✓` | `20` presses of the dearest event while playing, no hang |

### Test procedure: pickup-free-loop 0.1.0-experimental, 2026-12-09

Build: revision `9e1bd63a75c1`, package `0.1.0-experimental.mwrm` SHA-256 `e9a1acc9a32d33333e065a13fad0268602d03fa29fae02fa9fec99542776953d`. `npm run test:procedure -- pickup-free-loop --package public/octatrack-modules/pickup-free-loop/0.1.0-experimental.mwrm --emulator /Users/ben/.cache/modwerk-upstream/ot-emu-adapted/ot_emu --twin /Users/ben/.cache/modwerk-upstream/dev-twin-085 --share /tmp/modwerk-share.sock --dev-socket /tmp/modwerk-dev.sock --price-base 'development twin 117eb07f2ebc8040 of base 0.8.5 (ddb56b72d1ac0b60), MKII, OS 1.40C' --scene 'MKII scratch bank, Part 1, stopped' --out /tmp/pickup-free-loop-v2-hw-proc`, 394 s. Emulator results are not hardware evidence; only what ran on the unit is.

| # | Step | Layer | Result | Command | Evidence |
|---|---|---|---|---|---|
| 1 | Software checks | host | passed | `npm run module:doctor -- --procedure pickup-free-loop` | logs/01-software.log |
| 2 | Beside every other module | contract | passed | `npm run modules:compat -- pickup-free-loop` | logs/02-compat.log |
| 3 | Name the build | host | passed |  | logs/03-build.log |
| 4 | DSP cost model | contract | passed | `node scripts/cycle-scan.mjs check` | logs/04-cost-model.log |
| 5 | Emulator rehearsal (emulator) | emulator | passed: the development twin 117eb07f2ebc8040 in ot_emu, not hardware evidence; Part 1 on A01: nothing to put back; working = saved | `node scripts/device.mjs status --socket /var/folders/gp/n3vnpdt14jlcthg_78lbthqr0000gn/T/mw-emu-57651/share.sock`<br>`node scripts/octatrack-part-state.mjs read --socket /var/folders/gp/n3vnpdt14jlcthg_78lbthqr0000gn/T/mw-emu-57651/share.sock --out /tmp/pickup-free-loop-v2-hw-proc/emulator/part-start.json`<br>`node scripts/device.mjs do inventory --socket /var/folders/gp/n3vnpdt14jlcthg_78lbthqr0000gn/T/mw-emu-57651/share.sock`<br>`npm run device:test -- --share /var/folders/gp/n3vnpdt14jlcthg_78lbthqr0000gn/T/mw-emu-57651/share.sock --testing-entry /tmp/pickup-free-loop-v2-hw-proc/emulator/device-test.md /Users/ben/modwerk/public/octatrack-modules/pickup-free-loop/0.1.0-experimental.mwrm`<br>`node scripts/device.mjs do inventory --socket /var/folders/gp/n3vnpdt14jlcthg_78lbthqr0000gn/T/mw-emu-57651/share.sock`<br>`node scripts/octatrack-part-state.mjs restore --socket /var/folders/gp/n3vnpdt14jlcthg_78lbthqr0000gn/T/mw-emu-57651/share.sock --start /tmp/pickup-free-loop-v2-hw-proc/emulator/part-start.json` | logs/05-emulator.log |
| 6 | Read the unit | unit | passed: Part 1 on B01: working = saved, saved once so that RELOAD works at the end | `node scripts/device.mjs status --socket /tmp/modwerk-share.sock`<br>`node scripts/octatrack-part-state.mjs read --socket /tmp/modwerk-share.sock --out /tmp/pickup-free-loop-v2-hw-proc/part-start.json`<br>`node scripts/device.mjs do inventory --socket /tmp/modwerk-share.sock` | logs/06-unit-read.log |
| 7 | Scripted unit pass | unit | passed | `npm run device:test -- --share /tmp/modwerk-share.sock --testing-entry /tmp/pickup-free-loop-v2-hw-proc/device-test.md /Users/ben/modwerk/public/octatrack-modules/pickup-free-loop/0.1.0-experimental.mwrm` | logs/07-unit-pass.log |
| 8 | Soak | unit | passed: Part 1 on B01: nothing to put back; working = saved | `node scripts/device.mjs try /Users/ben/modwerk/public/octatrack-modules/pickup-free-loop/0.1.0-experimental.mwrm --seconds 420 --socket /tmp/modwerk-share.sock`<br>`node scripts/octatrack-soak.mjs --seconds 120 --programs 16-19 --log /tmp/pickup-free-loop-v2-hw-proc/soak.json`<br>`node scripts/octatrack-part-state.mjs restore --socket /tmp/modwerk-share.sock --start /tmp/pickup-free-loop-v2-hw-proc/part-start.json` | logs/08-soak.log |
| 9 | Cost on the unit | unit | passed | `npm run device:price -- --share /tmp/modwerk-share.sock --out /tmp/pickup-free-loop-v2-hw-proc/price.json --scene 'MKII scratch bank, Part 1, stopped' --write --base 'development twin 117eb07f2ebc8040 of base 0.8.5 (ddb56b72d1ac0b60), MKII, OS 1.40C' /Users/ben/modwerk/public/octatrack-modules/pickup-free-loop/0.1.0-experimental.mwrm` | logs/09-cost-unit.log |
| 10 | Put back | unit | passed: Part 1 on B01: nothing to put back; working = saved | `node scripts/device.mjs do inventory --socket /tmp/modwerk-share.sock`<br>`node scripts/octatrack-part-state.mjs restore --socket /tmp/modwerk-share.sock --start /tmp/pickup-free-loop-v2-hw-proc/part-start.json` | logs/10-restore.log |
| 11 | Agent by hand | unit | passed | `hw_perf.py` (20 playing toggle/Part cycles + 5 matched UI timing pairs on `e9a1acc9a32d3333`) + USB `remove` / `try --accept` / post-power-cycle `do inventory` on release base `34fe3dd966ef8c41` | evidence/performance.json |
| 12 | Submitter's own stage | unit | passed | `bgeorge77` MKII trial of `e9a1acc9a32d3333` (`AED:ATTR = 120.00`, `TSTR = AUTO`, `OP = ONE`/`ONE2`/`HOLD`, `PTCH != 0.0`), Saved Parts on base without module (`117eb07f`) and official `1.40C`, `Keep` + physical power cycle on `34fe3dd966ef8c41` | `bgeorge77` report on MKII |

#### Edge cases for this change

| Case | Why this change makes it a risk | How run | Result |
|---|---|---|---|
| Control toggling (`TMPO`, `TSTR`) while playing + Part switches | Setup writes and `Part` changes during playback could glitch frame timing or stall UI | MKII `hw_perf.py` 20 cycles on shipped `e9a1acc9` (`PLAY`, `FUNC+SRC`, toggle/reset, `STOP`, `part2`, `part1`) | pass (`gap` 389–416 us, 0 new stalls/crashes; max UI delta `31.09 ms`, median `1.38 ms`) |
| Idle frame-interrupt overhead on non-Pickup tracks | `pt_dub_check` and hooks touch playback code paths | `npm run device:price -- --write` on `e9a1acc9` (3 × 8 s at rest) + 122 s 2,400-op MIDI soak | pass (`+0` frame, `-0.2` CPU, 0 stalls/crashes) |
| Part/inventory rollback after trial expiry | Patch sites (`11` stock sites) must restore cleanly on Undo | `device:test` on `e9a1acc9` (`dev-twin-085`) + `test:procedure` steps 7, 8, 10 | pass (`inventory: []`, Part 1 `working = saved`) |
| `AED:ATTR ORIGINAL TEMPO` when `TMPO = OFF` | Skipping `calc_tempo_from_len` without updating `set_sample_tempo` leaves `0x118`/`0x11c`/`0x120`/`0x128` stale and reports perceived tempo | MKII trial on `e9a1acc9` (`bgeorge77`: 63-step loop at `120 BPM`) | pass (`AED:ATTR` `ORIGINAL TEMPO` reads `120.00`, project BPM stays `120`) |
| `TSTR = AUTO` stock parity on short recordings | `pt_tstr_clamp` and `pt_dub_check` must leave `TSTR = AUTO` 100% stock (`NORM`), including short buffers | MKII trial on `e9a1acc9` (`bgeorge77`) + by-hand review of `0x40007d9c` | pass (`TSTR = AUTO` preserves stock behaviour) |
| `TSTR = OFF` overdub with `PTCH != 0.0` | `pt_dub_check` skips tempo nudge/BPM checks but must still enforce stock unity-pitch guard at `0x40006ca8` | MKII trial on `e9a1acc9` (`bgeorge77`) | pass (`PTCH != 0.0` still enforces stock overdub guard) |
| `OP = ONE` Pickup trigger mode (`TMPO = GRAB`/`OFF`) | Alternate Pickup trigger mode shares Pickup recording/finish paths | MKII trial on `e9a1acc9` (`bgeorge77`) | pass (`OP = ONE` works as expected alongside `ONE2` and `HOLD`) |
| Saved Part with `TMPO = OFF`, `TSTR = OFF` reopened without module or on stock `1.40C` | Saved Part retains `slot A = 1` and `slot E = 0` (below stock min `1`) | `bgeorge77` saved Part under `e9a1acc9`, reloaded on `117eb07f` without module AND on official OS `1.40C` | pass on both (slot A empty, `TSTR` displays `OFF`, Playback uses normal timestretch / `AED:ATTR NORMAL`, other Part settings intact, nudging `TSTR` snaps to `AUTO/NORM/BEAT`) |
| `Keep` + physical power cycle beside existing kept modules | Card-set restore must preserve Pickup FreeLoop alongside other kept modules without conflict | `remove` old `dd50b22e` + `try --accept` `e9a1acc9` + physical power cycle on flashed base `34fe3dd966ef8c41` (`bgeorge77` + USB `do inventory`) | pass (`TMPO` and `TSTR = OFF` persist after power cycle; `do inventory` shows `BBD Delay`, `Mini Verb`, `DirectJmp Kyoti`, `Pickup FreeLoop` `9b8547d4`) |
| Octatrack MKI | Only MKII unit was tested | MKI hardware | not run: no MKI available |
