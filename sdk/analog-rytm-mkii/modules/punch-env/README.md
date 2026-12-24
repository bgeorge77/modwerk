# Punch Envelope

## Overview

Module for the Analog Rytm MKII, OS 1.74. A switch a sound, one for the AMP envelope and one for the
FILTER envelope, that makes the envelope's fall start with a short exponential burst and then settle
into the DEC tail. It is the shape an EXP one-shot LFO gives when it is aimed at a level, built into
the envelope, so the LFO stays free.

Version **0.1.0-experimental**. Emulator only so far: not yet run on a unit.

## Controls

| Control | Action |
| --- | --- |
| Hold AMP, press any knob | The selected track's AMP PUNCH steps OFF, 1, 2, 3. The header reads it while AMP is held. |
| Hold FLTR, press any knob | The same for the FILTER envelope. |

PUNCH 1, 2 and 3 leave 1/2, 1/4 and 1/8 of the level for the tail: 6, 12 and 18 dB of punch. The
burst has a time constant of 8 ms and is over after 64 ms. DEC sets the tail as before. The setting
belongs to the sound: it is saved with the kit or sound, and a sound lock carries it. The FX track
has none.

## How it works

Stock's envelopes run in the voice hardware. Each audio block (0.67 ms) the OS sends every voice a
record, a target level and a rate, and the hardware runs one segment: a straight ramp (the attacks)
or a one-pole, which is an exponential (AMP DEC, FILTER DEC and REL). Stock's fall is therefore
already exponential; what an EXP LFO adds is a second, faster exponential on top:

    level(t) = tail(t) x (K + (1 - K) x exp(-t / 8 ms))

The module makes that out of stock's records, for the 96 blocks the burst lasts:

- **AMP, while stock holds the top** (HLD, a held note, DEC at INF): the record becomes a one-pole
  toward K. The clock starts when the attack reaches the top.
- **AMP and FILTER in their decay**: the burst's share of the slope is added to the decay's rate, a
  new rate each block (`tools/punch_table.py`). Stock sends the decay's record again every block
  anyway, so only its rate changes. The FILTER envelope falls to SUS as before.
- After the burst stock's records pass untouched.

The AMP side is an entry on the base's amp record hook (`ev_amp_record`, order 30). The FILTER side
is one site at the end of each voice's turn in stock's filter routine (0x4010d40c, 6 bytes).

## Changes to stock flows

- Holding AMP or FLTR and pressing a knob no longer shows that knob's parameter: the press steps
  PUNCH. A knob pressed with neither key held is stock's.
- A sound with PUNCH on is quieter after its first milliseconds than the same sound with it off;
  raise VOL to taste.

## Compatibility and limitations

Needs Modwerk's Rytm base with `ev_amp_record` and `ev_sound_applied` (the send-bus and voices
variants). Not tested with Improved AMP, Improved FLTR or Env Reset Amp.

- PUNCH cannot be locked on a step.
- With HLD long and DEC short, the fall reaches the knee and waits there for the hold to end.
- With ATK above 0 the burst starts when a full attack would end; an attack from a level above
  silence ends sooner, and the burst waits.
- The setting sits in the last four bits of the base's sound storage without being declared as a
  field, so the set keeps the storage layout of the builds without this module and kits move
  both ways. A build without the module carries the setting along and ignores it. A set whose
  modules fill all 56 sound bits would collide with it.
- On the LEVELS page (the LEVELS base) knob F's press is the base's: AMP held with knob F does not
  step PUNCH there. The other knobs do.

## Tests and measurements

See [TESTING.md](TESTING.md).

## Authorship and licences

bgeorge77, with Claude. GPL-3.0-or-later ([LICENSE](LICENSE)). The source names firmware addresses
only; no Elektron firmware is included.
