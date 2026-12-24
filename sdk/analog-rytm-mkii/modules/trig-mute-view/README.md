# Trig Mute View (Analog Rytm MKII, OS 1.74)

The TRIG MUTES window (FUNC + BANK E) shows which tracks have trig mutes in the current pattern: a small grid laid
out as the pads, FX beside it, and a white box on each track that has any. It also says what FUNC + PLAY does.

- FUNC + PLAY: clears the active track's trig mutes (stock).
- FUNC + PLAY held for about a second: clears every track's.
- FUNC + PLAY again: puts back what the last clear took, until a mute changes, the pattern changes or the window closes.

Current pattern only. Steps past a track's length are neither shown nor cleared, as on stock.

Two vtable words of stock's TrigMuteMenuView are replaced (draw 0x401d5ca0, clear 0x401d5cc8), plus one `ev_tick`
handler that works only while the window is open. No storage, no code in the audio block. `HOLD` in src/main.c is
the hold time in UI ticks (20 = about 1 s).

Build: put this folder in sdk/analog-rytm-mkii/modules/ and add `--module analog-rytm-mkii:trig-mute-view`.
