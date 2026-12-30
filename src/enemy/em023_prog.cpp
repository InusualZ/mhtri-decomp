/*
 * enemy/em023_prog.cpp - enemy 023's program: the `em023_prog_tbl` entry points (work clear, init, frame update,
 *   action dispatch, motion/event hooks, TEV colour, state query, action select and re-arm), the move actions and
 *   their turn sequences, the route walk, the demo steps and their key tables; MWCC's `__sinit_\em023_prog_cpp`
 *   builds the `.bss` sound-offset records `em023_se_ofs_a`/`_b`.
 * RANGE. .text 0x802FBE44-0x802FF234 (58 functions, the `__sinit` included); extab 0x80015754-0x800158B4, extabindex
 *   0x80034164-0x80034374, .ctors 0x8056F394-0x8056F398, .rodata 0x805707C0-0x80570840 (the two turn sequences),
 *   .data 0x805D9040-0x805DABA8 (`em023_prog_tbl` first), .bss 0x806BE0D8-0x806BE108, .sdata 0x80792A18-0x80792A38,
 *   .sdata2 0x8079AC48-0x8079AD88.  Seams (from the former `lobby/fn_802FA9A0.cpp` band): the TU ends with its
 *   `__sinit` (0x802FF180, unwind entry 0x80034368), as every `enemy/emNNN_prog.cpp` does; `.data` opens with
 *   `em023_prog_tbl`, which `enemy/enemy_control.cpp` lists; its `.sdata2` run starts at 0x8079AC48 after
 *   `ef/eft038.cpp`'s and ends with the `__sinit`'s 0x8079AD80 before `lobby/lb_barter.cpp`'s; 57 of its functions are
 *   force-active in retail's `.comment` like the other enemy programs'.
 * FLAGS. The lobby library's `cflags_lobby` (Wii/1.3) and the file-scope `#pragma peephole off` the band carried, the
 *   source moved byte-identically.  em023_stage_actor_busy_ck takes a scoped `#pragma optimization_level 4`.
 * NAMES. The file name follows `em023_prog_tbl` (`enemy/em015_prog.cpp`'s scheme).  GUESS: em023_* (slot names after
 *   `Em015ProgTbl`'s scheme, the action groups by motion and purpose); the data rows em023_turn_seq_a/b,
 *   em023_se_seq_*, em023_se_alt_seq_*, em023_route_*, em023_demo5_keys_a..f, em023_se_ofs_a/b.
 * RESIDUALS. Every function matches.  Flip blocker: `.rodata`/`.data`/`.sdata` are reached through `extern`
 *   declarations (not emitted), `em023_prog_tbl` among them, which `enemy/enemy_control.o` references and through which
 *   the 57 functions retail's `.comment` marks force-active stay reachable; the claim (0x1B68 B of `.data`, the
 *   sound records' unnamed sub-records and `.sdata` words) is the next step.
 * SHAPES. A one-value test retail compares signed (`cmpwi`) is a one-case `switch`, the degree-to-angle macro converts
 *   through `s32`, the turn-away heading is adjusted in place (`+=`/`-=`), the 3-argument `eft_slot_marks_set_sync`
 *   call and the float argument of `em_ground_ck` go through casts of the owner's declarations.
 */
#include "types.h"
#include "lobby/fn_802FA9A0.h"
#include "enemy/em023_prog_tbl.h"
#include "userdata_util.h"
#include "ef/fn_800CDB2C.h"
#include "ef/eft_res.h"
#include "enemy/fn_8012EC74.h"
#include "Runtime.PPCEABI.H/memset.h"
#include "MSL_C/printf.h"
#include "lobby/LbStr.h"
#include "menu/menu_message.h"
#include "ef/eft052.h"
#include "enemy/em020_ai.h"
#include "stage/stg_w.h"
#include "mh3_pad/lb_param_w.h"
#include "lobby/lb_ship_open.h"
#include "ef/eft038.h"
#include "lobby/lb_npc_appear_ck.h"
#include "lobby/lb_entry_changed_clr.h"
#include "lobby/lb_npc_dress_refresh_all.h"
#include "lobby/lb_world_submode_get.h"
#include "lobby/fn_801E7530.h"
#include "userdata_online_first_set.h"
#include "pl.h"
#include "ef.h"
#include "enemy/ENEMY_WORK.h"
#include "mh3_pad.h"
#include "nw4r/math.h"
#include "camera/camera.h"
#include "camera/camera_angle_x_get.h"
#include "stage/get_now_mapno.h"
#include "Pl/pl_hit_sphere.h"
#include "sound/mhchar_mat_alpha_set.h"
#include "ef/get_move_work_adrs.h"
#include "ef/get_move_work_max.h" /* get_move_work_max (rule 2) */
#include "ef/effect.h"
#include "ef/ef_effect.h"
#include "ef/push_eft_effect_heap_num.h"
#include "ef/res_eft_create_ex.h"
#include "stage/stage_torch_unlit_ck.h"
#include "stage/stage_area_objects_refresh.h"
#include "sound/se_torch_slot_req.h"
#include "sound/fn_800D7F54.h"
#include "light/light.h"
#include "light/light_point_scale_set.h"
#include "lobby/lb_server_sel_trans.h"
#include "enemy/em_common.h"
#include "enemy/fn_8012BDF4.h"
#include "unsplit/enemy.h"
#include "enemy/enemy_control.h"
#include "enemy/ENEMY_DATA.h"
#include "enemy/em_se_record.h"
#include "enemy/em_act_arm_unless_down.h"
#include "enemy/em_angle_approach.h"
#include "enemy/em_hit_arm_set.h"
#include "enemy/em_hit_by_set.h"
#include "enemy/em_hit_window_set_default.h"
#include "enemy/em_mot_end_ck.h"
#include "enemy/em_mot_speed_set.h"
#include "enemy/em_motion_kind_set.h"
#include "enemy/em_move_target_set.h"
#include "enemy/em_se_tbl_play.h"
#include "enemy/em_se_tbl_play_alt.h"
#include "enemy/em_turn_seq_start.h"
#include "enemy/em_turn_seq_step.h"
#include "enemy/fn_8011D448.h"
#include "enemy/em015_act13_early_ck.h"
#include "enemy/em018_act13_early_ck.h"
#include "ef/eft_slot.h"
#include "ef/eft_slot_shape_hit_ck.h"
#include "lobby/fn_8030121C.h"
#include "lobby/lb_talk_page_open.h"
#include "lobby/lb_panel_close.h"
#include "lobby/lb_cmd_pressed_ck.h"
#include "lobby/weight_table_index_u8.h"
#include "lobby/lb_kujira_gift_items.h"
#include "ef/system_core.h"
#include "ef/eft052_item_get_open.h"
#include "userdata_item.h"

#pragma peephole off

