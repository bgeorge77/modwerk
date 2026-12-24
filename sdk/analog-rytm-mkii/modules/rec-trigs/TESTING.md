# Testing

## 0.1.0-experimental, 24 December 2026

rytm-emu, build RE01, four send effects and LFO RND beside it. Not tested on a unit.

| Check | Result |
| --- | --- |
| REC in the machine list; SRC, LEN, SLOT on the page | Shown |
| Trig on step 1, LEN 16, 127 BPM | 90,708 frames every loop; the step's sound starts 11 samples into the take |
| Another track plays the slot from step 9 of the same loop | The take, from its start |
| Player on the rec trig's own step | Silent on the first loop, then the loop before |
| Locks on LEN and SRC | Used |
| FILL condition | Records in a fill only |
| REC muted in MUTE mode | No new take |
| SLOT turned | New slot points at the take, old slot empty again |
| 30 BPM, LEN 128 | Stops at 33 s, inside the memory |
| SAMPLING page on a finished take, and opened during one | Waveform; naming box opened from the finished take. Writing the file not tested |
| Power off and on | Machine, SRC, LEN, SLOT and SMP kept |
| Other tracks with and without the rec trig | Sample for sample the same |
| No REC track, against the build without the module | Sample for sample the same |
| Cost with a take running most of the time | About 0.2 million instructions a second |
| SAMPLING page: a take made by hand, then rec trigs | The hand take stays |
| SLOT on a slot in use | The slot's entry is left alone |
| Random keys, 16 s each, RECORD, SAMPLING and REC's pad included | 12 runs, no crash. 10 play afterwards, one had cleared its pattern, one left PLAY dead (below) |

PLAY dead: in GRID RECORDING, hold a trig, press SAMPLING, press YES with an unsaved take there, release the trig. **Stock 1.74 does the same** with a take made by hand. Rec Trigs makes it easier to meet, because there is usually an unsaved take. STOP and PLAY do nothing until that trig key is tapped once.

Not tested: a unit, sound by ear, the `!` on screen, USB and AUDIO IN sources with a signal, probability and retrigs, kit and project load by hand, SONG mode, external clock, saving the file.
