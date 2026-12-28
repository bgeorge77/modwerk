# Testing

Build SAVEKITS01 (stock 1.74, base 8c2aecf9, this module alone), sha256 1ebeee1b68055fec8bcb71c86092677b3e4e3f21cddac3b06864e54d0b443c7d, in rytm-emu, 28 December 2026. Not run on a unit.

Passed: two edited kits, YES (both kept after a load and after a power cycle) and NO (saved kits byte for byte the same); eight kits with scrolling, other keys ignored; the save before a load, YES and NO; overwriting a project; knobs turned and playing while the question is up; a new project with and without an edit; KIT menu (KIT), (ALL) and nothing to save; the tick box, also after a power cycle; pattern to kit links and active kit unchanged. 24 runs of 7 s random keys and knobs with RECORD: no crash, the keys and the sequencer answer after each. In the 12 without YES no saved kit changed.

Not tested: a unit, MANAGE PROJECTS' SAVE TO, a full +Drive, a leak measurement, the fallback for a box closed by something else.