extern "C" {

/* ---------------------------------------------------------------------------------------------------------------
 * em023: the program `em023_prog_tbl` runs.
 * ------------------------------------------------------------------------------------------------------------- */

/* The two turn sequences the em023 move actions run (`em_turn_seq_start`/`em_turn_seq_step`): four 16-byte steps. */
extern const u32 em023_turn_seq_a[16];
extern const u32 em023_turn_seq_b[16];

/* The per-sub-state sound programs of actions 10 and 11 (`em_se_tbl_play` / `em_se_tbl_play_alt`). */
extern EmSeEntry em023_se_seq_0a[];
extern EmSeEntry em023_se_seq_30[];
extern EmSeEntry em023_se_seq_31[];
extern EmSeEntry em023_se_seq_89[];
extern EmSeEntry em023_se_seq_8a[];
extern EmSeEntry em023_se_seq_8b[];
extern EmSeEntry em023_se_seq_8c[];
extern EmSeEntry em023_se_seq_8f[];
extern EmSeEntry em023_se_seq_a1[];
extern EmSeEntry em023_se_seq_b1[];
extern EmSeEntry em023_se_alt_seq_00[];
extern EmSeEntry em023_se_alt_seq_3b[];

/* The route the action-12 walk follows per map kind and area: the move-target ids (0xFF ends a route) and the heading
 * each leg starts with. */
extern u8 em023_route_m1_a07[4];
extern u8 em023_route_m1_a12[4];
extern u8 em023_route_m3_a02[4];
extern u8 em023_route_m3_a08[4];
extern f32 em023_route_ang_m1_a07[4];
extern f32 em023_route_ang_m1_a12[4];
extern f32 em023_route_ang_m3_a02[1];
extern f32 em023_route_ang_m3_a08[1];

} /* extern "C" */

/* A sound-position offset record two of the action-10 sound records point at: the offset and a direction.  An
 * aggregate, so `__sinit` copy-constructs each member from a `VEC3(x, y, z)` temporary.  size: 0x18 */
struct Em023SeOfs {
    /* +0x00 */ nw4r::math::VEC3 ofs;
    /* +0x0C */ nw4r::math::VEC3 dir;
};

extern "C" Em023SeOfs em023_se_ofs_a = {
    nw4r::math::VEC3(0.0f, 6.0f, 0.0f),
    nw4r::math::VEC3(0.0f, 0.0f, 0.0f),
};
extern "C" Em023SeOfs em023_se_ofs_b = {
    nw4r::math::VEC3(0.0f, -3.0f, 0.0f),
    nw4r::math::VEC3(0.0f, 0.0f, 0.0f),
};

