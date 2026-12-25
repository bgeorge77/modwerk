# Quantize Retrig to Swing

Analog Rytm MKII, OS 1.74, core-ar2 0.7. By bgeorge77. Tested in rytm-emu only.

Put one hi-hat trig on step 1, give it a retrig that runs the whole bar, and turn up SWING: the roll now swings with the other tracks. On stock only the trig itself is moved, and the roll after it runs straight.

GLOBAL (the gear) > CONTROL > SEQUENCER CONFIG > **QUANT RTRG TO SWING**. Checked to begin with. YES turns it over, RIGHT checks it, LEFT unchecks it. Unchecked, retrigs play as on stock. The setting is kept with the GLOBAL slot, over power off too.

## Details

- A hit that falls on a step plays when a trig on that step would play.
- A hit between two steps (1/32, triplets and so on) sits in proportion between them, so a fast roll breathes with the swing and stays even inside each step.
- The number of hits stays the same: LEN is counted on the straight grid.
- Micro timing moves the whole roll, as on stock.
- With Improved EFGH's SWING grooves the roll follows the groove. Without that module it follows stock's swing.
- Rolls played on the pads (the track's RETRIG menu) are not touched. QUANT RTRG TO SEQ, from Live Rec Retrig Fix, is the box for those.

## How it works

Stock's retrig engine counts 960 ticks down to each hit against the musical clock, in the audio block. Two sites, 0x4009afce (the trig event, to learn the step) and 0x40120470 (the roll being armed), mark a roll as this module's. A handler on ev_render_out then moves the deadline of the next hit, and the roll's end with it, for one track in a block. 0x400ec23e adds the menu row. `efgh_shift` is a weak symbol.

The setting is the last spare bit of the GLOBAL slot, reached with a hand-made descriptor and not declared, so the project layout id does not change. For a Modwerk release it should be declared.
