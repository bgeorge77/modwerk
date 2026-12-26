# Page, Roll, Catch Looping

(Roll Repeat until 0.1.0; the id stays `roll-repeat`.)

Hold PAGE and hold one of TRIG 13 to 16 to repeat a short piece of the pattern. Let go and the pattern carries on where it would have been. Hold PAGE and tap one of TRIG 9 to 12 to set the pattern's speed. Version 0.4.0-experimental, for the Analog Rytm MKII on OS 1.74. Earlier builds, without the range loop and the speed keys, have run on one unit.

| Hold PAGE and tap | SCALE | then TRIG 13 repeats | 14 | 15 | 16 |
| --- | --- | --- | --- | --- | --- |
| TRIG 9 | 1/2X | 1/16 | 1/8 | 1/4 | 1/2 |
| TRIG 10 | 3/4X | 1/24 | 1/12 | 1/6 | 1/3 |
| TRIG 11 | 1X | 1/32 | 1/16 | 1/8 | 1/4 |
| TRIG 12 | 3/2X | 1/48 | 1/24 | 1/12 | 1/6 |

Whatever the speed, 13 repeats half a step of the SCALE, 14 one step, 15 two and 16 four.

Hold FUNC and two TRIG keys to loop the steps between them: FUNC + TRIG 5 + TRIG 8 loops 5 6 7 8.

## Which tracks take part

One choice, the pattern's own, serves page loops, rolls and catch loops. A green pad takes part, an unlit one plays on underneath. Tap a pad, or FX, to take its track in or out:

- while PAGE is held, as on stock, for page loops and rolls
- while a catch loop is on, from the second TRIG key until fewer than two are held, FUNC held or not

The choice stays after the loop, as stock's does. During a catch loop a tapped pad makes no sound and does not change the selected track. With FUNC held and no loop yet, pads are stock's: they play at the trig page's velocity, or preselect mutes in MUTE mode.

## The reminder

Hold FUNC while the pattern plays, outside the recording modes, and all 16 TRIG keys glow a low purple: any two of them make a catch loop. It shows over the parameter pages, also in MUTE, CHRO, SCNE and PERF mode. It stays away where the TRIG keys show something else: pattern select, menus, and the TRIG MUTES, ACCENT, SWING, SLIDE and SCALE windows. In those five windows FUNC + TRIG is stock's and no loop starts.

## Tutorial

1. Play a pattern, outside GRID and LIVE RECORDING.
2. Hold PAGE. TRIG 13 to 16 light dim purple, TRIG 9 to 12 teal, the brightest the speed now.
3. Hold TRIG 16: the current beat repeats, and the key turns bright.
4. Keep holding and press TRIG 15, 14, then 13. Each one narrows the piece inside the last. Let one go and a key you still hold takes over.
5. Tap TRIG 12: the pattern runs at 3/2X and the same keys roll triplets. TRIG 11 takes it back to 1X.
6. Let go. The pattern is where it would have been without the roll.

## How it behaves

- TRIG 13 and 14 repeat the step nearest the press: up to half a step before it is heard, or after. Pressed after it with TRIG 14, the next step still plays once, since the Rytm prepares each step one step early. `EARLY` in `src/main.c` sets how early a press may come; 0 always takes the step being heard.
- TRIG 15 and 16 line up with the beat and start and end one to two steps after the finger.
- 1/32 always repeats the front half of a 1/16, from wherever in the step the key goes down. A track at 2X has a step for each half: it repeats the front one. At 3/2X the steps don't line up with the halves, so it repeats the nearest whole step.
- A roll of half a step starts at the next hit on the beat's own grid, and ends at once: the next step plays as if no roll had run. Swing and micro timing shrink with the faster steps.
- A dim white light runs over TRIG 1 to 16 while PAGE is held, on the step the selected track is playing. In a roll it stays on the steps that repeat.
- Green pads and FX roll. Press a pad while PAGE is held to leave that track out, as for page playback: it plays on underneath.
- Page playback comes back after a roll. PAGE + TRIG 9 to 16 no longer end page playback; PAGE + TRIG 5 to 8 and PAGE + NO still do.
- PAGE can be let go first: the roll lasts while the trig key is down.
- With PAGE held, TRIG, SRC, SMPL, FLTR, AMP and LFO open their pages and PAGE stays on, so a roll can go on while the knobs of another page are turned. On stock those keys only close the PAGE screen.
- Locks, retrigs, swing and micro timing repeat with the step. Trig probability is rolled again on every pass. 1ST and A:B conditions and cued fills follow the pattern's true position, during a roll and after it.
- Every track in the roll keeps to the lengths in the table whatever its own speed: a track at 2X repeats two steps for 1/16, a track at 1/2X one step twice as fast.
- PRE and NEI conditions look at the last hit, so a roll can change what the next one says.
- A track shorter than the piece repeats whole. Where the pattern's end cuts the last piece short, the piece is taken from the last steps.
- STOP, a pattern change and entering a recording mode end the roll. Press the key again for another.
- With many tracks in it a fast roll makes the dearest audio blocks come more often, not dearer: the same hits as one full step, twice (1/32) or three times (1/48) as often as steps come. Taking 13 tracks to another roll is spread over five audio blocks of one pulse; a key in the last 3 ms of a pulse counts from the next.
- Press TRIG 13 to 16 less than about a quarter of a second after PAGE and the roll starts, but the purple lights do not show, because stock has not opened its page screen.

