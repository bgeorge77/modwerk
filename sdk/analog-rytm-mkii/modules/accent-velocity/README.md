# Accent Velocity

The ACCENT box (FUNC + BANK F) also shows the active sound's four velocity mods and sets them. Version 0.1.1-experimental, for the Analog Rytm MKII on OS 1.74. Emulator only so far.

0.1.1: the destination lists of the LFO and LFO RND pages stay up. 0.1.0 took them for its own (same height on the screen) and closed them at every tick.

## Using it

1. Press FUNC + BANK F. The header names the track, for example BD ACCENT.
2. LEVEL, UP and DOWN set the accent amount, and the TRIG keys place accents, as on stock.
3. Turn one of knobs A to D, or push it, to choose what that velocity mod moves. YES (or pushing the same knob again) keeps the choice, NO puts the old one back. An outlined line is not kept yet.
4. Turn one of knobs E to H to set that mod's amount, -128 to 127. Push and turn for steps of 8. FUNC + turn sets 0.
5. NO or YES closes the box.

While an amount turns, and for a moment after, the header reads for example HIT 31 ACC 40: what a plain hit gets of the amount, and what an accented one gets.

## Good to know

- An accent adds to the trig's velocity, up to 127, and the velocity mods follow the sum. At the usual trig velocity of 100 a plain hit already gets 78 % of an amount, and accents above 27 make no further difference to the mods. Lower the track's trig VEL to make accents stand out more.
- The readout uses the track's default trig velocity. A step with its own velocity gets its own share.
- These are stock's velocity mods, the same as SOUND SETTINGS > VELOCITY MOD. They are saved with the sound and kit; the accent amount and the accents are saved with the pattern.
- Turning another top knob while a list is open keeps the first list's choice. Changing track with a list open puts the old one back.
- Copy, paste and clear in the box act on the accents only, as on stock.
- On the FX track, which has no velocity mods, the box is stock's.

## How it works

Three words of AccentMenuView's vtable (0x401ccea8) are replaced: key (+8), draw (+16) and the encoder thunk of its second base (+92). What the module does not handle goes to stock's routines. The dials, fader, lettering and list are stock's, at the places MODULATION SETUP puts them, 11 rows higher so that the footer stays. Slots are written with stock's setters. Nothing is added to projects or kits.

It asks for a new frame on the UI tick only when something shown has changed.
