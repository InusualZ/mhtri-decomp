/* Pl/pl_motion.h - the declarations `Pl/pl_motion.cpp` owns that other units call (docs/plan.md 6.5 rule 2); the
 * root-work record `_PL_ROOT` stays in `Pl/fn_80288CEC.h`. */
#ifndef MHTRI_PL_PL_MOTION_H
#define MHTRI_PL_PL_MOTION_H

#include "types.h"

struct _PLW;

#ifdef __cplusplus
extern "C" {
#endif

/* One row of a class-7 handler's motion-row table (`pl_act_class7_handler_04_rows` and its siblings): a plain
 * motion with its two set-up values, then the motion the step table drives with its two values and the attack
 * entry it arms.  size: 0xE (the handlers index the table with `mulli r6,r31,14`; every field is 2-byte
 * aligned). */
typedef struct PlMotionRow {
    /* +0x0 */ u16 motion;       /* 0xFFFF: no plain motion, the row goes straight to its step half */
    /* +0x2 */ s16 motion_a;
    /* +0x4 */ s16 motion_b;
    /* +0x6 */ u16 step_motion;
    /* +0x8 */ s16 step_motion_a;
    /* +0xA */ s16 step_motion_b;
    /* +0xC */ s16 attack;       /* the attack value `pl_act_attack_set` arms (0: none) */
} PlMotionRow;

/* 0x80288B98 (0x94): builds the actor's own attack entry from a signed attack value; `kind` picks the flag pair. */
void pl_act_attack_set(struct _PLW* self, s16 value, u8 kind);
/* 0x80288C2C (0xC0): applies one motion row: its plain motion, or (`mode` 1, or a row without one) its step motion
 * with `step_table` and its attack entry; `mode` 0 on the step half also advances the act step byte (+0x05). */
void pl_act_motion_row_apply(struct _PLW* self, u8 mode, const PlMotionRow* row, u32 step_table);

/* The class-7 attack entry's hit parameter block (0x805CBBE0), hit table and `.sdata` id list. */
extern u32 pl_class7_hit_params[];
extern u8 pl_class7_hit_table[];
extern u32* pl_class7_hit_ids[2];

/* 0x8028E4F0 - the root work's `+0x22D9` sub-state flag (`quest_move_sub_state_4_set` raises it), or 0 when there
 * is no root work (GUESS name). */
u8 quest_move_sub_flag_get(void);

u32 pl_net_move_handover(void);
void pl_act_class7_dispatch(struct _PLW* self);
struct _PL_ROOT;
struct TaskSlot;
/* The scene driver: the root work inits, the three game-mode tasks `mh3_pad.cpp` hands `Tsk_Change`, and the
 * per-mode steps they dispatch on the root work's mode. */
void quest_scene_work_init(struct TaskSlot* task, u8 kind);
void vs_scene_work_init(struct TaskSlot* task);
void scene_se_handles_release(struct _PL_ROOT* root);
void net_player_drop_step(struct _PL_ROOT* root, u8 player);
void quest_game_task(struct TaskSlot* task);
void quest_scene_boot(struct _PL_ROOT* root);
void quest_scene_res_load(struct _PL_ROOT* root, u8 kind);
void vs_scene_res_load(struct _PL_ROOT* root);
void quest_scene_load(struct _PL_ROOT* root);
void scene_actors_move(struct _PL_ROOT* root);
void scene_hud_update(void);
void quest_scene_main(struct _PL_ROOT* root);
void scene_area_change_step(u8 kind);
void net_error_dialog_draw(void);
void quest_scene_end(struct _PL_ROOT* root);
void field_game_task(struct TaskSlot* task);
void field_scene_boot(struct _PL_ROOT* root);
void field_scene_load(struct _PL_ROOT* root);
void field_scene_main(struct _PL_ROOT* root);
void field_scene_end(struct _PL_ROOT* root);
void scene_exit_point_ck(struct _PL_ROOT* root);
void vs_game_task(struct TaskSlot* task);
void vs_scene_boot(struct _PL_ROOT* root);
void vs_scene_load(struct _PL_ROOT* root);
void vs_scene_main(struct _PL_ROOT* root);
void vs_scene_end(struct _PL_ROOT* root);
/* 0x8028F24C - the stage map kind of the root work's map (0 when there is no root work). */
u8 pl_map_kind_get(void);
/* 0x8028F288 - the monster level of the current quest. */
u8 quest_em_level_get(void);
/* 0x805CD6BC / 0x805CD8B8: the attack-range step tables for weapon kind 7 (default, and kind_0x09 == 3) */
extern u32 pl_steps_kind7[];
extern u32 pl_steps_kind7_slot3[];
#ifdef __cplusplus
}
#endif

#endif /* MHTRI_PL_PL_MOTION_H */
