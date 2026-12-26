# Mixer

A mixer page for the whole machine: every drum track's level on one screen, two rows of four like the knobs. Version 0.1.0-experimental, for the Analog Rytm MKII on OS 1.74. Tested in an emulator only; nothing has run on a unit yet.

| Knob | Track | Knob | Track |
| --- | --- | --- | --- |
| A | BT | E | BD |
| B | LT | F | SD |
| C | CH/OH | G | RS/CP |
| D | CY/CB | H | MT/HT |

While PAGE is held the page stays and its knobs keep working, so levels can be ridden during a page loop or a roll. A page key pressed then closes the mixer and opens that page, as without PAGE.

## Tutorial

1. Push the LEVEL knob, or press PLAY MODE (the key beside MUTE) twice quickly. The MIXER page opens over whatever page was showing. The selected track does not change.
2. Turn knobs A to H to set each track.
3. Turn LEVEL to pick the row. The footer's left box shows the row and a dot for each row.
4. Press a pair's knob to choose what it moves: both tracks (`CH/OH`), the first (`CH/--`), the second (`--/OH`).
5. Press NO, push LEVEL again, press PLAY MODE once, or press any page key or FX, to leave.

## Rows

| Row | What it sets |
| --- | --- |
| LEV | The track level, the value the LEVEL knob sets for the active track |
| AMP | AMP page VOL |
| PAN | AMP page PAN |
| DEL | AMP page DEL, the delay send |
| REV | AMP page REV, the reverb send |
| WID | The track's WID, how much goes into WIDTH. Only shown when the set holds a send effect |

Every row shows and writes the kit's own value. Nothing is copied or stored by the module, so the same value shows on the stock pages and saves with the kit.

## How it behaves

- NO closes the page as it closes stock's windows: a tap of NO alone. A menu or popup over the page takes its own NO first. NO with FUNC, YES, a TRIG key or a pad held, or with another key pressed while it is down, is left to stock, and stock always still gets the key.

- The two ways in remind of themselves once after power on: the first turn of LEVEL shows PUSH LEVEL FOR MIXER for a second, the first single press of PLAY MODE shows DOUBLE-TAP PLAY MODE FOR MIXER. A way already used shows no reminder.
- Only a push of LEVEL with no turn opens the page, and only on a sound or FX page. Stock keeps the key: pushed and turned it still sets the track level in bigger steps, and in menus and lists it still selects. With FUNC, YES or NO held the push does nothing here.

- A pair shows two small faders side by side, one a track, whatever the knob is set to move. With a pair on both, the knob is one fader for the two and keeps the gap between them. Up, it stops when the louder track reaches 127, so the quieter stays its gap below. Down, the quieter reaches 0 first and the louder carries on to 0; turned back up, the louder comes in first and the quieter at its gap. The gap of a track waiting at 0 is remembered only until either track is changed some other way (its own knob, a kit load), and is lost at power off: the two then move together from where they are. Nothing is added to the kit. On PAN the pair stops when either track reaches an end. On PAN the marker is the track the knob moves, the tick under the line the pair's other track.
- LEV and AMP show a small meter at each fader's right, from the pad glow.
- A track that gets a trig but makes no sound, such as one turned all the way down, blinks a dot at the foot of its meter. It follows the pad's own trig flash.
- A pushed knob may slip fewer than `CLICK_SLACK` counts and still be one click; from there on it is a turn.
- Menus and windows cover the page; it comes back when they close.
- FUNC, YES or NO held with PLAY MODE keeps stock's pad play modes.
- While the page shows, LEVEL picks the row and does not set the active track's level.
- The page sets the kit's sound and never writes a parameter lock: in GRID RECORDING with a trig held, a knob still changes the kit, and the trig toggles as it always does.
- Opening the page with PLAY MODE leaves MUTE, CHRO, SCNE and PERF mode, as that key always does. Enter the mode again with the page open and both work: in SCNE and PERF, while a pad is held, the page stands back so the knobs edit the scene or macro on stock's page.
- LEV does what the LEVEL knob does, its MIDI send included.
- The meters are read ten times a second, the values twenty.

## Tuning

In `src/main.c`: `COUNTS` is the encoder counts for one value step, `ROW_COUNTS` the LEVEL counts for one row, `CLICK_SLACK` how far a pushed knob may slip, `METER_TICKS` the ticks between meter readings.

## Requirements

Modwerk base for the Analog Rytm MKII, core 0.7. Works with or without a send effect in the set: `mw_send_send` is a weak import.
