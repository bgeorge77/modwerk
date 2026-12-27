// SPDX-License-Identifier: GPL-3.0-or-later
// The pattern's playing speed (speed.c) and what both files share.
#ifndef ROLL_REPEAT_SPEED_H
#define ROLL_REPEAT_SPEED_H

#define PULSE 900000                // stock's clock counts this much a pulse
#define SPEED_OWN 4                 // a speed is in quarters: 4 is the pattern's own

#define U8(at) (*(volatile unsigned char *)(at))
#define S8(at) (*(volatile signed char *)(at))
#define S16(at) (*(volatile short *)(at))
#define U16(at) (*(volatile unsigned short *)(at))
#define U32(at) (*(volatile unsigned *)(at))

extern volatile int speed_wanted;   // by the keys
extern int speed_now;               // what the sequencer plays at
extern volatile int speed_beat;     // whole pulses of the BPM since PLAY, the one being done included
extern int speed_tempo;             // TEMPO_AT at that speed: twice this passes in an audio block

// A pulse of the beat begins `now`: 1 once the pattern is where it would be at its own speed.
int roll_repeat_home(unsigned now);
void roll_repeat_began(void);

static inline unsigned mask_interrupts(void)
{
    unsigned short sr;
    __asm__ volatile("move.w %%sr,%0\n\tmove.w #0x2700,%%sr" : "=d"(sr) : : "memory");
    return sr;
}

static inline void restore_interrupts(unsigned sr)
{
    __asm__ volatile("move.w %0,%%sr" : : "d"((unsigned short)sr) : "memory");
}

#endif
