/*
 * mh3_pad/task.h - `TaskSlot`, the task table entry `src/mh3_pad.cpp` owns.  Split out of `mh3_pad.h`
 * (like `vec3.h` and `control.h`) so the unit itself can include it: the owner header's other declarations
 * still disagree with the unit's own definitions.
 */
#ifndef MHTRI_MH3_PAD_TASK_H
#define MHTRI_MH3_PAD_TASK_H

#include "types.h"

/* The 0x20-byte task slot table at `task_slot_table` (`Tsk_Change`/`tsk_start`/`tsk_get` index it by
 * `slot << 5`, `task_slot_table_run` walks all 16).  `func` is the task body, called with its own slot; the
 * bytes after it are the body's private state (`quest/arenatask.cpp`'s `arena_task` keeps its step,
 * countdown and a flag there).  size: 0x20 */
typedef struct TaskSlot {
    /* +0x00 */ s16 state;
    /* +0x02 */ s16 timer;
    /* +0x04 */ void (*func)(struct TaskSlot*);
    /* +0x08 */ u8 step_0x08;         /* the task body's own step byte */
    /* +0x09 */ u8 sub_0x09;          /* the game-mode flow's sub-state (`game_mode_flow_task`) */
    /* +0x0A */ u8 step_0x0A;         /* the sub-state's own step */
    /* +0x0B */ u8 sub_step_0x0B;     /* the step's own sub-step */
    /* +0x0C */ s16 wait_0x0C;        /* the body's frame countdown */
    /* +0x0E */ union {
        s16 page_0x0E;                /* the strap screen's page (`strap_task` flips it every 150 frames) */
        s16 timer_0x0E;               /* the lobby task's fade-out countdown */
    };
    /* +0x10 */ s16 clear_0x10;       /* cleared by `strap_task` when the strap screen starts */
    /* +0x12 */ u8 pad_0x12[0x02];
    /* +0x14 */ u8 flag_0x14;         /* cleared when the arena task leaves its first step */
    /* +0x15 */ u8 exit_sel_0x15;     /* the lobby exit the player took (bit 0 of its index) */
    /* +0x16 */ u8 exit_state_0x16;   /* cleared with the exit choice (GUESS name) */
    /* +0x17 */ u8 exit_wait_0x17;    /* cleared with the exit choice (GUESS name) */
    /* +0x18 */ u8 pad_0x18[0x08];
} TaskSlot; /* size: 0x20 */

#endif /* MHTRI_MH3_PAD_TASK_H */
