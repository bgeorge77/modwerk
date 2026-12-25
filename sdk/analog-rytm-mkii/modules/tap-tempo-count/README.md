# Tap Tempo Count

Shows in stock's TAP window how many taps the tempo is averaged from. Version 0.1.0-experimental, for the Analog Rytm MKII on OS 1.74. Emulator only.

## Tutorial

1. Hold FUNC and tap TEMPO in time. The tempo is set at the fourth tap, as on stock.
2. Keep FUNC held and keep tapping: the window shows AVG OF 5, OF 6 and so on, with a box for each tap, up to 16.
3. Let go of FUNC when the tempo is right. The next hold starts a new count.

## How it behaves

Stock already averages every tap of one hold, up to the last sixteen, but its window does not say so. This mod only draws; the tempo is worked out as on stock. From the sixteenth tap on the oldest tap drops out and all boxes stay full. There is nothing to switch on, and nothing is saved.

One late tap moves the tempo while it is the latest one. A skipped tap counts as one long gap: let go of FUNC and start again.

## How it works

One site: `0x4006a126`, the call that writes BPM in the window's draw routine. The mod makes that call, then draws the count from the view's own counter.
