# Testing

## On a unit

Not reported yet for this package. The code of the lights, without the setting and under its earlier id `cond-lights`, compiled with m68k-linux-gnu-gcc 13.3.0, has been in the author's combined builds since 24 December 2026; no report about it was recorded.

## 0.3.0-experimental alone on Modwerk's base, 26 December 2026

rytm-emu `2ac0f1f0`, build GRI02: the plain Rytm base `8c2aecf9` and this module's package, linked with `scripts/link-image.mjs`. Image sha256 `818b10bb62e58011134b3d1e3a6d00f7d3b9aa4226e2d7de47314ad4a3c59084`. It starts from the author's own lockfile, so that projects of the author's other builds keep their mod data.

```sh
node scripts/link-image.mjs --stock Analog-Rytm_MKII_OS1.74.syx --version GRI2 --out GRI02.syx \
    --elemod vendor/elekloader/catalog/modwerk-base-analog-rytm-mkii-8c2aecf9.elemod \
    --elemod sdk/imports/packages/grid-rec-indicators/grid-rec-indicators-0.3.0-experimental-os1.74.elemod
```

The lights were read from the emulator's LED driver, with the same key presses on this image and on the base without the module. "Same bytes" compares the whole track in memory.

| Check | Result |
| --- | --- |
| Plain, conditional, retrig and lock trigs, set with stock's keys | Red, amber, deep magenta red, yellow. The base: red, red, red, yellow. Same bytes |
| Condition and retrig on one trig | Amber |
| TRC at a percentage, 100%, PRE and 1:2 | Amber |
| Retrig switched on and off while the trig is held | The light follows at once |
| A condition removed by pushing the TRC knob with the trig held | The trig loses the amber: red, or magenta red if its retrig is on |
| Lock trig with a condition | Stays yellow |
| A trig deleted and set again | Red |
| Playing, PAGE held, MUTE, PLAY MODE | The playhead and stock's lights as on the base; the module's colors come back after them |
| Live recording | The trigs that stay keep their colors |
| FUNC + TRIG in GRID RECORDING, stopped and playing, on set, empty and lock trigs | Same as stock and the base, on all 13 tracks |
| FX track and a second pad track | Amber and magenta as on the first track. Same bytes |
| A Euclidean track | Pulses purple, as on the base |
| LED INTENSITY high, middle and low, for both panel types stock knows | Both colors follow |
| Another pattern chosen while playing, and back | Each pattern's own trigs in the right colors |
| SONG mode, rows A01, A01, A02 | The colors stay through both A01 rows; A02 shows its own trigs, as on the base |
| External MIDI clock with start, 100 and 140 BPM | The Rytm follows, with the same colors and the playhead as on the base |
| GRID REC COLORS unchecked with YES and LEFT, checked with RIGHT | The keys turn red and get their colors back at once, with the menu still open. Also red in the grid view and while playing. The track keeps the same bytes |
| Another GLOBAL slot (chosen by writing the slot number in memory) | Its own setting: on, while the first slot is off |
| Unchecked, power off, cold boot | Still unchecked and red; all 13 tracks the same byte for byte |
| Checked, power off, cold boot | Same colors; all 13 tracks the same byte for byte, also in the base without the module |
| Random keys and knobs with RECORD, 8 runs of 14 s | No crash |
| Memory | 3,695,068 bytes of the mod area free with the base alone, 3,694,252 with the module: 816 |

The package `sdk/imports/packages/grid-rec-indicators/grid-rec-indicators-0.3.0-experimental-os1.74.elemod` (sha256 `a7c5d1f922701e6b8073810ccf955808680e16cf2425c19baeff7d38148e872a`) is this source compiled with m68k-elf-gcc 16.2.0 and binutils 2.42, outside the pinned container (binutils 2.47). Linking the package gives the same image as linking the source.

## Beside other modules

No other Rytm package or `build.json` in the library changes `0x4003c4ee` or `0x400ec234`, or sets palette entries `0x72` and `0x73`. On the same base in rytm-emu:

- With Improved Configs 0.9.0 and Live Rec Retrig Fix 0.2.2 (image `d6077e39`): the new row stands in SEQUENCER CONFIG with theirs, the tick box works as alone, and 4 runs of random keys with RECORD did not crash.
- 0.2.0 with Quick Trig Conditions 0.2.0, Live Rec Retrig Fix 0.2.2, SCENE MUTES 0.1.0 and TURING 0.1.0 (image `a75532cd`): FILL and NOT FILL set with Quick Trig Conditions' FILL + TRIG turn the trig amber; retrig colors, playing, PAGE and LED INTENSITY as alone; 4 runs of random keys did not crash.

0.3.1 (27 December 2026, emulator, with WC15's modules): the tick box is an undeclared bit of the GLOBAL slot (38), so the project layout stays WC15's (lock identical). Unticked in the menu, power off, cold boot: still off, and amber and magenta trigs light stock red; colors on by default. The same card opened in a build without the box and back again: the box still off, a WIDTH send (a declared setting) kept in all three. The three rows in SEQUENCER CONFIG (this, QUANT RTRG TO SWING, QUANT RTRG TO SEQ) are drawn and picked one by one. Not tested: a unit, another GLOBAL slot.
