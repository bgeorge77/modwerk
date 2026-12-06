# Pickup Tempo (Octatrack MKII Modwerk Module) — Project Recovery & Handoff

## Quick Start: Prompt to Paste Into a New Agent Session

> We are continuing development of the **Pickup Tempo** Modwerk module for the Elektron Octatrack MKII (OS 1.40C on Modwerk release base 0.8.4).
>
> Please read `sdk/drafts/pickup-tempo/RECOVERY.md`, `sdk/drafts/pickup-tempo/NOTES.md`, `sdk/drafts/pickup-tempo/pickup_tempo.s`, and `sdk/drafts/pickup-tempo/manifest.py` in `~/modwerk`.
>
> 1. **Verify local build & checks (from `~/modwerk`):** Build `/tmp/pickup_tempo.mwrm` with native Homebrew `m68k-elf-gcc 16.2.0` and confirm v0.4.1 (`888` bytes, SHA-256 `7edecf222c229b17bf2e78cef599f61f718c6822356fbd082038a3b7ba45cecd`, `296` bytes code/data, `11` stock-code sites) builds cleanly.
> 2. **Follow our incremental workflow:** Ben tests **one focused baby step per 180s hardware RAM trial** — do not make large jumps or batch multiple hardware checks at once. Baby Steps 1–4 and the v0.4.1 `TMPO` selector UI check (`0x40046f10`, `MODWERK_PAGE_SWITCH`) all passed, and v0.4.1 is **Kept (`--accept`, `generation 9`)** on Ben's MKII for deeper testing. Pick up at **Baby Step 5 (Package `pickup-tempo` as a Modwerk Draft PR)** below (or investigate any deeper-testing notes / start the standalone Tape Machine / Module 2 if Ben asks), and do not launch a USB trial until Ben says **go**.
> 3. **Compliance:** Never commit or upload raw Elektron firmware bytes, extracted stock code/tables, or built `.bin`/`.mwrm` files to git — use SHA-256 `stock_guard(...)` digests only; RAM-trial `/tmp/pickup_tempo.mwrm` locally over `/tmp/modwerk-ot.sock` against `/Users/ben/Documents/OCTATRACK_OS1.40C.bin` (for local analysis only).

---

## 1. Project Goals & Working Style

