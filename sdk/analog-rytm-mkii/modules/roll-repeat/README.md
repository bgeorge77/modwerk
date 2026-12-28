# Page, Roll, Catch Looping

(Roll Repeat until 0.1.0; the id stays `roll-repeat`.)

Hold PAGE and hold one of TRIG 13 to 16 to repeat a short piece of the pattern. Let go and the pattern carries on where it would have been. Hold PAGE and hold TRIG 9, 10 or 12 to play the green tracks slower or faster; let PAGE go first and the speed stays on. Version 0.8.0-experimental (build RR32), for the Analog Rytm MKII on OS 1.74. This version has run in the emulator only.

**This is the test version RR31t.** It differs from the text below in this:

- A speed starts at once, as if it had begun on the last beat, so whole beats line up with everything that keeps the pattern's own time. (START on the test page: BEAT; NOW starts it from the step that sounds; STEP is RR31's next step.) On the pattern's last step it waits for the first.
- A step due up to a pulse before the press or the release is still played.
- PAGE tapped twice is locked: its key flashes, TRIG 1 to 16 and the pads do what they do under PAGE. PLAY MODE, MUTE, CHRO, SCNE or PERF give the pads to that mode, PAGE takes them back. PAGE again, or NO, ends the lock, and so does a recording mode. Pattern select, menus and the TRIG MUTES, ACCENT, SWING, SLIDE and SCALE windows come first while they are open. A speed held while the lock ends is locked.
- Pads that take part are pink (PADS on the test page), as stock's green is that of MUTE.
- The module `test-page` beside it takes the SONG MODE key.

| Hold PAGE and hold | Speed | then, at SCALE 1X, TRIG 13 repeats | 14 | 15 | 16 |
| --- | --- | --- | --- | --- | --- |
| TRIG 9 | 1/2 | 1/16 | 1/8 | 1/4 | 1/2 |
| TRIG 10 | 3/4 | 1/24 | 1/12 | 1/6 | 1/3 |
| TRIG 11 | 1, the pattern's own | 1/32 | 1/16 | 1/8 | 1/4 |
| TRIG 12 | 3/2 | 1/48 | 1/24 | 1/12 | 1/6 |

The speed is on top of the pattern's SCALE, which does not change: a pattern on 3/4X plays at 9/16X with TRIG 10. Whatever the two are, 13 repeats half a step of the pattern, 14 one step, 15 two and 16 four.

Hold FUNC and two TRIG keys to loop the steps between them: FUNC + TRIG 5 + TRIG 8 loops 5 6 7 8.

## Which tracks take part

One choice, the pattern's own, serves page loops, rolls, speeds and catch loops. A green pad takes part, an unlit one plays on underneath. Tap a pad, or FX, to take its track in or out:

- while PAGE is held, as on stock, for page loops, rolls and speeds
- while a catch loop is on, from the second TRIG key until fewer than two are held, FUNC held or not

The choice stays after the loop, as stock's does. During a catch loop a tapped pad makes no sound and does not change the selected track. With FUNC held and no loop yet, pads are stock's: they play at the trig page's velocity, or preselect mutes in MUTE mode.

## The reminder

Hold FUNC while the pattern plays, outside the recording modes, and all 16 TRIG keys glow a low purple: any two of them make a catch loop. It shows over the parameter pages, also in MUTE, CHRO, SCNE and PERF mode. It stays away where the TRIG keys show something else: pattern select, menus, and the TRIG MUTES, ACCENT, SWING, SLIDE and SCALE windows. In those five windows FUNC + TRIG is stock's and no loop starts.

## Tutorial

1. Play a pattern, outside GRID and LIVE RECORDING.
2. Hold PAGE. TRIG 13 to 16 light dim purple, TRIG 9 to 12 teal, the brightest the speed now.
3. Hold TRIG 16: the current beat repeats, and the key turns bright.
4. Keep holding and press TRIG 15, 14, then 13. Each one narrows the piece inside the last. Let one go and a key you still hold takes over.
5. Hold TRIG 12 as well: the green tracks run half as fast again and the same keys roll triplets. Let go and it is back.
6. Hold TRIG 12 and let PAGE go first: SPEED 3/2 LOCKED, and the PAGE key stays teal. PAGE + TRIG 11 unlocks.
7. Let go. The pattern is where it would have been without the roll.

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

