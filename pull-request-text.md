<!-- claude-projects-attribution: {"github_login":"bgeorge77"} -->
_Requested by **bg** · [project thread](https://claude.ai/code/project/chan_01ThViy1vzgxi8ekGTwCdwji?thread=cmsg_01ThViy1vzgxi8ekGTwCdwjiQkoG4jqRwdiaoJToTQcCUv)_

First release of **Rotate All Tracks** 0.1.0-experimental, Analog Rytm MKII OS 1.74. You record a pattern live, it grooves, but it's a step off. In GRID RECORDING, FUNC + UP now rotates every track one step later and FUNC + DOWN one step earlier, and the screen says ROTATE ALL TRACKS. Stock's FUNC + LEFT and RIGHT still rotate the active track only.

- **How:** one site, the main view's key slot `0x401cc934`. It calls stock's own track shift for all 13 tracks. TRO of Euclidean tracks turns along, and the FX track's retrig settings of steps without a retrig stay in place. 1,328 bytes, no storage, nothing in the audio path.
- **Compatibility:** no other Rytm module in the library changes that site. Linked and checked in rytm-emu beside nine of them (TESTING.md).
- **Limits:** swing trigs stay on their steps, as with stock's keys. A held key repeats. There is no separate undo: the opposite key takes it back.
- **Toolchain:** compiled with m68k-elf-gcc 16.2.0 and binutils 2.42 outside the pinned container. The same tools rebuild TURING, MIDI Engine and Quick Trig Conditions byte for byte.
- **Attribution:** original work by bgeorge77, written with Claude Code. The captures are from rytm-emu and labelled so.

Tested on a unit: package 8ade358acfc1 (image 842cbabb8c02), Analog Rytm MKII OS 1.74, about 10 minutes, as reported by bgeorge77: "Works fine".

Edge cases

| Case | Why this change makes it a risk | How run | Result |
|---|---|---|---|
| Tracks of 16, 18 and 64 steps with locks, mutes, accents, slides | each track must wrap in its own length | rytm-emu, against stock's FUNC + RIGHT on all 13 tracks | pass, same bytes |
| The opposite key after 1 and 16 steps | it is the only undo | rytm-emu | pass |
| Euclidean track; retrigs on the FX track | stock's shift leaves these behind | rytm-emu | pass |
| UP or DOWN kept down | each repeat makes stock save 13 tracks in the background | on the unit; rytm-emu, power off right after | pass: the loading icon shows for a moment, nothing is lost |
| Rotating while playing | the sequencer reads the trigs that move | rytm-emu | pass |
| TRIG held, CHROMATIC, STEP and LIVE RECORDING, menus | stock uses these keys there | rytm-emu, against the base alone | pass, same bytes |
| Power cycle after rotating | the rotated pattern must be saved | rytm-emu | pass |
| SONG mode, external clock, a pad held while recording | the pattern can change meanwhile | - | not run: no time on the unit for them yet |

What the guides lacked or got wrong, and where I fixed it: nothing.

- [ ] Changing a module someone else wrote: its author said yes before I started, and I link it here. (Not the case: a new module.)
- [x] I read the guide for its category in `docs/module-guides/`, and TESTING.md lists what I did not test.
- [x] Source and media are mine or properly licensed. Nothing comes from Elektron firmware.
- [x] Screenshots are real captures of the current module UI. Hardware results are what a named person saw on this exact build; emulator results are labelled as emulator results.

- [ ] Automatically merge and publish my module update after checks pass.
- [ ] I verified the source, licences, UI and qualification reports.

Reviewer:

- [ ] I checked the reports, hardware evidence, screenshots and tutorial against the submitted build.

Validation: `npm run test:procedure -- rotate-all-tracks` (record in TESTING.md) and `npm run check`: all steps pass except eight Octatrack toolchain tests in `sdk:check` with my binutils 2.42. The same eight fail on untouched `main` with it, and `sdk:check` passes on this branch without it, where they are skipped.

🤖 Generated with [Claude Code](https://claude.com/claude-code)

https://claude.ai/code/session_01AfaLZJT3tMSqCekYAHPwL7
