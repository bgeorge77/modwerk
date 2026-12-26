# Testing

Emulator only (rytm-emu, stock OS 1.74 plus the linked set). Nothing has run on a unit.

Checked on two sets: send-bus base with four send effects, LFO RND and Roll Repeat; and the plain base with the mixer alone.

- Boots, plays, no faults.
- PLAY MODE twice 0.2 s apart opens the page. One tap, or two taps 1.25 s apart, does not.
- Knobs A to H change LEV, AMP, PAN, DEL, REV and SEND of the right tracks. After leaving, stock's footer bar and AMP page show the new values.
- LEV calls the routine stock's LEVEL knob calls (0x400a7b12).
- Pair press: both, first only, second only; labels CH/OH, CH/--, --/OH. One click is one step, also when the knob slips 3 counts during the push; a push with a 24-count turn turns and does not step.
- Pairs draw two small faders with the two tracks' own values.
- Trig blink: stock's pad flash counts (3, 2, 1 after a trig) were read while a pattern played, and with the meter forced to 0 in a test build the dot showed on the trigged tracks only. A really silent track could not be made in the emulator.
- Linked with Roll Repeat RR09: both boot and play; the mixer draws rows 9 to 54 and the footer's left box (x 0 to 47, rows 55 to 63), so RR09's header is not drawn over. The page-loop mark itself was not brought up in these runs.
- PLAY MODE, a page key and FX close the page. GLOBAL hides it and NO brings it back.
- No send effect: five rows, five dots, LEVEL stops at REV, no SEND read or write.

On a unit (bg, MX01, 23 December 2026, reported): the page works; a pair's click needed several pushes, which `CLICK_SLACK` is meant to cure (not yet confirmed on the unit).

Not checkable in the emulator, to check on the unit:

- That LEV, AMP, PAN, DEL, REV and SEND are heard (the emulator's audio does not model track level).
- Knob feel: `COUNTS` and `ROW_COUNTS`.
- Double-press timing of PLAY MODE.
- Meters while a pattern plays.

## Audit, 24 December 2026

A second reviewer read the source against the OS 1.74 disassembly: every stock address and call matched, no crash-class fault. Its findings were fixed in this version: a knob's release now stays with its press when the page closes or hides mid-press; the PAN tick shows in every pair mode; the view walk fails closed; values are read once a tick and the draw uses them; meters are read every second tick; the footer is turned over with one stock fill.

Emulator, send-bus set with the mixer alone:

| Check | Result |
|---|---|
| Open, LEV, AMP, PAN, DEL, REV, SEND, pairs, click with slip, push and turn | As before the changes |
| Knob held while PLAY MODE or AMP closes the page | Page closes, no mode step, stock gets no lone release |
| Knob held while GLOBAL opens, released under the menu | No mode step; page back after NO |
| GRID RECORDING, T1 held, knob E on AMP | Kit value changes and stays after T1 is let go: no lock |
| FX track selected, then open | Opens; knob E sets BD |
| SCNE or PERF entered with the page open, pad held | Page out of sight while held, knobs not taken; back on release |
| MUTE with the page open, pad held | Page stays, knobs work |
| PLAY MODE twice with GLOBAL open | First press closes the menu (stock), page opens |
| Blink | With AMP VOL 0 the glow reads 0; a track between hits with its pad flash up read as the blink in the normal build path |

Cost, instructions executed in 5 s of emulated time (1,000 M available), debug build:

| | Stopped | Playing |
|---|---|---|
| Page closed | 273.9 M | 403.4 M |
| Page open, LEV | 274.7 M | 405.4 M |
| Page open, DEL | | 405.4 M |
| Page open, LEV, version before the audit | 274.8 M | 409.7 M |

The open page adds about 0.2 % of the processor while playing (0.6 % before). The emulator counts instructions, not time: module code runs uncached on the unit, so the real figure is higher. Not measured on a unit.

## A pair on both keeps its gap (24 December 2026)

Emulator, CH 100 and OH 107 on LEV:

| Check | Result |
|---|---|
| Down 160 | 0 and 0 |
| Then up 10 | CH 3, OH 10 |
| Then up to the end | CH 120, OH 127 |
| Then down 12 | CH 108, OH 115 |
| At 0 and 0, page closed and opened again, up 10 | CH 3, OH 10 |
| At 0 and 0, CH alone set to 2, back to both, up 10 | CH 12, OH 10: the old gap is dropped |
| PAN, both at 64: up to the end, down to the end | 127 and 127, then 0 and 0 |

Not on a unit.

## MX07: the page stays while PAGE is held (24 December 2026, rytm-emu only)

bg on the unit: holding PAGE with the mixer up made it disappear, with the page under it in its place. Cause: the view stock puts up while PAGE is held (LoopPagesMenuView, vtable 0x401cfb3c) was not among the views the page shows through. It is now, also when another module has given that view its own copy of the table (Roll Repeat RR18): the copy is known by its second routine, 0x40184cd0, which only this class has.

| Check | Result |
|---|---|
| Mixer up, PAGE held, knobs E and B turned (mixer alone, and beside Roll Repeat) | The mixer stays, BD and LT faders move |
| Beside Roll Repeat: PAGE + TRIG 15 with the mixer up | Roll runs, mixer stays, knobs move faders |
| PAGE + TRIG 1 (page loop on and off) with the mixer up | Toggles, mixer stays |
| PAGE held, SRC tapped | Mixer closes and SRC opens, as without PAGE; beside Roll Repeat PAGE stays on and a roll still works |
| FUNC + two TRIG keys (step loop) with the mixer up | Loop runs, mixer stays |

MX07 image: base 0a1bc0c4 (GAIN STAGES), bg's private send effects (SF01 Chorus, Flanger, Phaser, SF02 WIDTH), Wavefolder, the private LFO RND copy, and the mixer; lock identical to RR17's. Not on a unit.

## Push LEVEL and the reminders (24 December 2026)

Stock OS 1.74 in the emulator, LEVEL pushed with no turn: no change on a sound page (tap, hold, double tap), on the FX track, in MUTE, CHRO, SCNE and PERF mode, or in GRID RECORDING with a trig held. Pushed and turned it sets TRK LEVEL in bigger steps. In the GLOBAL menu it selects the row. The key id is 0x78.

| Check (mixer alone, and in the PF09 set) | Result |
|---|---|
| LEVEL tap on a sound page; again | Opens; closes |
| LEVEL tap that slips 1 and -3 counts | Opens |
| LEVEL pushed and turned | Stock's bigger steps, page stays shut |
| LEVEL tap in the GLOBAL menu, in the TRIG MUTES window, with FUNC held, in GRID RECORDING with a trig held | Not opened; stock's own |
| Opened by PLAY MODE, closed by LEVEL, and the other way round | Both |
| LEVEL tap in MUTE mode, on GAIN STAGES | Opens |
| First LEVEL turn; a later one | Reminder for a second; none |
| First PLAY MODE press | Reminder for a second |
| Open, pick a row, turn a knob, LEVEL tap | Value set, page shut |

Not on a unit: how easily a real push slips, and whether the reminders read well at a second.

## NO closes the page (26 December 2026)

Emulator, mixer alone on the send-bus set:

| Check | Result |
|---|---|
| NO tapped with the page open | Closes |
| FUNC held, NO | Stays open |
| NO held, pad BD pressed, NO let go | Stays open |
| TRIG 1 held, NO | Stays open |
| GLOBAL over the page, NO | Menu closes, page stays; a second NO closes the page |
| NO, then push LEVEL | Closed, then open again |
| NO with the page shut | Nothing from the mixer |

Not on a unit.