- They are for playing, like the rest of what PAGE does: nothing in the pattern changes and nothing is saved. FUNC + PAGE still shows the pattern's SCALE. A box on the screen names the speed for a second.
- A speed lasts as long as its key is held. With two held the last one pressed counts, and letting it go gives the other. After it the pattern is where it would have been.
- PAGE let go before the key locks the speed: the box says SPEED 3/2 LOCKED. A tenth of a second or so between the two keys counts as letting go of both, which does not lock. A locked speed stays through STOP, PLAY and pattern changes until PAGE + TRIG 11. Another key held over it returns to the lock. Rolls never lock. The speed is 1 after power-up.
- The PAGE key itself is teal while a speed other than 1 is on. It is green while pages loop; with both it is teal, as the header shows the pages.
- Only green tracks change speed. The others play on as if no key were held. Tap a pad, or FX, under PAGE to take its track in or out while a speed is on: out, it is back in its true place at once.
- 1/2, 3/4 and 3/2 come in on the pattern's next step, for all green tracks at once. In ADVANCED each runs at its own SCALE times the speed.
- Letting go, or TRIG 11, comes back at once, wherever the pattern is: a hit already sounding rings out, nothing else of the speed is played, and the next step is the one the pattern would have reached by itself.
- A pattern change comes when it would have come without the speed. A locked speed goes on in the new pattern, from its first steps.
- The BPM, the metronome, MIDI clock and sync out, the delay, LFOs and tempo synced effects do not change. Micro timing follows the speed. Swing, retrigs and note lengths stay those of the BPM.
- Live recording puts a hit where the pattern really is, not at the step a green track is heard playing.
- It works with the Rytm following MIDI clock as well.
- The keys work playing and stopped, not in GRID or LIVE RECORDING; a speed that is on stays on there. A:B and 1ST conditions count the loops that were played.
- Until 0.6.0 a speed took the whole pattern, metronome included, and could run on for up to two steps after the key.
- Until 0.4.1 these keys set SCALE itself, and MASTER SCALE moved the tracks in ADVANCED. Neither is so now: ADVANCED plays as on stock.

## The PAGE banner

Hold PAGE for half a second and touch nothing else: a box lists what the TRIG keys do. It goes at the next TRIG key, pad, knob or any other key, which does its job as always, and when PAGE is let go. It does not come up in GRID or LIVE RECORDING.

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

At another speed stock goes on counting every track at its own pace, and its preparing of the green tracks' steps is held back in the same place. The mod counts for each of them where it would be, from where it was when the speed came on, and queues each step itself when it is due. To come back it takes what waits out of the queue and lets stock prepare again.

## Page loops in the header

- Stock's banner over the page while PAGE is held (NORMAL PLAYBACK, PLAYING PAGES) is gone.
- A black strip takes the place of the play, stop or pause mark right of the tempo: a tiny 1 2 3 4 in white, with one white pixel under each page that loops. A white row stays above and below it.
- It shows while PAGE is held, with no pixels if no page loops. Let go with no page chosen and the header is stock's again. With pages chosen it stays, playing or stopped, until they are unchosen under PAGE.
- Nothing else in the header moves: the tempo and the title, a kit's name included, stay stock's.
- PAGE + NO still plays all pages; the hint for it went with the banner.

## Lights

- With PAGE held, TRIG 1 to 4 are a low yellow, and green for a page in the loop (stock: dim red, red). The green is the panel's brightest; the yellow is kept low so it stands out.
- TRIG 13 to 16 and the keys of a FUNC range are purple at three quarters of full; TRIG 9 to 12 are teal, the speed now twice as bright as the rest. A held roll key is at full. They are lit while the pattern is stopped too, where holding a roll key does nothing: dark keys looked like a fault. The teal borrows palette entries 0x4d and 0x4e while these lights or the PAGE key's teal are on. The PAGE key has a light of its own, which stock leaves dark.
- Every colour is an entry of stock's own palette, set through stock's LED routine. The panel's controller drives the LEDs as it does for stock; the module does no dimming or blinking of its own.

## Live recording in a page loop

- What is played goes on the step that is heard. Stock leaves the counter running through the whole pattern while pages loop, and records there: with page 1 looping, a hit heard on step 1 can go on step 33.
- The same goes for what a held pad or NO wipes, the RETRIG menu's writing to steps, and MIDI notes. Knob locks were right in stock already.
- While a speed is locked, a hit goes where the faster or slower track is, micro timing included. Stock wipes ten times a second, so at 3/2 a held pad can pass over a step.
- Sites: `0x400b46a2`, `0x400b43ec` (the recorder), `0x400c7f3e`, `0x400c8062`, `0x400c807a`, `0x400c8080`, `0x400c81b0` (the step handler), `0x400e2748`, `0x400e2820`, `0x400e29ca` (the RETRIG menu), `0x4009a7e2` (the step a track plays).