## The speed keys

- They change stock's own setting, the SCALE of FUNC + PAGE. It stays when PAGE is let go, shows in that window and is saved with the pattern. A box on the screen names it for a second.
- 1/2X, 3/4X and 3/2X come in on the pattern's next step, for all tracks at once, as when SCALE is changed in its window.
- TRIG 11 comes back at once, inside a 1/16, and puts the pattern where it would be had it run at 1X all along, so it is back on the bar. Pressed in the last two steps of the pattern's length it waits for the first. 1X set in the SCALE window is stock's: the pattern goes on from the step it is on.
- In ADVANCED the keys set MASTER SCALE. On stock that moves no track; here every track plays at its own speed times it, so all keep their relation, and the tracks' own settings are not touched. A track's step can then be a third of a pulse off stock's grid of 24 to a beat, and is played there.
- **A pattern in ADVANCED that was saved with MASTER SCALE on 1/2X, 3/4X or 3/2X plays at that speed with this module, where stock ignores it.** 1/8X, 1/4X and 2X there still move no track. Without the module the pattern plays as stock has it.
- They work playing and stopped, not in GRID or LIVE RECORDING. A:B and 1ST conditions count the loops that were played, not those of the pattern at 1X.
- A pattern change that is cued when TRIG 11 is pressed waits for the end of the pattern in its new place.

## The range loop

- FUNC + one trig stays stock's. The second key sets the loop, and the pattern plays on until it gets there: 9 and 11 pressed on step 6 play 6 7 8 9 10 11 9 10 11. Pressed inside the range, it plays on to the last key and loops from there; pressed after it, the pattern goes round first. The keys are lit from the press. Changing the keys of a loop already running keeps its place, or starts it on its first step if that place is now outside. The loop runs from the lowest to the highest key held, so a third key can widen it. It ends when fewer than two are held; FUNC can be let go first.
- Green pads and FX loop, as for a roll. The keys of the range light purple with the running light over them.
- The other trig keys stay stock's, apart from its white running light, and each key gets back what it showed before: in pattern select the bank's patterns stay lit.
- The keys mean steps on the page the selected track plays. A range does not cross pages and stops at the pattern's last step.
- It keeps its own count: three steps drift against the beat, and nothing restarts at the bar. After it the pattern is where it would have been.
- The range is counted in the selected track's steps. A track with another length or speed loops what it plays in the same stretch of time, rounded up to whole steps, so it can drift against the others.
- It works only while playing and outside GRID and LIVE RECORDING, and going into recording ends it. FUNC + PLAY and FUNC + STOP stay stock's clear and paste: let go of FUNC before STOP.

## How it works

Stock's page playback keeps a list of steps for each track and plays `list[step % count]` while the real step counter runs on. The mod writes a list of a few steps there. A roll whose hits do not fall on the track's own steps keeps its short list, but stock's preparing of that track's steps is held back (`0x4009b62a`), and the mod asks the same stock routine for a step whenever a hit is due and puts it in the queue the audio block plays from. Stock's counters are never touched, so nothing has to be put right afterwards. Three calls in stock's message loop are replaced (`0x400a4784`, `0x400a47ce`, `0x400a4804`), where it hands a pad's pressure, strike and lift to its windows: a pad tapped during a catch loop stops there. The pads' lights are swapped to stock's green palette entry and back; stock's own colours for them keep running underneath.

## Page loops in the header

- Stock's banner over the page while PAGE is held (NORMAL PLAYBACK, PLAYING PAGES) is gone.
- A black strip takes the place of the play, stop or pause mark right of the tempo: a tiny 1 2 3 4 in white, with one white pixel under each page that loops. A white row stays above and below it.
- It shows while PAGE is held, with no pixels if no page loops. Let go with no page chosen and the header is stock's again. With pages chosen it stays, playing or stopped, until they are unchosen under PAGE.
- Nothing else in the header moves: the tempo and the title, a kit's name included, stay stock's.
- PAGE + NO still plays all pages; the hint for it went with the banner.

## Lights

- With PAGE held, TRIG 1 to 4 are a low yellow, and green for a page in the loop (stock: dim red, red). The green is the panel's brightest; the yellow is kept low so it stands out.
- TRIG 13 to 16 and the keys of a FUNC range are purple at three quarters of full; TRIG 9 to 12 are teal, the pattern's speed twice as bright as the rest, and none is brighter if SCALE is on 1/8X, 1/4X or 2X. A held roll key is at full. While the pattern is stopped only the page and speed keys are lit. The teal borrows palette entries 0x4d and 0x4e while these lights are on.
- Every colour is an entry of stock's own palette, set through stock's LED routine. The panel's controller drives the LEDs as it does for stock; the module does no dimming or blinking of its own.