extern "C" {

/* The demo-5 key tables `em_demo_key3_apply`/`em_demo_key_apply` interpolate (position keys, rotation keys). */
extern u8 em023_demo5_keys_a[];
extern u8 em023_demo5_keys_b[];
extern u8 em023_demo5_keys_c[];
extern u8 em023_demo5_keys_d[];
extern u8 em023_demo5_keys_e[];
extern u8 em023_demo5_keys_f[];

u32 em023_stage_actor_busy_ck(u32 area);

/* Converts degrees to the 16-bit angle unit. */
#define EM023_DEG2ANG(deg) ((u16)(s32)(0.5f + (65536.0f * (deg)) / 360.0f))

/* Clears the program's five state bytes at +0x328. */
void em023_work_clear(_ENEMY_WORK* self) {
    self->em023_0x328.leg_0x329 = 0;
    self->em023_0x328.flag_0x328 = 0;
    self->em023_0x328.synced_0x32B = 0;
    self->em023_0x328.slot_state_0x32A = 0;
    self->em023_0x328.arrived_0x32C = 0;
}

/* Starts the program: raises status bit 0x80 when the work carries flag 8, and on a fresh start arms the idle
 * action in move mode 2. */
void em023_init(_ENEMY_WORK* self, u8 mode) {
    if (self->field_0x1C8 & 8) {
        em_status_bits_set(self, 0x80);
    }
    if (mode == 0) {
        em_move_mode_set(self, 2);
        em_act_arm_unless_down(self, 0, 4);
    }
}

/* Picks the follow-up of action 0 sub 4: action 5 sub 15 once the enemy has risen to its spawn height and its
 * +0x328 flag is set. */
void em023_motion_next(_ENEMY_WORK* self, u8* action, u8* sub) {
    if (*action == 0) {
        switch (*sub) {
        case 4:
            if (self->pos.y >= -100.0f + self->field_0x210 && self->em023_0x328.flag_0x328 != 0) {
                *action = 5;
                *sub = 15;
            }
            break;
        }
    }
}

/* Reacts to the program events: clears the sync flag, latches the +0x328 flag, and on event 11 sub 59 places the demo
 * camera for the two stage maps the enemy appears in. */
void em023_event_notify(_ENEMY_WORK* self, u8 kind, u8 sub) {
    switch (kind) {
    case 7:
        if (sub == 0 && self->em023_0x328.synced_0x32B == 1) {
            self->em023_0x328.synced_0x32B = 0;
        }
        break;
    case 5:
        switch (sub) {
        case 14:
            self->em023_0x328.flag_0x328 = 0;
            break;
        case 19:
            self->em023_0x328.flag_0x328 = 1;
            break;
        }
        break;
    case 13:
        if (sub == 0) {
            self->em023_0x328.synced_0x32B = 0;
            self->em023_0x328.slot_state_0x32A = 0;
        }
        break;
    case 11:
        self->em023_0x328.timer_0x332 = 0;
        switch (sub) {
        case 59:
            switch (stage_map_kind_get(self->field_0x1E0)) {
            case 1:
                switch (self->area_no) {
                case 7:
                    em_demo_pos_set(self, 512.0f, -2545.0f, 1284.0f);
                    em_demo_rot_set(self, 0.0f, -12.0f, 0.0f);
                    break;
                }
                break;
            case 3:
                switch (self->area_no) {
                case 8:
                    em_demo_pos_set(self, -368.0f, -193.0f, -1372.0f);
                    em_demo_rot_set(self, 0.0f, 0.0f, 0.0f);
                    break;
                }
                break;
            }
            break;
        }
        break;
    }
}

/* Steps the enemy-data slot state the enemy is bound to: 0 waits for the slot to latch (or syncs the marks and the hit
 * reaction), 1 waits for the enemy to stand in the slot's shape, 2 waits for the slot to clear. */
void em023_slot_state_step(_ENEMY_DATA* data, _ENEMY_WORK* self) {
    switch (self->em023_0x328.slot_state_0x32A) {
    case 0:
        if (self->field_0x833 == 1) {
            ((void (*)(_ENEMY_DATA*, u32, u32))eft_slot_marks_set_sync)(data, 1, self->area_no);
            self->em023_0x328.synced_0x32B = 1;
            break;
        }
        if (data->field_0x0B == 1 && em_die_ck(self) == 0) {
            self->em023_0x328.slot_state_0x32A = 1;
            self->em023_0x328.arrived_0x32C = 0;
            if (data->work_0x18 == self) {
                self->em023_0x328.synced_0x32B = 1;
            }
            if (self->field_0x43B == 0) {
                switch (self->action) {
                case 5:
                    switch (self->state_sub) {
                    case 1:
                    case 3:
                    case 14:
                    case 22:
                        em_hit_by_set(self, ran_suu(0) & 0x1F, 0);
                        break;
                    }
                    break;
                }
            }
        }
        break;
    case 1:
        if (em_die_ck(self) == 0 &&
            eft_slot_shape_hit_ck((EftSlot*)data, data->field_0x36, &self->pos, 0.0f) != 0 && data->field_0x0A != 2) {
            self->em023_0x328.slot_state_0x32A = 2;
        }
        break;
    default:
        if (em_die_ck(self) == 0 && data->field_0x0B == 0) {
            self->em023_0x328.slot_state_0x32A = 0;
            self->em023_0x328.synced_0x32B = 0;
        }
        break;
    }
}

/* Follows the bound enemy-data slot: copies its aim vector and switches the motion kind as the slot's mode changes. */
void em023_slot_update(_ENEMY_DATA* data, _ENEMY_WORK* self) {
    if (em_die_ck(self) == 0) {
        self->aim = data->vec_0x24;
    }
    switch (data->field_0x08) {
    case 2:
        if (em_die_ck(self) == 0 && self->field_0x43B != 3) {
            self->em023_0x328.flag_0x328 = 0;
            self->em023_0x328.arrived_0x32C = 0;
            if (data->work_0x18 == self) {
                em_motion_kind_set(self, 3, 1);
            } else {
                em_motion_kind_set(self, 3, 0);
            }
        }
        em023_slot_state_step(data, self);
        break;
    case 3:
        if (em_die_ck(self) == 0 && self->field_0x43B != 2) {
            self->em023_0x328.slot_state_0x32A = 0;
            self->em023_0x328.synced_0x32B = 0;
            self->em023_0x328.arrived_0x32C = 0;
            em_motion_kind_set(self, 2, 0);
            em_hit_by_set(self, ran_suu(0) & 0x1F, 0);
        }
        break;
    case 0:
        if (em_die_ck(self) == 0 && (self->field_0x43B != 0 || self->field_0x43C != data->field_0x36)) {
            self->em023_0x328.flag_0x328 = 0;
            self->em023_0x328.arrived_0x32C = 0;
            em_motion_kind_set(self, 0, data->field_0x36);
        }
        em023_slot_state_step(data, self);
        break;
    }
}

/* The per-frame update: eases the surface clamp in over 60 frames of action 11, stops a busy enemy when a stage actor
 * of its area is in its action-13 opening, and follows the bound enemy-data slot. */
void em023_frame_update(_ENEMY_WORK* self) {
    _ENEMY_DATA* data;
    f32 clamp;

    if (self->action == 11) {
        if (++self->em023_0x328.timer_0x332 <= 60) {
            clamp = 1.3333334f * self->em023_0x328.timer_0x332;
        } else {
            clamp = 80.0f;
        }
        em_surface_clamp(self, clamp);
    }
    if (em_die_ck(self) == 0 && (self->field_0x1C8 & 8) && em_busy_ck(self) == 1 && em_act_ck(self, 13, 0) == 0 &&
        em023_stage_actor_busy_ck(self->area_no) == 1) {
        em_hit_by_set(self, 0, 1);
        self->em023_0x328.slot_state_0x32A = 0;
        self->em023_0x328.synced_0x32B = 0;
        return;
    }
    data = (_ENEMY_DATA*)enemy_data_find(enemy_data_grp(self->team, self->field_0x00A), self->field_0x46C);
    if (data != NULL) {
        em023_slot_update(data, self);
    }
}

/* Plays motion 1 once. */
void em023_idle_mot1(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 1, 20, 0);
        break;
    case 1:
        if (em_mot_end_ck(self) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Plays motion 1 once, blended in. */
void em023_idle_mot1_blend(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set_blend_ck(self, 1, 10, 0, 3);
        break;
    case 1:
        if (em_mot_end_ck(self) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Action 0's sub-state dispatcher. */
void em023_idle_dispatch(_ENEMY_WORK* self) {
    switch (self->state_sub) {
    case 0:
        em023_idle_mot1(self);
        break;
    case 1:
        em023_idle_mot1(self);
        break;
    case 2:
        em023_idle_mot1(self);
        break;
    case 4:
        em023_idle_mot1_blend(self);
        break;
    }
}

/* Plays motion 1 blended in (move action). */
void em023_move_mot1_blend(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set_blend(self, 1, 10, 0, 1);
        break;
    case 1:
        if (em_mot_end_ck(self) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Runs the first turn sequence; with `follow` set the enemy keeps to its follow height meanwhile. */
void em023_move_turn_seq(_ENEMY_WORK* self, u8 follow) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_turn_seq_start(self, (void*)em023_turn_seq_a, 0, 0, 0);
        break;
    case 1:
        if (em_turn_seq_step(self, (void*)em023_turn_seq_a) == 1) {
            em_action_finish_swim(self);
            break;
        }
        if (follow == 1) {
            if (self->field_0x482 != 0) {
                em_height_follow(self, 5.0f);
            } else {
                em_height_follow(self, 10.0f);
            }
        }
        break;
    }
}

/* Plays motion 4 once. */
void em023_move_mot4(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 4, 10, 0);
        break;
    case 1:
        if (em_mot_end_ck(self) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Walks to the move target on motion 9 (`mode` 1/3 start it at frame 62, 2/3 speed it up by 1.5); in mode 2 it
 * marks arrival once it stands in its slot's shape, or within 400 units of its aim point without a slot. */
void em023_move_approach(_ENEMY_WORK* self, u8 mode) {
    _ENEMY_DATA* data;

    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        if (mode == 0) {
            em_mot_set(self, 9, 10, 0);
        } else if (mode == 1) {
            em_mot_set(self, 9, 0, 62);
        } else if (mode == 2) {
            em_mot_set(self, 9, 10, 0);
            em_mot_speed_set(self, 1.5f);
        } else {
            em_mot_set(self, 9, 0, 62);
            em_mot_speed_set(self, 1.5f);
        }
        em_approach_start(self, 0.0f, 2);
        break;
    case 1:
        if (em_approach_step(self, 0, 0x80) == 1) {
            if (mode == 2 && self->em023_0x328.arrived_0x32C == 0) {
                data = (_ENEMY_DATA*)enemy_data_find(enemy_data_grp(self->team, self->field_0x00A), self->field_0x46C);
                if (data != NULL) {
                    if (eft_slot_shape_hit_ck((EftSlot*)data, data->field_0x36, &self->pos, 0.0f) != 0) {
                        self->em023_0x328.arrived_0x32C = 1;
                    }
                } else if (vec3_dist_sq(&self->pos, &self->aim) <= 160000.0f) {
                    self->em023_0x328.arrived_0x32C = 1;
                }
            }
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Descends on motion 9 while turning to its heading until it touches the ground (then lands on motions 5, 6, 7), or
 * gives up after 600 frames. */
void em023_move_descend(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 9, 10, 0);
        self->timer_0x020 = 0;
        break;
    case 1:
        em_hit_arm_set(self);
        self->field_0x1BC = em_angle_approach(0x2AAB, self->field_0x1BC, 182);
        self->timer_0x020++;
        if (em_ground_ck(self, 560.0f) == 1) {
            em_mot_set(self, 5, 10, 0);
            self->state++;
            break;
        }
        if (self->timer_0x020 >= 600) {
            em_action_finish_swim(self);
        }
        break;
    case 2:
        if (em_mot_end_ck(self) == 1) {
            self->state++;
            em_mot_set(self, 6, 4, 0);
        }
        break;
    case 3:
        if (em_mot_end_ck(self) == 1) {
            self->state++;
            em_mot_set(self, 7, 0, 0);
        }
        break;
    case 4:
        if (em_mot_end_ck(self) == 1) {
            self->state++;
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Plays motion 8 once. */
void em023_move_mot8(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 8, 10, 0);
        break;
    case 1:
        if (em_mot_end_ck(self) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Plays motion 0x68 once. */
void em023_move_mot68(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 0x68, 10, 0);
        break;
    case 1:
        if (em_mot_end_ck(self) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Walks to the move target on motion 9 at speed 1.5. */
void em023_move_approach_fast(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 9, 10, 0);
        em_mot_speed_set(self, 1.5f);
        em_approach_start(self, 0.0f, 2);
        break;
    case 1:
        if (em_approach_step(self, 0, 0x80) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Plays motion 0x0E once. */
void em023_move_mot0e(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 0xE, 10, 0);
        break;
    case 1:
        if (em_mot_end_ck(self) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Walks to the move target on motion 12 (`mode` 1 starts it at frame 50) and marks arrival like
 * `em023_move_approach`'s mode 2. */
void em023_move_approach_c(_ENEMY_WORK* self, u8 mode) {
    _ENEMY_DATA* data;

    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        if (mode == 0) {
            em_mot_set(self, 0xC, 0, 0);
        } else {
            em_mot_set(self, 0xC, 0, 50);
        }
        em_approach_start(self, 0.0f, 2);
        break;
    case 1:
        if (em_approach_step(self, 0, 0x80) == 1) {
            if (self->em023_0x328.arrived_0x32C == 0) {
                data = (_ENEMY_DATA*)enemy_data_find(enemy_data_grp(self->team, self->field_0x00A), self->field_0x46C);
                if (data != NULL) {
                    if (eft_slot_shape_hit_ck((EftSlot*)data, data->field_0x36, &self->pos, 0.0f) != 0) {
                        self->em023_0x328.arrived_0x32C = 1;
                    }
                } else if (vec3_dist_sq(&self->pos, &self->aim) <= 160000.0f) {
                    self->em023_0x328.arrived_0x32C = 1;
                }
            }
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Plays motion 0x0F while turning to the target. */
void em023_move_turn_mot0f(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 0xF, 6, 0);
        break;
    case 1:
        em_turn_to_target(self, 0x16C);
        if (em_mot_end_ck(self) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Plays motion 0x10 while walking to the move target; the end of the motion switches to action 5 sub 24. */
void em023_move_mot10_approach(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 0x10, 6, 0);
        em_approach_start(self, 0.0f, 2);
        break;
    case 1:
        if (em_mot_end_ck(self) == 1) {
            em_state_set(self, 5, 0x18);
            break;
        }
        if (em_approach_step(self, 0, 0x80) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Walks to the move target on motion 9 at speed 1.5 with the far approach reach. */
void em023_move_approach_far(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 9, 10, 0);
        em_mot_speed_set(self, 1.5f);
        em_approach_start(self, -400.0f, 2);
        break;
    case 1:
        if (em_approach_step(self, 0, 0x80) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Climbs on motion 9 while turning to its heading until it reaches its spawn height (then action 5 sub 19), or gives
 * up after 600 frames. */
void em023_move_climb(_ENEMY_WORK* self) {
    em_hit_arm_set(self);
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 9, 10, 0);
        self->timer_0x020 = 0;
        break;
    case 1:
        self->field_0x1BC = em_angle_approach(0xD555, self->field_0x1BC, 182);
        self->timer_0x020++;
        if (self->pos.y >= -100.0f + self->field_0x210) {
            em_state_set(self, 5, 0x13);
            break;
        }
        if (self->timer_0x020 >= 600) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Plays motion 0x21 (`mode` 1 at speed 1.5), turning to heading 0x2000 inside its frame window. */
void em023_move_mot21(_ENEMY_WORK* self, u8 mode) {
    em_hit_arm_set(self);
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 0x21, 10, 0);
        if (mode == 1) {
            em_mot_speed_set(self, 1.5f);
        }
        break;
    case 1:
        if (em_frame_check(self, 3, 10.0f, 50.0f) == 1) {
            self->field_0x1BC = em_angle_approach(0x2000, self->field_0x1BC, 0x222);
        }
        if (em_mot_end_ck(self) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Plays motion 0x1E blended in; while the +0x328 flag is set the enemy rises 5 units a frame to its spawn height. */
void em023_move_rise_blend(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set_blend_ck(self, 0x1E, 10, 0, 1);
        break;
    case 1:
        if (em_mot_end_ck(self) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
    if (self->em023_0x328.flag_0x328 != 0) {
        if (self->pos.y < self->field_0x210) {
            self->pos.y += 5.0f;
            if (self->pos.y > self->field_0x210) {
                self->pos.y = self->field_0x210;
            }
        }
    }
}

/* Walks to the move target on motion 0x1F; while the +0x328 flag is set the enemy rises to its spawn height. */
void em023_move_rise_approach(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 0x1F, 10, 0);
        em_approach_start(self, 0.0f, 0);
        break;
    case 1:
        if (em_approach_step(self, 0, 0x80) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
    if (self->em023_0x328.flag_0x328 != 0) {
        if (self->pos.y < self->field_0x210) {
            self->pos.y += 5.0f;
            if (self->pos.y > self->field_0x210) {
                self->pos.y = self->field_0x210;
            }
        }
    }
}

/* Plays motion 5 blended in. */
void em023_move_mot5_blend(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set_blend(self, 5, 10, 0, 1);
        break;
    case 1:
        if (em_mot_end_ck(self) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Plays motion 0x20 blended in: turns to heading 0 four degrees a frame inside its frame window and rises 2 units a
 * frame to its spawn height, landing on it when the motion ends. */
void em023_move_rise_turn(_ENEMY_WORK* self) {
    f32 step = 4.0f;

    em_hit_arm_set(self);
    switch (self->state) {
    case 0:
        self->state++;
        em_mot_set_blend(self, 0x20, 40, 0, 1);
        break;
    case 1:
        if (em_frame_check(self, 3, 0.0f, 30.0f) == 1) {
            self->field_0x1BC = em_angle_approach(0, self->field_0x1BC, EM023_DEG2ANG(step));
        }
        if (self->pos.y < self->field_0x210) {
            self->pos.y += 2.0f;
            if (self->pos.y > self->field_0x210) {
                self->pos.y = self->field_0x210;
            }
        }
        if (em_mot_end_ck(self) == 1) {
            self->pos.y = self->field_0x210;
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Plays motion 0x0F; `mode` 1 looks around: picks a random heading within 45 degrees and a pitch within 90 and turns
 * to them inside the frame window.  The end of the motion switches to action 5 sub 21 (mode 0) or 28. */
void em023_move_look(_ENEMY_WORK* self, u8 mode) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 0xF, 6, 0);
        if (mode == 1) {
            self->em023_0x328.aim_x_0x32E = self->field_0x1BC + EM023_DEG2ANG((f32)(self->bits_0x1EC % 90 - 45));
            self->em023_0x328.aim_y_0x330 = self->field_0x1C0 + EM023_DEG2ANG((f32)(self->bits_0x1EC % 180 - 90));
        }
        break;
    case 1:
        if (mode == 1 && em_frame_check(self, 3, 50.0f, 100.0f) == 1) {
            self->field_0x1BC = em_angle_approach(self->em023_0x328.aim_x_0x32E, self->field_0x1BC, 0x28F);
            self->field_0x1C0 = em_angle_approach(self->em023_0x328.aim_y_0x330, self->field_0x1C0, 0x28F);
        }
        if (em_mot_end_ck(self) == 1) {
            if (mode == 0) {
                em_state_set(self, 5, 0x15);
            } else {
                em_state_set(self, 5, 0x1C);
            }
        }
        break;
    }
}

/* Plays motion 0x10; `mode` 0 waits for its end, `mode` 1 waits 60..75 frames; then action 5 sub 18. */
void em023_move_wait(_ENEMY_WORK* self, u8 mode) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 0x10, 6, 0);
        if (mode == 1) {
            self->timer_0x020 = (self->bits_0x1EC & 0xF) + 60;
        }
        break;
    case 1:
        if (mode == 0) {
            if (em_mot_end_ck(self) == 1) {
                em_state_set(self, 5, 0x12);
            }
        } else if (--self->timer_0x020 <= 0) {
            em_state_set(self, 5, 0x12);
        }
        break;
    }
}

/* Plays motion 0x0A blended in. */
void em023_move_mot0a_blend(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set_blend_ck(self, 0xA, 20, 0, 1);
        break;
    case 1:
        if (em_mot_end_ck(self) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Runs the second turn sequence. */
void em023_move_turn_seq_b(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_turn_seq_start(self, (void*)em023_turn_seq_b, 0, 0, 0);
        break;
    case 1:
        if (em_turn_seq_step(self, (void*)em023_turn_seq_b) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Idles on motion 1 for up to 14 frames, then action 5 sub 27. */
void em023_move_pause(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 1, 20, 0);
        self->timer_0x020 = self->bits_0x1EC % 15;
        break;
    case 1:
        if (--self->timer_0x020 <= 0) {
            em_state_set(self, 5, 0x1B);
        }
        break;
    }
}

/* Turns away from its target by an eighth of a turn to a random side through the first turn sequence. */
void em023_move_turn_away(_ENEMY_WORK* self) {
    s32 angle;
    s32 heading;

    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        angle = calcVecAng2(&self->pos, &self->vec_0x36C);
        heading = angle;
        if (self->bits_0x1EC & 1) {
            heading += 0x2000;
        } else {
            heading -= 0x2000;
        }
        em_turn_seq_start(self, (void*)em023_turn_seq_a, 2, 0, (u16)heading);
        break;
    case 1:
        if (em_turn_seq_step(self, (void*)em023_turn_seq_a) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Action 5's sub-state dispatcher (the move actions). */
void em023_move_dispatch(_ENEMY_WORK* self) {
    switch (self->state_sub) {
    case 0:
        em023_move_mot1_blend(self);
        break;
    case 1:
        em023_move_turn_seq(self, 0);
        break;
    case 2:
        em023_move_mot4(self);
        break;
    case 3:
        em023_move_approach(self, 0);
        break;
    case 4:
        em023_move_descend(self);
        break;
    case 5:
        em023_move_mot8(self);
        break;
    case 6:
        em023_move_mot68(self);
        break;
    case 7:
        em023_move_approach_fast(self);
        break;
    case 8:
        em023_move_mot0e(self);
        break;
    case 9:
        em023_move_approach_c(self, 0);
        break;
    case 10:
        em023_move_turn_mot0f(self);
        break;
    case 11:
        em023_move_mot10_approach(self);
        break;
    case 12:
        em023_move_approach_far(self);
        break;
    case 13:
        em023_move_climb(self);
        break;
    case 14:
        em023_move_mot21(self, 0);
        break;
    case 15:
        em023_move_rise_blend(self);
        break;
    case 16:
        em023_move_rise_approach(self);
        break;
    case 17:
        em023_move_turn_seq(self, 1);
        break;
    case 18:
        em023_move_mot5_blend(self);
        break;
    case 19:
        em023_move_rise_turn(self);
        break;
    case 20:
        em023_move_look(self, 0);
        break;
    case 21:
        em023_move_wait(self, 0);
        break;
    case 22:
        em023_move_approach(self, 1);
        break;
    case 23:
        em023_move_mot0a_blend(self);
        break;
    case 24:
        em023_move_approach_c(self, 1);
        break;
    case 25:
        em023_move_approach(self, 2);
        break;
    case 26:
        em023_move_turn_seq_b(self);
        break;
    case 27:
        em023_move_look(self, 1);
        break;
    case 28:
        em023_move_wait(self, 1);
        break;
    case 29:
        em023_move_pause(self);
        break;
    case 30:
        em023_move_turn_away(self);
        break;
    case 31:
        em023_move_mot21(self, 1);
        break;
    case 32:
        em023_move_approach(self, 3);
        break;
    }
}

/* Plays motion 0x28 with the default hit window. */
void em023_act7_mot28(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 0x28, 10, 0);
        em_hit_window_set_default(self, 0, 1);
        break;
    case 1:
        if (em_mot_end_ck(self) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Action 7's sub-state dispatcher. */
void em023_act7_dispatch(_ENEMY_WORK* self) {
    if (self->state_sub != 0) {
        return;
    }
    em023_act7_mot28(self);
}

/* Action 10: plays the sound program of the current sub-state, or ends the action. */
void em023_sound_dispatch(_ENEMY_WORK* self) {
    switch (self->state_sub) {
    case 0x0A:
        em_se_tbl_play(self, em023_se_seq_0a, 2, 0x0A);
        break;
    case 0x30:
        em_se_tbl_play(self, em023_se_seq_30, 2, 0x30);
        break;
    case 0x31:
        em_se_tbl_play(self, em023_se_seq_31, 2, 0x31);
        break;
    case 0x89:
        em_se_tbl_play(self, em023_se_seq_89, 2, 0x89);
        break;
    case 0x8A:
        em_se_tbl_play(self, em023_se_seq_8a, 2, 0x8A);
        break;
    case 0x8B:
        em_se_tbl_play(self, em023_se_seq_8b, 2, 0x8B);
        break;
    case 0x8C:
        em_se_tbl_play(self, em023_se_seq_8c, 2, 0x8C);
        break;
    case 0x8F:
        em_se_tbl_play(self, em023_se_seq_8f, 2, 0x8F);
        break;
    case 0x90:
        em_se_tbl_play(self, em023_se_seq_8f, 2, 0x90);
        break;
    case 0xA1:
        em_se_tbl_play(self, em023_se_seq_a1, 2, 0xA1);
        break;
    case 0xA2:
        em_se_tbl_play(self, em023_se_seq_8f, 2, 0xA2);
        break;
    case 0xAA:
        em_se_tbl_play(self, em023_se_seq_0a, 2, 0xAA);
        break;
    case 0xB1:
        em_se_tbl_play(self, em023_se_seq_b1, 2, 0xB1);
        break;
    default:
        em_action_finish_swim(self);
        break;
    }
}

/* Action 11: plays the alternate sound program of the current sub-state. */
void em023_sound_alt_dispatch(_ENEMY_WORK* self) {
    switch (self->state_sub) {
    case 0x00:
        em_se_tbl_play_alt(self, em023_se_alt_seq_00, 2, 0x00);
        break;
    case 0x0A:
        em_se_tbl_play_alt(self, em023_se_alt_seq_00, 2, 0x0A);
        break;
    case 0x13:
        em_se_tbl_play_alt(self, em023_se_alt_seq_00, 2, 0x13);
        break;
    case 0x3B:
        em_se_tbl_play_alt(self, em023_se_alt_seq_3b, 2, 0x3B);
        break;
    default:
        em_se_tbl_play_alt(self, em023_se_alt_seq_00, 2, 0x0A);
        break;
    }
}

/* Action 12: walks the area's route leg by leg - each arrival sets the next move target and heading and restarts the
 * action, the end of the route (or an area without one) ends it. */
void em023_route_step(_ENEMY_WORK* self) {
    u8* route;
    f32* angles;

    em_hit_arm_set(self);
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 9, 10, 0);
        em_approach_start(self, 0.0f, 2);
        break;
    case 1:
        if (em_approach_step(self, 0, 0x100) == 1) {
            switch (stage_map_kind_get(self->field_0x1E0)) {
            case 1:
                switch (self->area_no) {
                case 7:
                    route = em023_route_m1_a07;
                    angles = em023_route_ang_m1_a07;
                    break;
                case 12:
                    route = em023_route_m1_a12;
                    angles = em023_route_ang_m1_a12;
                    break;
                default:
                    route = NULL;
                    angles = NULL;
                    break;
                }
                break;
            case 3:
                switch (self->area_no) {
                case 2:
                    route = em023_route_m3_a02;
                    angles = em023_route_ang_m3_a02;
                    break;
                case 8:
                    route = em023_route_m3_a08;
                    angles = em023_route_ang_m3_a08;
                    break;
                default:
                    route = NULL;
                    angles = NULL;
                    break;
                }
                break;
            default:
                route = NULL;
                angles = NULL;
                break;
            }
            if (route != NULL && angles != NULL) {
                if (route[self->em023_0x328.leg_0x329] != 0xFF) {
                    em_move_target_set(self, 0xFF, route[self->em023_0x328.leg_0x329],
                                       angles[self->em023_0x328.leg_0x329]);
                    self->em023_0x328.leg_0x329++;
                    em_state_set(self, 12, 0);
                } else {
                    self->em023_0x328.leg_0x329 = 0;
                    em_action_finish_swim(self);
                }
            } else {
                self->em023_0x328.leg_0x329 = 0;
                em_action_finish_swim(self);
            }
        }
        em_frame_flag_set(self);
        em_move_offset_rot_apply(self, &self->rot_0x1BC);
        break;
    }
}

/* Action 12's sub-state dispatcher. */
void em023_route_dispatch(_ENEMY_WORK* self) {
    if (self->state_sub != 0) {
        return;
    }
    em023_route_step(self);
}

/* Demo sub 0: plays motion 4, then holds for action 13 while a stage actor of the area is in its opening. */
void em023_demo_wait(_ENEMY_WORK* self) {
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 4, 10, 0);
        break;
    case 1:
        if (em_mot_end_ck(self) == 1) {
            if (em023_stage_actor_busy_ck(self->area_no) == 1) {
                em_state_set(self, 13, 0);
            } else {
                em_action_finish_swim(self);
            }
        }
        break;
    }
}

/* Demo sub 1: the first camera demo's key frames (frames 500, 540, 636, 768). */
void em023_demo1(_ENEMY_WORK* self) {
    em_hit_arm_set(self);
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 9, 0, 90);
        em_demo_pos_set(self, -4905.7f, -2343.0f, -902.0f);
        em_demo_rot_set(self, -7.0f, 100.0f, 0.0f);
        break;
    case 1:
        if (em_demo_time_ck(500) != 0) {
            self->state++;
            em_mot_set(self, 9, 0, 150);
            em_demo_pos_set(self, 404.5f, -2077.8f, 12.7f);
            em_demo_rot_set(self, -7.0f, 23.5f, 0.0f);
        }
        break;
    case 2:
        if (em_demo_time_ck(540) != 0) {
            self->state++;
            em_demo_reset(self, NULL);
        }
        break;
    case 3:
        if (em_demo_time_ck(636) != 0) {
            self->state++;
            em_demo_enable(self);
            em_mot_set(self, 0x10, 0, 20);
            em_demo_pos_set(self, -1426.0f, -2464.0f, -805.0f);
            em_demo_rot_set(self, 0.0f, -160.0f, 0.0f);
        }
        break;
    case 4:
        if (em_demo_time_ck(768) != 0) {
            self->state++;
            em_demo_reset(self, NULL);
        }
        break;
    }
}

/* Demo sub 2: plays motion 1 at the second demo position. */
void em023_demo2(_ENEMY_WORK* self) {
    em_hit_arm_set(self);
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 1, 0, 0);
        em_demo_pos_set(self, 3000.0f, -2400.0f, -3900.0f);
        em_demo_rot_set(self, 0.0f, 0.0f, 0.0f);
        break;
    case 1:
        if (em_mot_end_ck(self) == 1) {
            em_action_finish_swim(self);
        }
        break;
    }
}

/* Demo sub 3: the third camera demo's key frames (frames 500, 540, 636, 768). */
void em023_demo3(_ENEMY_WORK* self) {
    em_hit_arm_set(self);
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 9, 0, 150);
        em_demo_pos_set(self, -5043.0f, -2670.0f, -577.0f);
        em_demo_rot_set(self, 0.0f, 100.0f, 0.0f);
        break;
    case 1:
        if (em_demo_time_ck(500) != 0) {
            self->state++;
            em_mot_set(self, 9, 0, 140);
            em_demo_pos_set(self, -710.8f, -2002.0f, -1089.0f);
            em_demo_rot_set(self, -10.0f, 32.0f, 0.0f);
        }
        break;
    case 2:
        if (em_demo_time_ck(540) != 0) {
            self->state++;
            em_mot_set(self, 0x6C, 0, 16);
            em_demo_pos_set(self, 489.0f, -2085.0f, -517.0f);
            em_demo_rot_set(self, 0.0f, -12.0f, 0.0f);
        }
        break;
    case 3:
        if (em_demo_time_ck(636) != 0) {
            self->state++;
            em_mot_set(self, 0x70, 0, 304);
            em_demo_pos_set(self, -410.0f, -2036.0f, -1027.0f);
            em_demo_rot_set(self, 0.0f, -12.0f, 0.0f);
        }
        break;
    case 4:
        if (em_demo_time_ck(768) != 0) {
            self->state++;
            em_mot_set(self, 0x71, 0, 0);
            em_demo_pos_set(self, -410.0f, -2036.0f, -1027.0f);
            em_demo_rot_set(self, 0.0f, -12.0f, 0.0f);
        }
        break;
    }
}

/* Demo sub 4: places the enemy at the map-1 demo position and starts action 11 sub 56. */
void em023_demo4_start(_ENEMY_WORK* self) {
    em_hit_arm_set(self);
    em_move_mode_set(self, 2);
    em_demo_pos_set(self, 512.0f, -2545.0f, 1284.0f);
    em_demo_rot_set(self, 0.0f, -12.0f, 0.0f);
    em_state_set(self, 11, 0x38);
}

/* Demo sub 5: the long camera demo - key frames from 382 to 1418, the splash effects on the motion frames and the
 * keyed position/rotation tracks. */
void em023_demo5(_ENEMY_WORK* self) {
    VEC3 ofs;

    em_hit_arm_set(self);
    switch (self->state) {
    case 0:
        self->state++;
        em_move_mode_set(self, 2);
        em_mot_set(self, 9, 0, 60);
        em_demo_pos_set(self, 1321.0f, -556.0f, -3320.3f);
        em_demo_rot_set(self, 4.0f, -90.0f, 0.0f);
        break;
    case 1:
        if (em_frame_check(self, 0, 152.0f, 0.0f) == 1) {
            setVector3(&ofs, 0.0f, 0.0f, 20.0f);
            eft_em_spawn(self, 0xCC, 0x13, &ofs, 0.7f);
        }
        if (em_demo_time_ck(382) != 0) {
            self->state++;
            em_mot_set(self, 9, 0, 0);
            em_demo_pos_set(self, 835.7f, -1060.0f, -2950.0f);
            em_demo_rot_set(self, 6.0f, -90.0f, 0.0f);
        }
        break;
    case 2:
        if (em_frame_check(self, 0, 80.0f, 0.0f) == 1) {
            setVector3(&ofs, 0.0f, 0.0f, 20.0f);
            eft_em_spawn(self, 0xCC, 0x13, &ofs, 0.7f);
        }
        if (em_demo_time_ck(778) != 0) {
            self->state++;
            em_mot_set(self, 0xF, 0, 0);
        }
        break;
    case 3:
        if (em_frame_check(self, 3, 76.0f, 94.0f) == 1 && (em_demo_frame_get() & 3) == 0) {
            setVector3(&ofs, 0.0f, -50.0f, 0.0f);
            eft_em_spawn(self, 0x5E, 3, &ofs, 1.6f);
        }
        em_demo_key3_apply(self, em_demo_frame_get(), em023_demo5_keys_a, em023_demo5_keys_b);
        if (em_demo_time_ck(874) != 0) {
            self->state++;
            em_mot_set(self, 0xF, 0x10, 0x4C);
        }
        break;
    case 4:
        if (em_frame_check(self, 3, 76.0f, 94.0f) == 1 && (em_demo_frame_get() & 3) == 0) {
            setVector3(&ofs, 0.0f, -50.0f, 0.0f);
            eft_em_spawn(self, 0x5E, 3, &ofs, 1.6f);
        }
        em_demo_key3_apply(self, em_demo_frame_get(), em023_demo5_keys_a, em023_demo5_keys_b);
        if (em_demo_time_ck(910) != 0) {
            self->state++;
            em_mot_set(self, 0xF, 0x10, 0x4C);
        }
        break;
    case 5:
        if (em_frame_check(self, 3, 76.0f, 94.0f) == 1 && (em_demo_frame_get() & 3) == 0) {
            setVector3(&ofs, 0.0f, -50.0f, 0.0f);
            eft_em_spawn(self, 0x5E, 3, &ofs, 1.6f);
        }
        em_demo_key3_apply(self, em_demo_frame_get(), em023_demo5_keys_a, em023_demo5_keys_b);
        if (em_demo_time_ck(946) != 0) {
            self->state++;
            em_mot_set(self, 0xF, 0x10, 0x4C);
        }
        break;
    case 6:
        if (em_frame_check(self, 3, 76.0f, 94.0f) == 1 && (em_demo_frame_get() & 3) == 0) {
            setVector3(&ofs, 0.0f, -50.0f, 0.0f);
            eft_em_spawn(self, 0x5E, 3, &ofs, 1.6f);
        }
        em_demo_key3_apply(self, em_demo_frame_get(), em023_demo5_keys_a, em023_demo5_keys_b);
        if (em_demo_time_ck(982) != 0) {
            self->state++;
            em_mot_set(self, 0xF, 0x10, 0x4C);
        }
        break;
    case 7:
        if (em_frame_check(self, 3, 76.0f, 94.0f) == 1 && (em_demo_frame_get() & 3) == 0) {
            setVector3(&ofs, 0.0f, -50.0f, 0.0f);
            eft_em_spawn(self, 0x5E, 3, &ofs, 1.6f);
        }
        em_demo_key3_apply(self, em_demo_frame_get(), em023_demo5_keys_a, em023_demo5_keys_b);
        if (em_demo_time_ck(1018) != 0) {
            self->state++;
            em_mot_set(self, 0xF, 0x10, 0x4C);
        }
        break;
    case 8:
        if (em_frame_check(self, 3, 76.0f, 94.0f) == 1 && (em_demo_frame_get() & 3) == 0) {
            setVector3(&ofs, 0.0f, -50.0f, 0.0f);
            eft_em_spawn(self, 0x5E, 3, &ofs, 1.6f);
        }
        em_demo_key3_apply(self, em_demo_frame_get(), em023_demo5_keys_a, em023_demo5_keys_b);
        if (em_demo_time_ck(1054) != 0) {
            self->state++;
            em_mot_set(self, 0xF, 0x10, 0x4C);
        }
        break;
    case 9:
        if (em_frame_check(self, 3, 76.0f, 94.0f) == 1 && (em_demo_frame_get() & 3) == 0) {
            setVector3(&ofs, 0.0f, -50.0f, 0.0f);
            eft_em_spawn(self, 0x5E, 3, &ofs, 1.6f);
        }
        em_demo_key3_apply(self, em_demo_frame_get(), em023_demo5_keys_a, em023_demo5_keys_b);
        if (em_demo_time_ck(1096) != 0) {
            self->state++;
            em_mot_set(self, 0x70, 0, 0x16C);
        }
        break;
    case 10:
        if (em_frame_check(self, 0, 404.0f, 0.0f) == 1) {
            setVector3(&ofs, 0.0f, -30.0f, 60.0f);
            eft_em_spawn(self, 3, 0x14, &ofs, 0.7f);
        }
        em_demo_key3_apply(self, em_demo_frame_get(), em023_demo5_keys_c, em023_demo5_keys_d);
        if (em_demo_time_ck(1206) != 0) {
            self->state++;
            em_mot_set(self, 0x70, 0, 0);
            em_demo_rot_set(self, 169.4f, 251.15f, 190.8f);
        }
        break;
    case 11:
        em_demo_key_apply(self, em_demo_frame_get(), em023_demo5_keys_e, em023_demo5_keys_f, 7, 2);
        if (em_demo_time_ck(1418) != 0) {
            self->state++;
            em_demo_reset(self, NULL);
        }
        break;
    }
}

/* Demo sub 6: places the enemy at the map-3 demo position and starts action 11 sub 56. */
void em023_demo6_start(_ENEMY_WORK* self) {
    em_hit_arm_set(self);
    em_demo_enable(self);
    em_move_mode_set(self, 2);
    em_demo_pos_set(self, -368.0f, -193.0f, -1372.0f);
    em_demo_rot_set(self, 0.0f, 0.0f, 0.0f);
    em_state_set(self, 11, 0x38);
}

/* Action 13's sub-state dispatcher (the demos). */
void em023_demo_dispatch(_ENEMY_WORK* self) {
    switch (self->state_sub) {
    case 0:
        em023_demo_wait(self);
        break;
    case 1:
        em023_demo1(self);
        break;
    case 2:
        em023_demo2(self);
        break;
    case 3:
        em023_demo3(self);
        break;
    case 4:
        em023_demo4_start(self);
        break;
    case 5:
        em023_demo5(self);
        break;
    case 6:
        em023_demo6_start(self);
        break;
    }
}

/* The program's action dispatcher. */
void em023_action_dispatch(_ENEMY_WORK* self) {
    switch (self->action) {
    case 0:
        em023_idle_dispatch(self);
        break;
    case 5:
        em023_move_dispatch(self);
        break;
    case 7:
        em023_act7_dispatch(self);
        break;
    case 10:
        em023_sound_dispatch(self);
        break;
    case 11:
        em023_sound_alt_dispatch(self);
        break;
    case 12:
        em023_route_dispatch(self);
        break;
    case 13:
        em023_demo_dispatch(self);
        break;
    }
}

/* The motion-event hook: returns the current motion number. */
void em023_motion_events(_ENEMY_WORK* self) {
    em_get_mot_no(self);
}

/* The TEV colour hook (nothing to do). */
void em023_tev_color(_ENEMY_WORK* self) {
}

/* Answers the program's state queries: 0 risen to the spawn height, 1 slot latched, 2 synced, 3 arrived. */
u8 em023_state_query(_ENEMY_WORK* self, u8 kind) {
    switch (kind) {
    case 0:
        return self->pos.y >= -100.0f + self->field_0x210;
    case 1:
        return self->em023_0x328.slot_state_0x32A == 1;
    case 2:
        return self->em023_0x328.synced_0x32B;
    case 3:
        return self->em023_0x328.arrived_0x32C;
    default:
        return 0;
    }
}

/* Picks the action the enemy starts in: the route walk (action 12) in the two map areas that have a route, facing
 * the area's start heading; otherwise action 0 sub 4 at the origin. */
void em023_action_select(_ENEMY_WORK* self, u8* action, u8* sub) {
    self->em023_0x328.leg_0x329 = 0;
    em_move_mode_set(self, 2);
    switch (stage_map_kind_get(self->field_0x1E0)) {
    case 1:
        *action = 12;
        *sub = 0;
        switch (self->area_no) {
        case 7:
            em_move_target_set(self, 0, 1, 0.0f);
            self->field_0x1C0 = 0x5800;
            break;
        case 12:
            em_move_target_set(self, 0, 1, 0.0f);
            self->field_0x1C0 = 0x3400;
            break;
        default:
            *action = 0;
            *sub = 4;
            setVector3(&self->pos, 0.0f, 0.0f, 0.0f);
            self->field_0x1C4 = 0;
            self->field_0x1C0 = 0;
            self->field_0x1BC = 0;
            break;
        }
        break;
    case 3:
        *action = 12;
        *sub = 0;
        switch (self->area_no) {
        case 2:
            em_move_target_set(self, 0, 1, 0.0f);
            self->field_0x1C0 = 0xF400;
            break;
        case 8:
            em_move_target_set(self, 0, 1, 0.0f);
            self->field_0x1C0 = 0xC00;
            break;
        default:
            *action = 0;
            *sub = 4;
            setVector3(&self->pos, 0.0f, 0.0f, 0.0f);
            self->field_0x1C4 = 0;
            self->field_0x1C0 = 0;
            self->field_0x1BC = 0;
            break;
        }
        break;
    default:
        *action = 0;
        *sub = 4;
        setVector3(&self->pos, 0.0f, 0.0f, 0.0f);
        self->field_0x1C4 = 0;
        self->field_0x1C0 = 0;
        self->field_0x1BC = 0;
        break;
    }
}

/* The action re-arm hook (nothing to do). */
void em023_action_rearm(_ENEMY_WORK* self) {
}

#pragma push
#pragma optimization_level 4
/* Whether a live em015 or em018 in area `area` is in the first five sub-states of its action 13. */
u32 em023_stage_actor_busy_ck(u32 area) {
    _ENEMY_WORK* work;
    u16 max;
    s32 i;

    max = get_move_work_max(3);
    work = (_ENEMY_WORK*)get_move_work_adrs(3);
    for (i = 0; i < max; i++, work++) {
        if (work->active != 0 && work->area_no == (u8)area) {
            switch (work->team) {
            case 15:
                if (em015_act13_early_ck(work) == 1) {
                    return 1;
                }
                break;
            case 18:
                if (em018_act13_early_ck(work) == 1) {
                    return 1;
                }
                break;
            }
        }
    }
    return 0;
}
#pragma pop

} /* extern "C" */
