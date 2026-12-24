# Testing

rytm-emu 2ac0f1f only, nothing on a unit yet. Mutes were read from the pattern's own step words, trigs from stock's pad
glow, sampled every 80 ms over one 16-step bar.

0.2.0, alone (TM02) and beside all of PF09's mods in one image:

- Trigs: with steps 1 to 16 muted on every track, a track switched off plays as many as with no mutes, the others none;
  with all switched off the bar is the same as with no mutes.
- Switches (16 checks): silent pads in the window, in CHROMATIC mode and in LIVE REC (nothing recorded); TRK + pad; a pad
  held into and out of the switches; clear all and undo there; the window over MUTE mode; GRID REC; closing the window.
- Mark (10 checks): TRIG MUTE, TRK MUTE, MUTES and MUTE beside a chain; gone when the mutes are, when every track is
  switched off, and on a pattern without mutes. Looked at over the mixer, under a bank lock, in MUTE, SCENE and CHROMATIC
  mode, PAGE held, TEMPO, a machine list; not drawn on the KIT and SONG menus or the pattern list.
- Random keys, RECORD included, weighted to this window and MUTE: 14 runs of 14 s with PF09's mods, 6 alone. None
  crashed; all still played and answered. (16 of them ran before the last changes, which only move names, boxes and marks by a pixel.)

0.1.0's checks of clear, hold and undo (18 alone and beside the others, 20 cycles in a row, a queued pattern change, a
64-step pattern) were run again and pass.

Not tested: a real unit, SONG mode, EUC tracks, the FX track's trigs by count (its switch is only seen on screen).
