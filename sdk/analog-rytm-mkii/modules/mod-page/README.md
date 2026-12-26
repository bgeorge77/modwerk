# Modulation Page

FUNC + FIX shows and sets the sound's velocity mods and aftertouch mods, with stock's fixed velocity beside the first and live pad pressure beside the second. Version 0.2.0-experimental, for the Analog Rytm MKII on OS 1.74. Emulator only so far.

## Using it

1. Press FUNC + FIX: the active track's four velocity mods, for example BD VELOCITY.
2. Press FUNC + FIX again, or RIGHT: its four aftertouch mods. LEFT goes back.
3. Turn one of knobs A to D, or push it, to choose what that mod moves. YES (or pushing the same knob again) keeps the choice, NO puts the old one back. An outlined line is not kept yet.
4. Turn one of knobs E to H to set how much, -128 to 127. Push and turn for steps of 8. FUNC + turn sets 0.
5. On the velocity page LEVEL, UP and DOWN set the fixed velocity, as on stock. Below 1 is AUTO, the track's own trig VEL. FIX switches fixed velocity on and off, on either page; its label is boxed while it is on.
6. On the aftertouch page an arrow pushes a pad down while you press one, and the number is how hard, 0 to 127 (MIDI aftertouch too). LEVEL, UP and DOWN set the pressure by hand, as LEVEL does on stock's AFTERTOUCH screen, so you can hear the mods without holding a pad. FUNC + LEVEL sets 0.
7. NO, YES, or FUNC + FIX on the aftertouch page closes it.

## Good to know

- These are stock's own mods, the same as SOUND SETTINGS > VELOCITY MOD and AFTERTOUCH, and the velocity ones are also on the ACCENT page if Accent Velocity is installed. They are saved with the sound and kit. This module saves nothing of its own.
- With fixed velocity on, every pad hit has the same velocity, so velocity mods give every hit the same amount.
- Turning another top knob while a list is open keeps the first list's choice. Changing page or track with a list open puts the old one back.
- Pressure set by hand goes back to 0 when you leave the aftertouch page or change track. Pressing and releasing the pad ends it too.
- The page opens on the velocity mods each time.
- On the FX track, which has no such mods, the box is stock's.
- Improved Modulation leaves FUNC + FIX to stock, and its FIX and CHRO holds do nothing while the page is open. Links made with them show here.

## How it works

Three words of the FIXED VELOCITY box's vtable (0x40234ec0) are replaced: key (+8), draw (+16) and the encoder thunk of its second base (+92). The pressure is stock's own value (a word a track), read and set through the two routines its AFTERTOUCH screen uses. What the module does not handle goes to stock's routines. Drawing, list and setters are stock's, as in Accent Velocity; the list starts one row lower (LIST_Y 9) so that each module knows its own.
