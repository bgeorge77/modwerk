# Testing (rytm-emu, 2026-12-26; not run on a unit)

In OW03 (PF18's set + one-way-lfo and this module), project lock unchanged:

- UP on a held trig: window up, retrig on, still on when the trig is opened again later. A second UP steps RATE. UP kept down does it once.
- DOWN and RTRG open the window with retrig off, their second press switches it on, as stock. RTRG after UP switches it off.
- Two held trigs both switched on, a trig not held stays off, a newly placed trig works.
- UP pressed before the trig, and FUNC + UP: retrig stays off.
- LEN and RATE start as Default RETRIG Length sets them.
- 12 random key runs around it with RECORD, PAGE, PLAY and knobs, 12 general ones: no crash, screen answers.
- Not tested: a real unit, Quick Trig Conditions 0.2.0 beside it, song mode.
