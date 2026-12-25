// SPDX-License-Identifier: GPL-3.0-or-later
// What the two halves of Negative Retrig share: the pattern's data.

typedef unsigned word_t;
typedef unsigned char byte_t;

#define PATTERNS 0x407dd8e3
#define PATTERN_SIZE 85760
#define PATTERN_LENGTH 85684
#define PATTERN_SCALE 85689         // 1: each track has its own length and speed
#define PATTERN_SPEED 85690
#define TRACK_SIZE 917
#define VOICES 12                   // the FX track is the 13th: no notes there
#define TRACK_SOUNDS 707            // SYN and SMP of trigs that don't say
#define TRACK_LENGTH 709
#define TRACK_SPEED 711
#define TRACK_EUCLID 714
#define TRACK_EUCLID_STEPS 721
#define TRACK_ORDER_COUNT 852       // a playing order other than 1, 2, 3
#define TRACK_ORDER 853
#define STEP_LEN 384                // per step: retrig LEN, RATE, VEL
#define STEP_RATE 448
#define STEP_VEL 512
#define RETRIG 2                    // a step's flags: retrig on

#define NEGATIVE 15                 // added to RATE. 1/1 and 1/2 have no negative
#define NEGATIVE_FIRST 17
#define NEGATIVE_LAST 31
#define LONGEST 78                  // LEN 1/1

static inline int is_negative(int rate)
{
    return rate >= NEGATIVE_FIRST && rate <= NEGATIVE_LAST;
}
