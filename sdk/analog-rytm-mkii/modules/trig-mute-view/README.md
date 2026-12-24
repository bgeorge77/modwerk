# Trig Mute View (Analog Rytm MKII, OS 1.74)

The TRIG MUTES window (FUNC + BANK E) shows which tracks have trig mutes in the current pattern, and lets each track
opt in or out of them. The screen's footer says when mutes are holding something back.

**The window.** A small grid laid out as the pads, FX beside it. White box: the track has trig mutes and they work.
Outline: the track's trig mutes are switched off (its steps keep them). Plain: no trig mutes.

- MUTE: the pads (and the FX key) become switches, as in MUTE mode. A press switches that track's trig mutes off or on.
  They make no sound then. Pads are green for a track that plays all its trigs, dark for one with trig mutes working.
  MUTE again, or closing the window, gives the pads back. TRK + pad and FUNC + pad stay stock's.
- FUNC + PLAY: clears the active track's trig mutes (stock).
- FUNC + PLAY held for about a second: clears every track's.
- FUNC + PLAY again: puts back what the last clear took, until a mute changes, the pattern changes or the window closes.

The switches hold for every pattern and are all on again after power-off. Nothing is saved.
Stock starts MUTE mode when MUTE is pressed in this window; here it does not. MUTE outside the window is stock's.

**The footer's right end**, on every screen that has stock's footer:

- TRIG MUTE: a trig mute holds back a trig in the playing pattern (a mute on an empty step, or on a track switched off,
  does not count).
- TRK MUTE: a track is muted or soloed in MUTE mode.
- MUTES: both. MUTE: any of these, when a chain takes the room.

Clearing works on the current pattern only. Steps past a track's length are neither shown nor cleared, as on stock.

## How

Pointers replaced: four words of TrigMuteMenuView's vtable (keys 0x401d5c98, draw 0x401d5ca0, LEDs 0x401d5ca4, clear
0x401d5cc8) and the pad hit's word in KeyboardView (0x401e1834) and ChromPadsView (0x401e1430). Two 6-byte `jsr` sites
stand where the sequencer tests a step's mute bit (0x4009ab4e, 0x4009aef0): a few instructions more per step.
`ev_tick` (order 60) looks at the playing pattern five times a second. `ev_draw` (order 60) draws the footer's mark: it
fills its own box, rows 56 to 62, from column 88, 90, 102 or 107 to 127, and leaves the footer alone when no mute is
active. No storage. `HOLD` in src/main.c is the hold time in UI ticks (20 = about 1 s).

Build: put this folder in sdk/analog-rytm-mkii/modules/ and add `--module analog-rytm-mkii:trig-mute-view`.
