// SPDX-License-Identifier: GPL-3.0-or-later
// Fill Rec for the Analog Rytm MKII: a trig recorded in LIVE RECORDING while a
// fill is on gets the FILL condition, so it plays in fills only.
//
// Stock's live recorder puts the trig on its step with one call, and this mod
// stands in for that call. A step that already had a trig that plays keeps its
// condition: jamming a fill over the beat must not take the beat's own trigs
// out of the pattern. So does any trig or lock trig with a condition of its
// own. A lock trig without one makes no sound, so a hit on it is new.
//
// With EUC on, the grid's trigs do not play and a step's condition belongs to
// the Euclidean pulse of that number, so a FILL there would take the track's own
// pulses out of the pattern. Those tracks record as on stock.
//
// A fill is FILL held, latched with FUNC + FILL FILL, or the one-loop fill of
// FUNC + FILL. Stock builds a step ahead, so it turns the one-loop fill on and
// off while the last step of the loop before still plays. A hit on that step
// goes by the state its own loop had, which the mod keeps when a loop starts.
//
// In GRID RECORDING, a TRIG tapped with FILL held down places a FILL trig, and
// turns a trig already there into one. Tapped again, a FILL trig comes off, as
// any trig does on stock. With EUC on it stays, as on stock. A latched fill leaves
// the grid to stock.
//
// The recorder runs in the UI task, once a note. The second site runs with the
// sequencer, once a track a loop, and only copies three values. Nothing is saved.

#include "ar2-1.74.h"

#define COND_FILL 22
#define COND_NONE 0xff
#define TRIG 1                      // step word: a trig or a lock trig
#define TRACKS 13

typedef void (*place_trig_t)(void *track, int step, int on);
typedef unsigned (*step_flag_t)(void *track, int step, int mask);
typedef unsigned (*step_test_t)(void *track, int step);
typedef void (*set_step_cond_t)(void *track, int step, int condition);
typedef unsigned (*is_key_held_t)(int key);
typedef unsigned (*euclid_mode_t)(void *track);
#define PLACE_TRIG ((place_trig_t)PLACE_TRIG_AT)
#define STEP_FLAG ((step_flag_t)STEP_FLAG_AT)
#define HAS_TRIG ((step_test_t)HAS_TRIG_AT)
#define STEP_COND ((step_test_t)STEP_COND_AT)
#define SET_STEP_COND ((set_step_cond_t)SET_STEP_COND_AT)
#define EUCLID_MODE ((euclid_mode_t)EUCLID_MODE_AT)
#define IS_KEY_HELD ((is_key_held_t)IS_KEY_HELD_AT)

#define FILL_KEY (*(volatile unsigned char *)FILL_KEY_AT)
#define FILL_LOOP ((volatile unsigned char *)FILL_LOOP_AT)
#define LOOPS ((volatile unsigned *)LOOPS_AT)
#define PLAYED_STEP ((volatile unsigned char *)PLAYED_STEP_AT)

// As each track's loop began: the fill state it left, its last step, its count.
volatile unsigned char fill_rec_left[TRACKS], fill_rec_last[TRACKS];
volatile unsigned fill_rec_loop[TRACKS];

