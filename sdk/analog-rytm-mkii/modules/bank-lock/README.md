# Bank Lock

Tap a BANK key twice and pattern select stays on, as if you were holding the key, until you press NO. Version 0.2.1-experimental, for the Analog Rytm MKII on OS 1.74. Emulator only so far.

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

Until 0.1.0 this mod also changed when DIRECT START restarts. That is now its own mod, Improved DIRECT START (`direct-start`). Each works without the other, and they share no patched words.

## How it works

Stock stays in pattern select while it takes a BANK key as held. The mod lets the second tap's press through and keeps every BANK release from stock while locked. It replaces two words of stock's data, both in PatternSelectionView's vtable: the key handler (`0x401cccbc`), to catch NO only when no window above took it, and the LED routine (`0x401cccc8`), so stock does not relight the flashing key in its dark half.

Nothing runs in the audio interrupt and nothing is saved with projects.

0.2.1: in DIRECT START mode with Improved DIRECT START 0.2.0 installed, FUNC + TRIG goes through while locked and playing, for its repeat. Without that mod nothing changes.
