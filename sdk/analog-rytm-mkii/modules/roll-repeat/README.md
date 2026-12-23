# Roll Repeat

Hold PAGE and hold one of TRIG 13 to 16 to repeat a short piece of the pattern. Let go and the pattern carries on where it would have been. Version 0.1.0-experimental, for the Analog Rytm MKII on OS 1.74. An earlier build, without the range loop, has run on one unit.

| Hold PAGE and | Repeats | At normal track speed |
| --- | --- | --- |
| TRIG 13 | 1/16 | 1 step |
| TRIG 14 | 1/8 | 2 steps |
| TRIG 15 | 1/4 | 4 steps |
| TRIG 16 | 1/2 | 8 steps |

Hold FUNC and two TRIG keys to loop the steps between them: FUNC + TRIG 5 + TRIG 8 loops 5 6 7 8.

## Tutorial

1. Play a pattern, outside GRID and LIVE RECORDING.
2. Hold PAGE. TRIG 13 to 16 light dim purple.
3. Hold TRIG 16: the current half bar repeats, and the key turns bright.
4. Keep holding and press TRIG 15, 14, then 13. Each one narrows the piece inside the last. Let one go and a key you still hold takes over.
5. Let go. The pattern is where it would have been without the roll.

## How it behaves

- TRIG 13 repeats the step nearest the press: up to half a step before it is heard, or after. Pressed after it, the next step still plays once, since the Rytm prepares each step one step early. `EARLY` in `src/main.c` sets how early a press may come; 0 always takes the step being heard.
- TRIG 14 to 16 line up with the beat and start and end one to two steps after the finger.
- A dim white light runs over TRIG 1 to 16 while PAGE is held, on the step the selected track is playing. In a roll it stays on the steps that repeat.
- Green pads and FX roll. Press a pad while PAGE is held to leave that track out, as for page playback: it plays on underneath.
- Page playback comes back after a roll. PAGE + TRIG 13 to 16 no longer end page playback; PAGE + TRIG 5 to 12 and PAGE + NO still do.
- PAGE can be let go first: the roll lasts while the trig key is down.
- Locks, retrigs, swing and micro timing repeat with the step. Trig probability is rolled again on every pass. 1ST and A:B conditions and cued fills follow the pattern's true position, during a roll and after it.
- Lengths are note values. A track at 2X repeats two steps for 1/16; a track whose steps do not fit rounds up to whole steps.
- A track shorter than the piece repeats whole. Where the pattern's end cuts the last piece short, the piece is taken from the last steps.
- STOP, a pattern change and entering a recording mode end the roll. Press the key again for another.
- Press TRIG 13 to 16 less than about a quarter of a second after PAGE and the roll starts, but the purple lights do not show, because stock has not opened its page screen.

## The range loop

- FUNC + one trig stays stock's. The second key sets the loop, and the pattern plays on until it gets there: 9 and 11 pressed on step 6 play 6 7 8 9 10 11 9 10 11. Pressed inside the range, it plays on to the last key and loops from there; pressed after it, the pattern goes round first. The keys are lit from the press. Changing the keys of a loop already running keeps its place, or starts it on its first step if that place is now outside. The loop runs from the lowest to the highest key held, so a third key can widen it. It ends when fewer than two are held; FUNC can be let go first.
- Green pads and FX loop, as for a roll. The keys of the range light purple with the running light over them.
- The keys mean steps on the page the selected track plays. A range does not cross pages and stops at the pattern's last step.
- It keeps its own count: three steps drift against the beat, and nothing restarts at the bar. After it the pattern is where it would have been.
- The range is counted in the selected track's steps. A track with another length or speed loops what it plays in the same stretch of time, rounded up to whole steps, so it can drift against the others.
- It works only while playing and outside GRID and LIVE RECORDING, and going into recording ends it. FUNC + PLAY and FUNC + STOP stay stock's clear and paste: let go of FUNC before STOP.

## How it works

Stock's page playback keeps a list of steps for each track and plays `list[step % count]` while the real step counter runs on. The mod writes a list of a few steps there. It patches no stock instruction.

## Page loops in the header

- Stock's banner over the page while PAGE is held (NORMAL PLAYBACK, PLAYING PAGES) is gone.
- While the sequencer plays and pages loop, the play arrow in the header is a loop mark, with the looping pages beside it: 1 to 4, each in its own place, the others blank. The tempo box grows to the left to make room.
- With no page loop, or stopped, the header is stock's. A long title, such as a parameter's name while its knob turns, keeps stock's header for that moment.
- PAGE + NO still plays all pages; the hint for it went with the banner.