#define TEXT(x) #x
#define ADDRESS(x) TEXT(x)
__asm__(
    // Stock's call has (track, step, 1) on the stack, and the recorder keeps the
    // track's index in d4.
    ".globl fill_rec_place\n"
    "fill_rec_place:\n"
    "    move.l %d4,%sp@-\n"
    "    move.l %sp@(12),%sp@-\n"   // step
    "    move.l %sp@(12),%sp@-\n"   // track
    "    jsr fill_rec_trig\n"
    "    lea %sp@(12),%sp\n"
    "    rts\n"
    // Stock's grid places a trig with the same (track, step, 1).
    ".globl fill_rec_grid_place\n"
    "fill_rec_grid_place:\n"
    "    jmp fill_rec_grid_new\n"
    // With EUC on, stock asks (track d5, pulse d4) if the pulse has a trig, and
    // leaves one that has. It drops the two arguments itself.
    ".globl fill_rec_grid_euclid\n"
    "fill_rec_grid_euclid:\n"
    "    move.l %sp@+,%a1\n"
    "    move.l %d4,%sp@-\n"
    "    move.l %d5,%sp@-\n"
    "    move.l %a1,%sp@-\n"
    "    jmp fill_rec_grid_pulse\n"
    // A TRIG press on a step that has a trig, or a lock trig. Stock pushes what
    // the key's release will do (1 takes the trig off, 2 makes the lock trig a
    // trig, 0 nothing), the step, d4, and its view, and calls a3. d5 is the track.
    // The trig's site is that call, not the push of 1: stock's FUNC + TRIG code
    // pushes its own value and jumps to just after that push.
    ".globl fill_rec_grid_trig\n"
    "fill_rec_grid_trig:\n"
    "    move.l %sp@(8),%sp@-\n"
    "    move.l %d4,%sp@-\n"
    "    move.l %d5,%sp@-\n"
    "    jsr fill_rec_grid_old\n"
    "    lea %sp@(12),%sp\n"
    "    move.l %d0,%sp@(8)\n"
    "    move.l %a2@(108),%sp@\n"   // over the return address: stock's third argument
    "    jsr %a3@\n"
    "    jmp " ADDRESS(GRID_TRIG_REST_AT) "\n"
    ".globl fill_rec_grid_lock\n"
    "fill_rec_grid_lock:\n"
    "    pea 2\n"
    "    move.l %d4,%sp@-\n"
    "    move.l %d5,%sp@-\n"
    "    jsr fill_rec_grid_old\n"
    "    lea %sp@(12),%sp\n"
    "    move.l %sp@+,%a0\n"
    "    move.l %d0,%sp@-\n"
    "    move.l %d4,%sp@-\n"
    "    jmp %a0@\n"
    // Over the first 8 bytes of stock's (track index) routine that starts a
    // track's next loop. d0, d1, a0 and a1 are stock's scratch there.
    ".globl fill_rec_next_loop\n"
    "fill_rec_next_loop:\n"
    "    move.l %sp@(4),%d0\n"
    "    lea " ADDRESS(FILL_LOOP_AT) ",%a0\n"
    "    lea fill_rec_left,%a1\n"
    "    move.b %a0@(0,%d0:l),%d1\n"
    "    move.b %d1,%a1@(0,%d0:l)\n"
    "    lea " ADDRESS(PLAYED_STEP_AT) ",%a0\n"
    "    lea fill_rec_last,%a1\n"
    "    move.b %a0@(0,%d0:l),%d1\n"
    "    move.b %d1,%a1@(0,%d0:l)\n"
    "    lea " ADDRESS(LOOPS_AT) ",%a0\n"
    "    move.l %a0@(0,%d0:l:4),%d1\n"
    "    addq.l #1,%d1\n"
    "    lea fill_rec_loop,%a1\n"
    "    move.l %d1,%a1@(0,%d0:l:4)\n"
    "    clr.b %d1\n"
    "    move.l %a2,%sp@-\n"
    "    move.l %sp@(8),%d0\n"
    "    jmp " ADDRESS(NEXT_LOOP_REST_AT) "\n");

// The fill state of the loop the step belongs to. Stock counts loops from 0 at
// PLAY, so a count of 0 has no loop before it.
static int fill_on(int index, int step)
{
    unsigned loop;
    int on;

    if (FILL_KEY)
        return 1;
    do {                            // again if a loop started while reading
        loop = LOOPS[index];
        on = FILL_LOOP[index];
        if (step == fill_rec_last[index] && step == PLAYED_STEP[index]
            && loop && loop == fill_rec_loop[index])
            on = fill_rec_left[index];
    } while (loop != LOOPS[index]);
    return on;
}

// A hit on the step would add a trig, not play over one.
static int is_new(void *track, int step)
{
    if (!(STEP_FLAG(track, step, TRIG) & 0xff))
        return 1;
    return !(HAS_TRIG(track, step) & 0xff) && (STEP_COND(track, step) & 0xff) == COND_NONE;
}

void fill_rec_trig(void *track, int step, int index)
{
    int fill = fill_on(index, step) && !(EUCLID_MODE(track) & 0xff) && is_new(track, step);

    PLACE_TRIG(track, step, 1);
    if (fill && (STEP_FLAG(track, step, TRIG) & 0xff)) // stock places none past the track's length
        SET_STEP_COND(track, step, COND_FILL);
}

// FUNC + TRIG is stock's own: it makes lock trigs.
static int fill_held(void)
{
    return IS_KEY_HELD(KEY_FILL) && !IS_KEY_HELD(KEY_FUNC);
}

void fill_rec_grid_new(void *track, int step)
{
    PLACE_TRIG(track, step, 1);
    if (fill_held() && (STEP_FLAG(track, step, TRIG) & 0xff))
        SET_STEP_COND(track, step, COND_FILL);
}

// Stock's answer, with the condition set on a pulse whose trig it leaves alone.
unsigned fill_rec_grid_pulse(void *track, int step)
{
    if (fill_held() && (STEP_FLAG(track, step, TRIG) & 0xff))
        SET_STEP_COND(track, step, COND_FILL);
    return HAS_TRIG(track, step);
}

// What the key's release does, given what stock would have it do.
int fill_rec_grid_old(void *track, int step, int release)
{
    if (!fill_held() || (STEP_COND(track, step) & 0xff) == COND_FILL)
        return release;
    SET_STEP_COND(track, step, COND_FILL);
    return release == 2 ? release : 0;
}
