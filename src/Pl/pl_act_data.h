/*
 * Pl/pl_act_data.h - the `.sdata2` constant run 0x80799F98..0x80799FDC (17 named words) of `Pl/pl_act_step.cpp`'s
 *   pool, declared, never defined (playbook 29): 0x80799F98..0x80799FBC is loaded by the act state-machine band,
 *   0x80799FC0..0x80799FD8 by the per-frame control cluster, 0x80799F98 by both.
 * The file name is a GUESS from its readers' role.  The values are read from the target's `.sdata2` and the names
 *   follow `Pl/pl_frame_data.h`'s scheme (`pl_frame_window_<n>` for an integral frame window, `pl_float_<value>`
 *   otherwise); each comment's role is the load site that identifies it.
 */
#ifndef MHTRI_PL_ACT_DATA_H
#define MHTRI_PL_ACT_DATA_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const f32 pl_float_neg250;	/* 0x80799F98: -250 - floor of the `_PLW`+0x6C decay
                                         * (`pl_act_swept_away`, `fn_8025FA00`) */
extern const f32 pl_float_neg2000;	/* 0x80799F9C: -2000 - stored into `_PLW`+0x80 by `pl_act_drop_out` */

extern const f32 pl_frame_window_164;	/* 0x80799FA0: 164 - `Pl_frame_check` window (`pl_act_carted`) */
extern const f32 pl_frame_window_68;	/* 0x80799FA4: 68 - `Pl_frame_check` window (`pl_act_stretch`) */
extern const f32 pl_frame_window_168;	/* 0x80799FA8: 168 - `Pl_frame_check` window (`pl_act_stretch`) */
extern const f32 pl_frame_window_150;	/* 0x80799FAC: 150 - `Pl_frame_check` window (`pl_act_meditate`) */
extern const f32 pl_frame_window_114;	/* 0x80799FB0: 114 - `Pl_frame_check` window (`pl_act_carry_drop`,
                                         * `pl_act_carry_hand_over`) */
extern const f32 pl_float_neg70;	/* 0x80799FB4: -70 - compared against `_PLW`+0x110 (`fn_8025E448`) */
extern const f32 pl_float_240;	/* 0x80799FB8: 240 - added to `pl_frame_window_60` for the
                                 * `pl_ground_probe_ahead` offset (`fn_8025E448`) */
extern const f32 pl_float_10000;	/* 0x80799FBC: 10000 - range test on `vec3_dist_sq`'s distance
                                     * (`pl_camera_near_head_ck`) */

extern const f32 pl_float_0_3;	/* 0x80799FC0: 0.3 - blend factor of the `vec3_move_damp` call (`fn_8025F088`) */
extern const f32 pl_float_110;	/* 0x80799FC4: 110 - added to `_PLW`+0x60 before the +0x4C compare
                                 * (`fn_8025F088`) */
extern const f32 pl_float_0_6;	/* 0x80799FC8: 0.6 - second `vec3_move_damp` blend factor (`fn_8025F088`) */
extern const f32 pl_float_0_01;	/* 0x80799FCC: 0.01 - scale on the u32->f32 conversion product
                                 * (`pl_act_turn_toward_target`) */
extern const f32 pl_float_2250000;	/* 0x80799FD0: 2250000 - initial nearest-distance sentinel
                                     * (`fn_802607C4`) */
extern const f32 pl_float_1000;	/* 0x80799FD4: 1000 - second argument of the `ai_npc_player_near_ck` call
                                 * (`pl_item_use_act_pick`) */
extern const f32 pl_float_300;	/* 0x80799FD8: 300 - distance test on `vec3_distance`'s result
                                 * (`fn_80262688`) */

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_PL_ACT_DATA_H */
