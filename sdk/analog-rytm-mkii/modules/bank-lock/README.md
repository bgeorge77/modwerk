# Bank Lock

Tap a BANK key twice and pattern select stays on, as if you were holding the key, until you press NO. Version 0.1.0-experimental, for the Analog Rytm MKII on OS 1.74. Emulator only so far.

## Tutorial

1. Tap BANK A twice, quickly (within about half a second). The TRIG keys stay lit for bank A, no CHOOSE PTN countdown shows, and BANK A flashes.
2. Press TRIG keys to choose patterns, as with BANK held.
3. Press any other BANK key to change bank. The lock stays and that key flashes.
4. Tap a BANK key twice again, or press NO, to go back to normal.

## How it behaves

- A single tap and a held BANK key are stock's. Two taps further apart than `DOUBLE` in `src/main.c` (10 UI ticks, about half a second) are stock's too: the second closes CHOOSE PTN.
- Tap, then tap and hold: the TRIG keys choose patterns while the key is down, and letting go returns to normal, locked before or not. A second tap counts as held after `HOLD` (6 ticks, about 0.3 s).
- The flashing is 0.2 s dark, 0.2 s lit (`BLINK`), and starts when the second tap is let go.
- FUNC + BANK stays stock's, locked or not: A to D change the pattern mode and the lock stays.
- A window that is waiting for NO gets it first. With FIXED VELOCITY, a menu, TEMPO or a message such as PTN: DIRECT JUMP up, the first NO closes it and the next ends the lock. CHAIN + NO and FUNC + NO stay stock's.
- While locked the TRIG keys choose patterns, in GRID RECORDING too, so they place no trigs until the lock ends.
- Only patterns with data light up, so an empty bank looks dark while locked, but for its flashing BANK key.
- Chains are stock's: hold one TRIG key and press others for a new chain; a single press replaces the pattern in the brackets; CHAIN + LEFT or RIGHT moves the brackets, and between or after patterns a press inserts one.
- NO with a TRIG key held ends the lock when that key is let go, as stock does for BANK.
- If stock leaves pattern select by itself, the lock ends with it.

## FUNC + TRIG while locked

While the lock is on and the sequencer plays, FUNC + TRIG never picks a pattern. Stock already ignores it in SEQUENTIAL and TEMP JUMP, but picks in DIRECT START and DIRECT JUMP, which would change the pattern when FUNC and two TRIG keys are meant to loop steps (Roll Repeat). A TRIG key alone picks as always. While stopped, FUNC + TRIG is stock's.

## A TRIG key stock thinks is still held

In pattern select stock lists the TRIG keys that are down, and drops a key only when its release reaches the pattern select screen. A release that goes elsewhere leaves the key listed: pattern select then never ends, and RECORD, PLAY and STOP stay copy, clear and paste, so the sequencer cannot be started or stopped until that TRIG key is pressed and released again. Stock can get there by itself; a lock keeps pattern select on long enough to make it likely (BL04 has it). From PF04 on, every UI tick this mod drops a listed TRIG key that is not physically down, and ends pattern select if that was the last thing keeping it on.

## DIRECT START

In DIRECT START stock restarts on the next 16th, counted from one pulse (1/24 of a quarter note, about 20 ms at 120 BPM) before a 16th sounds. A pick that close before a 16th, or any time after it, waits for the following one, so a tap on the beat that comes a little late restarts a whole 16th late.

With this mod, a pick from one pulse before a 16th to two pulses after it counts for that 16th:

- Before the 16th sounds: the new pattern's first step sounds on it, in place of the old pattern's.
- After it: the new pattern's first step sounds at once (within a pulse) and the pattern runs as if it had started on that 16th, so its second step falls on the next 16th. Nothing drifts.
- Later in the step, the pick is stock's: the restart is on the next 16th.

MIDI clock out is not disturbed: the same number of clock bytes at the same times as stock. On an external clock, and for any other pattern mode, nothing changes. `LATE` in `src/main.c` sets the share of a step that counts for the 16th just passed (2 = the first half of the counter's step). This applies to every pick in pattern select while playing, locked or not.

## How it works

Stock stays in pattern select while it takes a BANK key as held. The mod lets the second tap's press through and keeps every BANK release from stock while locked. It replaces two words of stock's data, both in PatternSelectionView's vtable: the key handler (`0x401cccbc`), to catch NO only when no window above took it, and the LED routine (`0x401cccc8`), so stock does not relight the flashing key in its dark half.

For DIRECT START the key handler looks at the request stock has just made (`0x405c8d98`) and, inside the window, sets stock's own countdown (`0x405c8d94`) to one pulse. Stock then restarts by itself. For the few milliseconds after it, a routine at the end of the audio block (`ev_render_out`) gives the sequencer its next quarter pulses early, moving the sequencer's time on with them, until the pattern has made up the pulses it started late, and holds MIDI clock off for exactly those pulses. Outside those milliseconds the routine is one test. Nothing is saved with projects.
