# Fill Rec

Trigs you play in LIVE RECORDING while a fill is on are recorded with the FILL condition, so they play in fills only. In GRID RECORDING, hold FILL and tap a TRIG key to make a FILL trig. Version 0.2.0-experimental, for the Analog Rytm MKII on OS 1.74. The live recording part runs on a unit; the grid part is emulator only.

## Tutorial

1. Press RECORD + PLAY for LIVE RECORDING.
2. Hold FUNC and tap FILL twice: the fill locks on.
3. Play pads or TRIG keys. What you add gets the FILL condition.
4. Tap FILL to end the lock. What you play now records as normal, and the fill trigs stay silent until the next fill.

In the grid: press RECORD, hold FILL and tap TRIG keys. Each of those trigs is now a FILL trig.

## How it behaves

LIVE RECORDING:

- Any fill counts: FILL held, locked with FUNC + FILL FILL, or the one-loop fill of FUNC + FILL, from the moment it starts.
- A step that already has a trig keeps its condition when you play over it, as on stock. The new hit's velocity and timing are recorded on it, also as on stock.
- A step with only a lock trig has no sound yet, so a hit there is new and gets FILL, unless the lock trig has a condition of its own.
- The condition is stock's own. It shows on TRC, can be changed there, and plays on a Rytm without the mod.
- A track with EUC on records as on stock, with no FILL condition: there a step's condition belongs to a Euclidean pulse, and the grid's trigs do not play.
- Pads in CHROMATIC mode, RTRG rolls and MIDI notes get FILL like any other hit.
- Stock erases the trigs a held note passes over. That still happens during a fill, so play short hits over a beat you want to keep.

GRID RECORDING, with FILL held down:

- An empty step gets a new FILL trig.
- A step that has a trig keeps it, and FILL replaces the condition it had.
- A FILL trig comes off when tapped again, as any trig does on stock.
- A lock trig gets FILL and becomes a trig when the key is released, as on stock.
- With EUC on, the key's pulse gets FILL. Tapped again it stays.
- The fill plays while FILL is held, as on stock.
- A latched fill alone changes nothing in the grid, and FUNC + TRIG and STEP RECORDING stay stock's.

For the other way round, TRIG held and then FILL, add Quick Trig Conditions by Nathaniel Pavel (`quick-fill-trig-condition`). The two link together and share no sites.

## How it works

For LIVE RECORDING the mod replaces one call in stock's live recorder (`0x400b46ba`), the one that puts the trig on its step. It runs in the UI task, once a recorded note.

Stock turns a one-loop fill on and off a step early, while the last step of the loop before still plays. So a second site, at the start of each track's loop (`0x4009974e`), keeps the fill state and last step of the loop that is ending, and a hit on that step goes by them. That is about 16 instructions a track a loop. Nothing extra is saved with projects.

For the grid, five sites in the TRIG key's code (`0x4003d5ca`, `0x4003d5f2`, `0x4003d642`, `0x4003d6f6`, `0x4003d70c`) ask whether FILL is down, once a key press.

## Known limit

If the pattern changes right after a one-loop fill, a hit on the fill's very last step records without the FILL condition.
