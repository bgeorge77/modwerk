// SPDX-License-Identifier: GPL-3.0-or-later
// Stock state on Analog Rytm MKII OS 1.74 that Rec Trigs reads and writes. All of it was read from the
// running OS in rytm-emu; see README.md, "How it works".

// The recorder.
#define REC_STATE (*(volatile int32_t *)0x419f0330)   // IDLE.. below
#define REC_FRAMES (*(volatile int32_t *)0x419f0320)  // frames written so far
#define REC_LIMIT (*(volatile int32_t *)0x419f031c)   // where stock stops and normalizes, 0 for the buffer's end
#define REC_SOURCE (*(volatile int32_t *)0x413189bf)  // the SAMPLING page's SRC setting, part of the project
#define REC_HIGH 0x42c62190u                          // the take: 16-bit samples ...
#define REC_LOW 0x42adf610u                           // ... and their low bytes
#define REC_MIX ((const volatile int32_t *)0x80007f80) // the block to record, 32 samples, mixed from the source by stock
#define REC_MAX 1584000                               // 33 s at 48 kHz
#define REC_FINISH ((void (*)(void))0x4013f61c)        // the take is over: normalize it, then DONE
#define SOURCES 15
#define SOURCE_NAMES ((const char *const *)0x40291150)
enum { IDLE, ARMED, RECORDING, NORMALIZING, DONE };

// The sample table the voices read: one entry a project sample slot.
struct sample {
    uint32_t data;
    uint16_t rate, pad;
    int32_t frames;
    uint32_t ratio;
};
#define SAMPLES ((volatile struct sample *)0x41329e70)
#define EMPTY_DATA 0x4132a6a0u                        // an empty slot: 248 frames of silence
#define EMPTY_FRAMES 248
#define RATE 48000
#define RATIO_ONE 0x40000000u

#define TRACKS 12
#define TEMPO (*(volatile int32_t *)0x40287ffc)       // BPM x 120
// The played parameters, 42 words a track: the sound's values after locks and scenes, smoothed (16.16, set outright
// by a trig), and what the LFO adds (8.8). Their sum is stock's effective array (0x8000f7a8), but stock blanks
// some of a silent track's words there (0x40121204) before the recorder runs, SRC's among them.
#define SMOOTHED(track, index) (((volatile int32_t *)0x8000eeec)[(track) * 42 + (index)])
#define MODULATION(track, index) (((volatile int16_t *)0x80005f10)[(track) * 42 + (index)])
#define PAD_LIGHT ((volatile int32_t *)0x419ca178)    // [track] a running mean of the voice's square

// The kits as edited (MIDI Engine, @svindler, reads them the same way).
#define KIT_INDEX_BYTES ((const volatile uint8_t *)0x40766317)
#define LIVE_KITS 0x412558e3u
#define LIVE_KIT_SIZE 2531
#define KIT_TEMPO_FIRST 42
#define SOUND_SIZE 152
#define SOUND_VALUES 20
#define SOUND_MACHINE 104

#define PROJECT_SINGLETON ((uint32_t (*)(void))0x4017fa0a)
#define TRACK_INDEX_OF ((int (*)(uint32_t))0x400b693e)
#define PROJECT_TRACKSEL 48

// The view stack.
#define BRAIN (*(volatile uint32_t *)0x419f28f8)
#define SAMPLER_VIEW 0x40234800u

// The knobs' records in RAM and stock's large text, as the LFO page's DST and MOD use them.
#define KNOB(id) ((volatile uint32_t *)(0x419a4888 + 84 * (id)))
#define LIKE_MODE 70
#define LIKE_SMP 41
#define LARGE_FONT ((uint32_t (*)(uint32_t))0x40071be8)
#define LARGE_TEXT ((void (*)(void *, uint32_t, int32_t, int32_t, int32_t, int32_t, const char *, const char *, ...))0x4007154c)