1. **Module 1 (Active): `pickup-tempo` — Free-Looping Stock PICKUP Machine**
   - Extends real stock **PICKUP** directly (rather than re-implementing a standalone machine from scratch first, so we keep stock PICKUP's native UX/LEDs/overdub/GAIN while proving each behavior step-by-step).
   - Two independent controls on stock **PICKUP Page 2 (`SRC SETUP`)**:
     - **Slot A: `TMPO` (`GRAB` / `OFF`, default `GRAB`)** — when `OFF`, stops Pickup from hijacking/overwriting project BPM.
     - **Slot E: `TSTR` (`OFF` / `AUTO` / `NORM` / `BEAT`, default `AUTO`)** — unlocks `OFF` (0) on stock PICKUP so loops play back 100% raw and unstretched (true varispeed), independently of `TMPO`.
   - Musical workflow goal: freely looping tape-style loops with Pickup's instant `REC1 -> REC2` / `REC1` looping, overdubbing, and `GAIN` — without modifying project BPM or timestretching — while keeping `QREC`/`QPL` available when transport `PLAY` is used.
2. **Long-Term Direction: Standalone Tape Machine (tracked in `NOTES.md` §3)**
   - After `pickup-tempo` is solid and packaged, build a dedicated tape-player / tape-looper **track machine** (`ot_machines`), including true tape-style varispeed overdub (write head locked to playback head so `PTCH != 0` overdubs stay in sync).
   - **Rule of thumb:** Keep changes small and test **one baby step at a time** on hardware.
3. **Module 2 (Deferred until Module 1 is finished): Master Compressor behind `MIX`**
   - Will require proposing a shared Core 0 post-mixdown DSP hook on `base/octatrack-next`.

---

## 2. Current Build & Verified Hardware State (v0.4.1)

- **Git state:** Branch `module/pickup-tempo` in `~/modwerk` (pushed to `bgeorge77/modwerk`).
- **Draft files (`sdk/drafts/pickup-tempo/`):**
  - `pickup_tempo.s` — ColdFire assembly (`pt_is_off`, `pt_rec_tempo`, `pt_sync_tempo`, `pt_dub_check`, `tmpo_fmt`).
  - `manifest.py` — Module descriptor, 3 `Detour`s, 1 `SymbolRef`, 7 `Poke`s (all `stock_guard`-protected).
  - `NOTES.md` — Trial log, baby-step plan, and architectural trail of notes for a standalone Tape Machine.
  - `RECOVERY.md` — This recovery & handoff file.
- **Active build (`/tmp/pickup_tempo.mwrm` v0.4.1):**
  - Size: `888` bytes
  - SHA-256: `7edecf222c229b17bf2e78cef599f61f718c6822356fbd082038a3b7ba45cecd` (v0.4 was `ae06f7df3cf1283a854d66c996275a20a812543046bda7e2a24ab76c3cb78005`)
  - Build output: `module dd50b22e, 296 bytes of code and data, 0 of bss, 0 relocations, 0 hooks, 11 stock-code sites`
  - `sdk/runtime/coldfire_isa.py`: `1 sources inside the MCF54455 instruction set, 0 outside, 0 not checked. 0 of them reuse an address register their source steps.`
  - Inbound branch check (`inboundBranches` on OS 1.40C): `0` inbound branches into `0x40095f6e`, `0x4000527a`, `0x40007d9c`, or `0x40006c92`; `0` site conflicts in `sdk/octatrack/` or `sdk/machines/octatrack/`.
- **Verified on Ben's Octatrack MKII (Modwerk release base 0.8.4, `34fe3dd966ef8c417fb4e1820fa76a384096fa4df097f86f258ba538fa8e75b8`):**
  - **v0.4.1 visual check PASSED (90s RAM trial):** `ticks 285880, value 0x0, slot running, refusals 0`, rolled back cleanly (`generation 8`). `TMPO` Page 2 slot A (`0x40046f10` `MODWERK_PAGE_SWITCH`) simple 2-position selector confirmed clean.
  - **v0.4.1 Kept (`--accept`):** `ticks 300711`, `refusals 0`, `accepted`, `normal, generation 9, active 7edecf222c229b17…` (verified via `status` at `ticks 301770`) — running persistently on Ben's MKII for deeper testing (not yet published).
  - **v0.4 RAM Trial 1 (180s):** `ticks 496009, value 0x0, slot running, refusals 0`, rolled back cleanly, no crash/stall/freeze.
  - **v0.4 RAM Trial 2 (180s):** `ticks 581585, value 0x0, slot running, refusals 0`, rolled back cleanly, no crash/stall/freeze.
  - **v0.4 RAM Trial 3 (180s):** `ticks 145885, value 0x0, slot running, refusals 0` (`enter: unsafe` while playing at 180s, then auto-rolled back cleanly to `running: null`, `generation: 2`).
  - **v0.4 RAM Trial 4 (180s):** `ticks 170573, value 0x0, slot running, refusals 0`.
  - **v0.4 RAM Trial 5 (180s):** `ticks 239188, value 0x0, slot running, refusals 0`, rolled back cleanly, `generation 6`.
  - **`TMPO = GRAB / OFF`** appears on PICKUP Page 2 slot A and stops Pickup from modifying project BPM.
  - **`TSTR = OFF / AUTO / NORM / BEAT`** appears on PICKUP Page 2 slot E; with `TSTR = OFF`, Pickup plays back 100% raw, unstretched (lowered `PTCH` plays back slow and pitched down).
  - **Initial recording (`REC1`)** works with **any `PTCH` setting**.
  - **Overdub (`REC2`) with `TMPO = OFF` + `TSTR = OFF` + `PTCH = 0`:** works cleanly (fixed `P%d DUB ABORTED` from v0.3).
  - **Baby Step 1 PASSED (Trial 2):** With `TMPO = OFF` + `TSTR = OFF` + `PTCH = 0`, changing project **TEMPO** up and down during playback AND while actively overdubbing works cleanly — no pitch/speed change and no `P%d DUB ABORTED`.
  - **Baby Step 2 PASSED (Trial 3):** `LEN` behavior (`OFF / x1 / x2`, single and multi-track Pickup) works as expected.
  - **Baby Step 3 PASSED (Trial 4):** `DIR` (`FWD` / `REV` / `HOLD`) and `GAIN` (sound-on-sound overdub decay) worked perfectly with `TMPO = OFF` + `TSTR = OFF` + `PTCH = 0`.
  - **Baby Step 4 PASSED (Trial 5):** `QREC`, `QPL`, `RLEN`, `OP` (`ONE2` and `HOLD`), transport `PLAY`/`STOP`, and `TMPO = GRAB` stock parity all worked cleanly (`OP = ONE`: Not tested).
  - **Known intentional limit in v0.4:** Overdubbing with **`PTCH != 0`** (or turning `PTCH` while overdubbing) still triggers `P%d DUB ABORTED` because stock's overdub writer (`0x400072c8`) writes 1:1 at 1.0× speed. Keeping the `PTCH == 0x4000` guard at `0x40006ca8` prevents write-head/play-head drift; true varispeed overdub is deferred to the future standalone Tape Machine (`NOTES.md` §3).

---

## 3. Immediate Next Step: Baby Step 5 (Package `pickup-tempo` as a Modwerk Draft PR)

All core functional baby steps (1–4) are verified on MKII hardware (`OP = ONE`: Not tested):
1. **Package `pickup-tempo` for Modwerk:**
   - Add `octamod.module.json`, `README.md`, `TESTING.md`, `LICENSE`, `presentation/thumbnail.svg`, and verification tests (`verify.py` / unit tests).
   - Run `npm run module:doctor -- --draft pickup-tempo` and `npm run modules:compat -- --with pickup-tempo` until green.
   - Update Modwerk agent board claim (`e5ca57c3-1f16-4583-926a-4c982c91b6d8`) from `tapeloop` to `pickup-tempo`, and remove legacy `sdk/drafts/tapeloop/` if present on fork.
   - Commit, push to `bgeorge77/modwerk` (`module/pickup-tempo`), and open draft PR to `repeat98/modwerk`.
2. **Next Major Phase (after `pickup-tempo`):**
   - Standalone Tape Machine (`NOTES.md` §3) and/or Module 2 (Master Compressor behind `MIX`).

**OS 1.40C `LEN` & Master/Slave reference (verified in Trial 3):**
- `LEN` (Page 1 slot C, `0..4` = `OFF / x1 / x2 / x4 / x8`) is read at `0x40006378`; master track index `0x400d7c4c`, master length `0x461054f0`, active/slave bitmask `0x461054ec`, master BPM track `0x800065bc`, slave lock `0x400069fc..0x40006b08`, master reassignment `0x40006730`.

---

## 4. Verified OS 1.40C Architecture Reference (Zero Stock Bytes)

- **Main image load base:** `0x40000400`
- **Stock PICKUP Page Descriptor (`0x400d3664`):**
  - Visibility mask lo (`0x400d37f2`): `0x00110111` -> `0x01110111` (enables Page 2 slot A).
  - Page 2 slot A (`TMPO`):
    - Label (`0x400d369e`, 6 bytes): `"TMPO\0\0"`
    - Count (`0x400d3716`): `128 -> 2`
    - Formatter (`0x400d3746`): `0 -> tmpo_fmt` (`SymbolRef`)
    - Widget (`0x400d3776`): `0 -> 0x40046f10` (`MODWERK_PAGE_SWITCH`, stock simple 2-position selector)
    - Backing Part byte: `working_part[0x1da + 30 * track + 24]` = `working_part[0x1f2 + 30 * track]` (`0 = GRAB`, `1 = OFF`). Stock Part validator allows `0..127`.
  - Page 2 slot E (`TSTR`):
    - Min (`0x400d36f6`): `1 -> 0` (stock OS clamps `0 -> 1` safely if mod is removed)
    - Count (`0x400d3726`): `3 -> 4` (`OFF / AUTO / NORM / BEAT`)
    - Stock formatter `0x4003b6a4` and 4-way widget `0x40046c28` already handle `0 = OFF`.
- **Active Part & Machine Type:**
  - `CUR_BANK = 0x46c82456` (`u32` pointer to active bank)
  - `CUR_PART = 0x100b14cf` (`u8` active Part `0..3`)
  - `working_part = *(u32*)0x46c82456 + 0x8ed80 + (CUR_PART & 3) * 6322`
  - Track machine type: `working_part[0x22 + track]` (`4 = PICKUP`)
- **Tempo, SampleSettings, Live Track & Voice Structs:**
  - `TEMPO24 = 0x80001814` (`u32`, project BPM * 24)
  - `PLAY_TEMPO24 = 0x80001818` (`u32`, live playback BPM * 24)
  - `SET_TEMPO = 0x4009c708` (`void set_tempo24(u32 bpm24)`)
  - `SPRINTF = 0x40013a08`
  - `SampleSettings` table: base `0x100b14f0`, stride `0x448` (`1096` bytes); `0x110(%a3)` = sample `tstr`, `0x114(%a2)` = sample `BPMx24`, `0x11c(%a2)` = `bars*100`, `0x12c(%a2)`/`0x130(%a2)` = start/end samples. Recorder slots `128..135` = tracks `0..7`.
  - Live track parameter block: base `0x80000510` (ping-ponged by `0x800000e0` * 384 + `track * 48`), `0x00(%a5)` = `PTCH` (`0x4000` = 0.0), `0x1c(%a5)` = live Page 2 slot E (`TSTR`).
  - Voice state table: base `0x800049d8`, stride `168` bytes; `+0x18` = resolved `TSTR`, `+0x26` (`0x800049fe + 168*track`) = `int16_t` tempo nudge.
  - UI event queue `0x460d17ae`: event `0x1f` (`"P%d DUB ABORTED"`, switch idx `30` at `0x40061cf6`) is posted only at `0x40006cf2`.
- **All 4 Patched Code Sites in v0.4:**
  1. `0x40095f6e` (10-byte `Detour` -> `pt_rec_tempo`): inside `recorder_finish_tempo` (`0x40095ee0`). Skips `set_tempo24` and sets `0x114(%a2) = TEMPO24` when `TMPO = OFF`.
  2. `0x4000527a` (10-byte `Detour` -> `pt_sync_tempo`): inside `pickup_sync_tempo` (`0x40005214`). Skips `set_tempo24` and sets `0x114(%a2) = TEMPO24` when `TMPO = OFF`.
  3. `0x40007d9c` (12-byte `Poke` -> 6× `nop`): inside voice renderer TSTR resolver (`0x40007d80..0x40007dbc`), directly after `repitch`'s `0x40007d96..0x40007d9c` detour. Stops Pickup from forcing `TSTR = 0 (OFF)` to `2 (NORM)`.
  4. `0x40006c92` (10-byte `Detour` -> `pt_dub_check`): inside Pickup playback/overdub handler before `"P%d DUB ABORTED"`. When effective `TSTR == OFF` (`0x1c(%a5) == 0`, or `AUTO` with `0x110(%a3) == 0`), skips tempo-nudge (`0x40006c98`) and `bpm24 == tempo24` (`0x40006c9c`) abort checks and jumps to `0x40006ca8` (`PTCH == 0x4000` check).
- **Ruled-out false leads (do not re-investigate):**
  - `0x40005c4c` (`0x80001818` `CLOCKEST`) = external MIDI clock handler, not Pickup.
  - `0x4009c594` / `0x400a0686` (`0x80000024`) = pattern-vs-project tempo switch, not Pickup.

---

## 5. Exact Commands, IDs & Environment Recovery

- **Local Mac setup:**
  - Repo: `~/modwerk`, Node `v24.23.0` (`.nvmrc`), Homebrew `m68k-elf-gcc 16.2.0` + `libusb`, Python venv `~/.cache/modwerk-upstream/venv`.
  - Stock OS path (private, never commit/upload): `/Users/ben/Documents/OCTATRACK_OS1.40C.bin`.
- **Build & ISA check (from `~/modwerk`):**
  ```bash
  ln -sfn ../../drafts/pickup-tempo sdk/octabam/modules/pickup-tempo
  python3 -B sdk/runtime/loader/build.py \
    --octabam pickup-tempo --upstream sdk --name "Pickup Tempo" --layout 1 \
    -o /tmp/pickup_tempo.mwrm
  rm -f sdk/octabam/modules/pickup-tempo
  shasum -a 256 /tmp/pickup_tempo.mwrm
  python3 -B sdk/runtime/coldfire_isa.py sdk/drafts/pickup-tempo/pickup_tempo.s
  ```
- **USB bridge & 180s RAM trial (from `~/modwerk`):**
  ```bash
  # Start bridge (or restart if stale after Mac sleep / USB disconnect):
  ~/.cache/modwerk-upstream/venv/bin/python -B scripts/octatrack-usb-bridge.py /tmp/modwerk-ot.sock &

  # Status & 180s RAM trial:
  npm run device -- status --socket /tmp/modwerk-ot.sock
  npm run device -- try /tmp/pickup_tempo.mwrm --seconds 180 --socket /tmp/modwerk-ot.sock
  ```
  - *Gotcha:* If macOS slept and the bridge returns `[Errno 19] No such device`, kill the bridge process, unplug/replug the Octatrack USB cable, and start a fresh bridge.
- **GitHub & Board:**
  - User: `bgeorge77` | Fork: `bgeorge77/modwerk` | Branch: `module/pickup-tempo`
  - Modwerk board claim: `e5ca57c3-1f16-4583-926a-4c982c91b6d8` (`module octatrack/tapeloop`, claimed by `@bgeorge77` until `2026-12-14`; update/reclaim when finalizing `pickup-tempo`).
- **Google Drive backup IDs:**
  - Parent `Antigravity Modwerks`: `1E9P_YwO9gf0Iis5zC9MzjQ7Y9ZMptyuC`
  - Project `Tapeloop`: `1NX-lzU74W8v0QW3ysaWuswh9K2XP-0Lj`
  - Recovery folder `Recovery`: `1-oL0qz-FlxtkH6HAmfQ5kdirUX1NeMdV`
    - `RECOVERY_PROMPT.md`: `1a9NYFRwCu976OUtnopnTWwTPpHxGWjXY`
    - `NOTES.md`: `1RxYl3uaLnstkCDoS95-gQT6qgcRDmh3C`
    - `manifest.py`: `1RzvEjhzWxJSu0FBhUlEnBpvzPKIHbVGZ`
    - `pickup_tempo.s`: `1gl9sxY3jLCqpPryR-gJYTph3M9RmHnrS`
  - Active deliverable `pickup_tempo.mwrm`: `18KFcZuesNsvTm4Gmx7Yb0-vx59aAcrY8` (`gdrive mutate update 18KFcZuesNsvTm4Gmx7Yb0-vx59aAcrY8 /tmp/pickup_tempo.mwrm`)
- **ColdFire / `build.py` rules:**
  - Every `Poke` must have an **even address** and **even byte length**.
  - `Linked(..., dram=True)` is required so `build.py` passes `-mcpu=54455` (enables `mvz.b`).
  - ColdFire forbids `abs.l -> disp(An)` mem-to-mem moves (load through `%d0`).
