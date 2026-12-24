| One-Step Retrigs for the Analog Rytm MKII, OS 1.74.
|
| Stock's routine at 0x400c0b18 resets a step's velocity, retrig and other per-step
| values whenever a trig is placed or removed. It is the only place that decides what
| retrig settings a new trig carries. build.json changes two of its constants:
|
|   0x400c0b76  pea 46  ->  pea 14      LEN   1/4  -> 1/16
|   0x400c0b82  pea 9   ->  pea 12      RATE  1/16 -> 1/32
|
| There is no code here: the package format wants a source file.
        .text
