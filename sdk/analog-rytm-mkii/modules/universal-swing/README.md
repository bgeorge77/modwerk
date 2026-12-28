# Improved EFGH

The four windows of FUNC + BANK E to H (TRIG MUTES, ACCENT, SWING, SLIDE) work alike, and SWING is a 16-step groove for the whole pattern. For the Analog Rytm MKII, OS 1.74. Replaces Trig Mute View.

## All four windows
- Pads: dark = the track does not take part. In TRIG MUTES, ACCENT and SLIDE, faint = it does but has no marks, bright = it has some. In SWING, lit = it takes part. Press to switch. The FX key is the same for the FX track; it stays dark in ACCENT, which does nothing to that track. Marks are kept while a track is out. The switches hold for every pattern and are back on after a power cycle.
- With FUNC or TRK held, the selected track's pad is red and the others keep their color, dimmed.
- TRK + pad or FX selects a track. Pads make no sound while a window is open.
- Pad levels stay within stock's 0 to 15 (0.1.1). 0.1.0 sent up to 122, which on a real unit made teal far too bright and magenta white.
- In ACCENT, LEFT and RIGHT step through five brightness pairs for plain and accented trigs (TRIG LIGHTS 1 OF 5; starts at 2, back there after a power cycle). For choosing one on a unit; to be removed then. Unlit TRIG keys are fully off there: elsewhere stock leaves them a faint white.
- TRIG keys in TRIG MUTES (teal), ACCENT (magenta) and SLIDE (blue), for the selected track: brightest = marked on every track (as FUNC + TRIG does), medium = marked on this one, faint = a trig without a mark, dark = neither.
- FUNC + PLAY clears the active track's marks. Keep it down: CLEAR ALL TRACK MASKS? counts down four squares, then every track is cleared. FUNC + PLAY again undoes.

## Key lights
- MUTE is light green while tracks are muted and MUTE mode is closed (stock: a dimmer version of the color it has in MUTE mode). BANK E, F, G, H glow faintly in their page's color while the playing pattern has a trig held back, an accented trig, a trig moved by the groove, a sliding trig. Tracks that are out do not count, nor do muted trigs for F, G and H, nor accents at amount 0.
- Stock's lights win: MUTE red in MUTE mode, the current bank red. So a pattern in banks E to H hides the glow of its own bank's key.
- The colors sit in palette entries 0x41 to 0x45, and the open window's in 0x46 to 0x4b, low cyans that stock was not seen to use.

## SWING
- 16 steps, repeated, for every track that is in.
- LEVEL, knob A or UP / DOWN: swing in half percents, 20 to 80 %. Tap a TRIG key: that step follows the knob, or not.
- Knob D: the fraction on the screen's right, 1/384 a step. With no TRIG held that is the swing.
- Hold TRIG keys + LEFT / RIGHT or knob D: the steps' own shift, 1/384 a press, up to 23 either way. It adds to the swing.
- Screen: the swing, a bar a step (up is late, down early), a mark under each held step. The fraction is the last held step's whole shift, or the swing with none held.
- Lights: dark = on the grid, yellow = follows the knob, faint yellow = own late shift, pink = own early shift, amber = both.
- FUNC + LEFT / RIGHT moves the groove a step. FUNC + REC / PLAY / STOP copies, straightens, pastes it.

## Storage
The groove is kept in the retrig LEN, RATE and VEL of the FX track's steps, four copies, each value with a checksum. Steps of the FX track with a retrig on are left alone. No storage of Modwerk's is used, so the project layout does not change. A pattern without a groove is not written to and plays its own swing trigs until something is changed in the SWING window.
Stock's SWING amount and swing trigs are kept at the nearest it can play: on stock the pattern has the plain, late swing, without the steps' own shifts, early swing and half percents. Coming back, they are there again; if the amount was changed on stock, that counts.
