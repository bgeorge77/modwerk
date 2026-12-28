# Testing

## PU04 (2026-12-28): stock plus this module alone, source unchanged from PU03

Base 0.7.1, voices variant 93c5cf27: the smallest one with `ev_sound_applied`, which this module needs
(the plain base lacks it). No LFO RND, no send effects. Layout 0xc4191e48. rytm-emu only.

The PU03 checks below, run again against BAS4 (the same base without the module): the same results.
With PUNCH off, BD's amp and filter records equal BAS4's one for one. 16 random key runs, RECORD
included, no crash. A project saved on PU03 keeps its PUNCH on PU04; one saved on PU04 reads as OFF on
PU03, as do the other mods' settings there: test in a spare project.

## 0.2.0 (PU03, 2026-12-24): PUNCH as two rows in SOUND SETTINGS

rytm-emu only, not run on a unit. Set PU03: base 0a1bc0c4, bg's send effects, LFO RND private copy,
Wavefolder, Punch Envelope; NONE is the same set without it. Storage layout 0x7eb53c44, as before.

| Check | Result |
| --- | --- |
| AMP PUNCH and FILTER PUNCH come right after ENV RESET; every stock row is still there | pass |
| LEFT, RIGHT, held RIGHT and knob A set the value and stop at OFF and 3; YES does nothing | pass |
| TRK + pad with the menu open, then back | the rows follow the track; each keeps its own value |
| Set while the pattern plays | pass |
| AMP held + knob press | stock's again |
| Both OFF: BD's amp and filter records | the same records as NONE |
| AMP PUNCH 1, 2, 3 (25 ms note), decay rates against the table | within 0.002 % |
| AMP PUNCH 2, note held 100 ms | hold record `000000c0 b017a9aa`, as 0.1.0 |
| FILTER PUNCH 2 | decay rates against the table within 0.002 %; the amp hold record untouched |
| BD's records with PUNCH set on BD and SD played | BD idle |
| Save kit, set both OFF, save nothing, reload kit | 3 and 1 come back |
| Power off and on | 2 and 3 come back |
| That card booted on PU02 | AMP reads PUNCH 2 there |
| Random keys, RECORD included: 8 runs over the whole panel, 8 centred on this menu | no crash |

Setting a value sends stock's change notice, which applies the whole sound again, as any stock row in
this menu does (seen on NONE with ENV RESET and VELOCITY TO VOL).

## 0.1.0 (PU01, PU02)

The key and header checks below are about the old control, gone in 0.2.0.

Emulator only (rytm-emu at Modwerk's pinned commit, stock OS 1.74, set PU02: send-bus base 9e3a63be,
Chorus, Flanger, Phaser, Wavefolder, LFO RND 1.2.1, Punch Envelope). Not run on a unit.

The emulator's analog voices are a model, so the tests read the records the OS sends the voice
hardware (the amp record at frame + 168, the filter envelope's at + 296, voice 0 = BD, once a block)
and run them through the hardware's rule as the OS itself models it: a one-pole keeps
1 - step / 2^31 of its distance a tick of two samples. The result is compared with the formula in
the README.

| Check | Result |
| --- | --- |
| Hold AMP: header reads PUNCH OFF; knob presses step 1, 2, 3, OFF | pass |
| Hold FLTR: its own setting, apart from AMP's | pass |
| PUNCH off: BD's amp and filter records | the same as with the module out |
| AMP PUNCH 2, note held 100 ms, DEC about 2.2 s | hold record `000000c0 b017a9aa` (one-pole to 1/4), then stock's decay |
| AMP PUNCH 2, short notes (5 ms and 25 ms) | decay rates rise and settle to stock's over 96 blocks; level within 0.6 dB of the formula |
| AMP PUNCH 1 and 3 | within 0.4 and 0.7 dB |
| FILTER PUNCH 2 | decay rates as above; within 0.5 dB; the amp record untouched |
| A second hit 14 ms into a burst | the burst starts again |
| SD with PUNCH on BD only; then PUNCH 1 on SD | SD stock; then SD's own, BD keeps its 2 |
| Four trigs in a pattern, playing | each trig bursts; no fault |
| Save kit, change PUNCH, reload kit | the saved value comes back |
| Power off and on | the value comes back |
| Knob turns, pads, pages with the module in | as stock |

PU02 (2026-12-24) moved the setting out of declared storage fields into the last four bits of the
base's sound storage, so the set keeps layout 0x7eb53c44, the one the sets without this module use.
Checked again on PU02: AMP PUNCH 2 and FILTER PUNCH 1 records and falls as above; power off and on
keeps both; the card then booted on the same set without the module (stock records, kit saved there,
power off) and back on PU02: both settings still there.

Cost, counted as instructions the emulated CPU ran over 5 s with the sequencer stopped, against the
same set without the module: 0.33 % more with PUNCH off on every track (about 110 instructions a
block, most of it the base's amp hook being in use), 0.75 % more with AMP and FILTER PUNCH on for
one track. A burst adds a short routine a voice a block for 64 ms.

Found on the way: an `ev_project` handler that asked for the project at boot left the emulated unit
without a kit (no knob changed a sound, no live sound). The module has no such handler now.

Not tested: a real unit (whether the hardware follows a rate that changes every block as the model
says, and how it sounds), sound locks, GRID RECORDING, the FX track selected, MIDI notes, retrig
rolls, Improved AMP beside it.
