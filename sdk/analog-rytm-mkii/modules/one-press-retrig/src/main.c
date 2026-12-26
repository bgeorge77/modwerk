// SPDX-License-Identifier: GPL-3.0-or-later
// One-Press Retrig for the Analog Rytm MKII, OS 1.74: hold a trig in GRID RECORDING and
// press UP once, and its RETRIG window opens with retrig already on.
//
// Stock's first UP only opens the window; the second one, now the window's own, switches
// retrig on. This does both on the first. Every held trig is switched on, as by the
// window. DOWN and RTRG open the window as before, and once it is open every key is
// stock's: with retrig on, UP and DOWN step RATE.
// Runs in the UI task. Nothing is added to what is saved.

#define RETRIG 2                    // the step's flag word: retrig on
#define KEY_UP 0x42
#define HELD_HIGH 344               // the editor's held steps, 32-63
#define HELD_LOW 348                // 0-31

#define KEY_ID ((int (*)(void *event))0x40071efc)
#define PRESSED_ONCE ((unsigned char (*)(void *event))0x40071fa0)
#define FUNC_FLAG ((unsigned char (*)(void *event))0x40071f90)
#define STEPS ((int (*)(void *track))0x400c0524)
#define SET_FLAGS ((void (*)(void *track, int step, int flags, int on))0x400c2482)
#define KIT_AND_PATTERN ((unsigned (*)(void))0x4017fa0a)
#define ACTIVE_TRACK ((unsigned (*)(unsigned))0x400af0e2)

// Over stock's test, on the way to opening a held trig's RETRIG window, for a window that
// is up already. a2 is the view (its editor at +108), d2 the key event.
__asm__(
    ".globl one_press_gate\n"
    "one_press_gate:\n"
    "    move.l %sp@(4),%sp@-\n"
    "    jsr 0x40078662\n"
    "    addq.l #4,%sp\n"
    "    tst.b %d0\n"
    "    bne.s 1f\n"
    "    move.l %d2,%sp@-\n"
    "    move.l %a2@(108),%sp@-\n"
    "    jsr one_press_on\n"
    "    addq.l #8,%sp\n"
    "    clr.l %d0\n"
    "1:  rts\n");

void one_press_on(const unsigned char *editor, void *event)
{
    unsigned low = *(const unsigned *)(editor + HELD_LOW);
    unsigned high = *(const unsigned *)(editor + HELD_HIGH);
    void *track;
    int step, steps;

    if (KEY_ID(event) != KEY_UP || !PRESSED_ONCE(event) || FUNC_FLAG(event))
        return;
    track = (void *)ACTIVE_TRACK(KIT_AND_PATTERN());
    if (!track)
        return;
    steps = STEPS(track);
    for (step = 0; step < steps && step < 64; step++)
        if ((step < 32 ? low >> step : high >> (step - 32)) & 1)
            SET_FLAGS(track, step, RETRIG, 1);
}
