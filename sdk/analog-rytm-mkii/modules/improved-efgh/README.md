# Improved EFGH

The four windows of FUNC + BANK E to H (TRIG MUTES, ACCENT, SWING, SLIDE) work alike, and SWING is a 16-step groove for the whole pattern. For the Analog Rytm MKII, OS 1.74. Replaces Trig Mute View.

## All four windows
- Pads: lit in the page's color = the track takes part, dark = it does not. Press to switch. Marks are kept while a track is out. The switches hold for every pattern and are back on after a power cycle.
- TRK + pad selects a track. Pads make no sound while a window is open.
- Pad levels stay within stock's 0 to 15 (0.1.1). 0.1.0 sent up to 122, which on a real unit made teal far too bright and magenta white.
- TRIG MUTES (teal): bright = muted, faint = a trig that plays. ACCENT (magenta), SLIDE (blue): lit = marked.
- FUNC + PLAY clears the active track's marks. Keep it down: CLEAR ALL TRACK MASKS? counts down four squares, then every track is cleared. FUNC + PLAY again undoes.
- The footer says TRIG MUTE, TRK MUTE or MUTES while something is muted.

## SWING
- 16 steps, repeated, for every track that is in.
- LEVEL, knob A or UP / DOWN: swing in half percents, 20 to 80 %. Tap a TRIG key: that step follows the knob, or not.
- Knob D: the fraction on the screen's right, 1/384 a step. With no TRIG held that is the swing.
- Hold TRIG keys + LEFT / RIGHT or knob D: the steps' own shift, 1/384 a press, up to 23 either way. It adds to the swing.
- Lights: dark = on the grid, yellow = follows the knob, faint yellow = own late shift, pink = own early shift, amber = both.
- FUNC + LEFT / RIGHT moves the groove a step. FUNC + REC / PLAY / STOP copies, straightens, pastes it.

## Storage
The groove is kept in the retrig LEN, RATE and VEL of the FX track's steps, four copies, each value with a checksum. Steps of the FX track with a retrig on are left alone. No storage of Modwerk's is used, so the project layout does not change. A pattern without a groove is not written to and plays its own swing trigs until something is changed in the SWING window.
Stock's SWING amount and swing trigs are kept at the nearest it can play: on stock the pattern has the plain, late swing, without the steps' own shifts, early swing and half percents. Coming back, they are there again; if the amount was changed on stock, that counts.
