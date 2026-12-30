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
 * FLAGS. The lobby library's `cflags_lobby` (Wii/1.3), the file-scope `#pragma peephole off` the band carried and
 *   `#pragma pool_data off`: retail addresses every table through its own symbol (`lis`/`addi`); with the tables
 *   defined above their users and data pooling on, em023_sound_dispatch (84.22 %) and em023_demo5 (94.46 %) load a
 *   hoisted `...data.0` base instead (playbook 194).  em023_stage_actor_busy_ck takes a scoped
 *   `#pragma optimization_level 4`.
 * NAMES. The file name follows `em023_prog_tbl` (`enemy/em015_prog.cpp`'s scheme).  GUESS: em023_* (slot names after
 *   `Em015ProgTbl`'s scheme, the action groups by motion and purpose); the `Em023ProgTbl` slot names (after
 *   `Em008ProgTbl`); the data rows em023_turn_seq_a/b, em023_se_seq_<sub-state>/em023_se_alt_seq_<sub-state> (the
 *   sub-state that first plays each table) with their em023_se_rec_<sub-state>_<entry>/em023_se_alt_rec_* records and
 *   the `.sdata` loop words em023_se_loop_8f/_b1, em023_route_*, em023_demo5_keys_a..f, em023_se_ofs_a/b.
 * DATA. Every table is defined from the claimed range's bytes and relocations in retail order, above its user:
 *   the turn sequences (`.rodata`) and `em023_prog_tbl` at the top, so the move dispatcher's switch table follows the
 *   program table; the action-10/11 sound programs before em023_sound_dispatch; the routes (`.sdata` ids and the
 *   one-heading routes, `.data` four-heading routes) before em023_route_step; the demo-5 keys before em023_demo5, so
 *   its switch table closes `.data`.  `em023_prog_tbl` is defined with C linkage as its own `Em023ProgTbl`;
 *   `enemy/enemy_control.cpp` lists it through `enemy/em023_prog_tbl.h`'s word view.
 * RESIDUALS. None: every function, `.rodata`, `.data`, `.sdata`, `.bss` and `.sdata2` match the claim.
 * SHAPES. A one-value test retail compares signed (`cmpwi`) is a one-case `switch`, the degree-to-angle macro converts
 *   through `s32`, the turn-away heading is adjusted in place (`+=`/`-=`), the 3-argument `eft_slot_marks_set_sync`
 *   call and the float argument of `em_ground_ck` go through casts of the owner's declarations.
 */
#include "types.h"
#include "lobby/fn_802FA9A0.h"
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
#pragma pool_data off

extern "C" {

/* ---------------------------------------------------------------------------------------------------------------
 * em023: the program `em023_prog_tbl` runs.
 * ------------------------------------------------------------------------------------------------------------- */

/* The two turn sequences the em023 move actions run (`em_turn_seq_start`/`em_turn_seq_step`, `.rodata`): a four-word
 * head (the frame count, the turn span and the packed rate), then three four-word steps whose first word carries the
 * motion in its high half. */
const u32 em023_turn_seq_a[16] = {
    0x00000014, 0x0000003C, 0x00000000, 0x40002AAB,
    0x000A0000, 0x00000014, 0x00000000, 0x00000001,
    0x00020000, 0x0000000A, 0x00000000, 0x00000001,
    0x00030000, 0x0000000A, 0x00000000, 0x00000001,
};

const u32 em023_turn_seq_b[16] = {
    0x00000032, 0x00000064, 0x00000000, 0x40002AAB,
    0x000F0000, 0x00000006, 0x00000000, 0x00000001,
    0x000F0000, 0x00000006, 0x00000000, 0x00000001,
    0x000F0000, 0x00000006, 0x00000000, 0x00000001,
};

void em023_work_clear(_ENEMY_WORK* self);
void em023_init(_ENEMY_WORK* self, u8 mode);
void em023_frame_update(_ENEMY_WORK* self);
void em023_action_dispatch(_ENEMY_WORK* self);
void em023_motion_next(_ENEMY_WORK* self, u8* action, u8* sub);
void em023_event_notify(_ENEMY_WORK* self, u8 kind, u8 sub);
void em023_motion_events(_ENEMY_WORK* self);
void em023_tev_color(_ENEMY_WORK* self);
u8 em023_state_query(_ENEMY_WORK* self, u8 kind);
void em023_action_select(_ENEMY_WORK* self, u8* action, u8* sub);
void em023_action_rearm(_ENEMY_WORK* self);

/* The em023 program table (`em023_prog_tbl`): the entry points the shared enemy program driver calls (slot names
 * follow `Em008ProgTbl`'s scheme, a GUESS from the functions they hold).  size: 0x6C */
struct Em023ProgTbl {
    /* +0x00 */ void (*work_clear_0x00)(_ENEMY_WORK* self);
    /* +0x04 */ void (*init_0x04)(_ENEMY_WORK* self, u8 mode);
    /* +0x08 */ void (*frame_update_0x08)(_ENEMY_WORK* self);
    /* +0x0C */ void (*action_run_0x0C)(_ENEMY_WORK* self);
    /* +0x10 */ void (*motion_next_0x10)(_ENEMY_WORK* self, u8* action, u8* sub);
    /* +0x14 */ void (*event_notify_0x14)(_ENEMY_WORK* self, u8 kind, u8 sub);
    /* +0x18 */ void (*motion_events_0x18)(_ENEMY_WORK* self);
    /* +0x1C */ u32 pad_0x1C;
    /* +0x20 */ void (*tev_color_0x20)(_ENEMY_WORK* self);
    /* +0x24 */ u8 (*state_query_0x24)(_ENEMY_WORK* self, u8 kind);
    /* +0x28 */ u32 pad_0x28[2];
    /* +0x30 */ void (*action_select_0x30)(_ENEMY_WORK* self, u8* action, u8* sub);
    /* +0x34 */ void (*action_rearm_0x34)(_ENEMY_WORK* self);
    /* +0x38 */ u32 pad_0x38[13];
};

Em023ProgTbl em023_prog_tbl = {
    em023_work_clear,
    em023_init,
    em023_frame_update,
    em023_action_dispatch,
    em023_motion_next,
    em023_event_notify,
    em023_motion_events,
    0,
    em023_tev_color,
    em023_state_query,
    {0, 0},
    em023_action_select,
    em023_action_rearm,
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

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

/* The action-10 sound programs (`em_se_tbl_play`) and their records, in retail order: each table follows its records;
 * a count word (kind 3/5) sits in the entry's record slot, and two tables end on a `.sdata` loop word. */
EmSeRecord em023_se_rec_0a_0 = {0x64, 0, 0, 0, 0, {0, 1, 0, 0}, 0};
EmSeEntry em023_se_seq_0a[2] = {
    {0x00, {0, 0, 0}, &em023_se_rec_0a_0},
    {0xFF, {0, 0, 0}, 0},
};

EmSeRecord em023_se_rec_30_1 = {0x6E, 0, 0, 0, 0, {0, 4, 0, 0}, 0};
EmSeRecord em023_se_rec_30_2 = {0x6F, 0, 10, 0, 0, {0, 1, 0, 0}, 0};
EmSeEntry em023_se_seq_30[4] = {
    {0x03, {0, 0, 0}, reinterpret_cast<const EmSeRecord*>(0x78)},
    {0x00, {0, 0, 0}, &em023_se_rec_30_1},
    {0x00, {0, 0, 0}, &em023_se_rec_30_2},
    {0xFF, {0, 0, 0}, 0},
};

EmSeRecord em023_se_rec_31_1 = {0x6C, 0, 0, 0, 0, {0, 4, 0, 0}, 0};
EmSeRecord em023_se_rec_31_2 = {0x6D, 0, 10, 0, 0, {0, 1, 0, 0}, 0};
EmSeEntry em023_se_seq_31[4] = {
    {0x03, {0, 0, 0}, reinterpret_cast<const EmSeRecord*>(0x78)},
    {0x00, {0, 0, 0}, &em023_se_rec_31_1},
    {0x00, {0, 0, 0}, &em023_se_rec_31_2},
    {0xFF, {0, 0, 0}, 0},
};

EmSeRecord em023_se_rec_89_1 = {0x67, 0, 0, 0, 0, {0, 8, 0, 0}, 0};
EmSeEntry em023_se_seq_89[3] = {
    {0x05, {0, 0, 0}, reinterpret_cast<const EmSeRecord*>(0x104)},
    {0x00, {0, 0, 0}, &em023_se_rec_89_1},
    {0xFD, {0, 0, 0}, 0},
};

EmSeRecord em023_se_rec_8a_0 = {0x0, 0, 0, 0, 0, {1, 0, 0, 0}, 0};
EmSeEntry em023_se_seq_8a[2] = {
    {0x01, {0, 0, 0}, &em023_se_rec_8a_0},
    {0xFE, {0, 0, 0}, 0},
};

EmSeRecord em023_se_rec_8b_0 = {0x66, 0, 0, 0, 0, {1, 0, 0, 0}, 0};
EmSeEntry em023_se_seq_8b[2] = {
    {0x00, {0, 0, 0}, &em023_se_rec_8b_0},
    {0xFE, {0, 0, 0}, 0},
};

EmSeRecord em023_se_rec_8c_1 = {0x6C, 0, 0, 0, 0, {0, 8, 2, 0}, (const EmSeOffset*)&em023_se_ofs_a.ofs};
EmSeRecord em023_se_rec_8c_2 = {0x0, 0, 0, 0, 0, {1, 0, 0, 0}, 0};
EmSeRecord em023_se_rec_8c_3 = {0x6D, 0, 10, 0, 0, {0, 1, 2, 0}, (const EmSeOffset*)&em023_se_ofs_b.ofs};
EmSeEntry em023_se_seq_8c[5] = {
    {0x05, {0, 0, 0}, reinterpret_cast<const EmSeRecord*>(0x16)},
    {0x00, {0, 0, 0}, &em023_se_rec_8c_1},
    {0x01, {0, 0, 0}, &em023_se_rec_8c_2},
    {0x00, {0, 0, 0}, &em023_se_rec_8c_3},
    {0xFE, {0, 0, 0}, 0},
};

EmSeRecord em023_se_rec_8f_1 = {0x1, 0, 10, 0, 0, {0, 8, 0, 0}, 0};
u32 em023_se_loop_8f = 0x05140000;
EmSeEntry em023_se_seq_8f[3] = {
    {0x05, {0, 0, 0}, reinterpret_cast<const EmSeRecord*>(0x2)},
    {0x00, {0, 0, 0}, &em023_se_rec_8f_1},
    {0xFE, {0, 0, 0}, (const EmSeRecord*)&em023_se_loop_8f},
};

EmSeRecord em023_se_rec_a1_0 = {0x68, 0, 0, 0, 0, {0, 1, 0, 0}, 0};
EmSeEntry em023_se_seq_a1[2] = {
    {0x00, {0, 0, 0}, &em023_se_rec_a1_0},
    {0xFF, {0, 0, 0}, 0},
};

u32 em023_se_loop_b1 = 0x051D0000;
EmSeEntry em023_se_seq_b1[2] = {
    {0x00, {0, 0, 0}, &em023_se_rec_0a_0},
    {0xFE, {0, 0, 0}, (const EmSeRecord*)&em023_se_loop_b1},
};

/* The action-11 sound programs (`em_se_tbl_play_alt`) and their records. */
EmSeRecord em023_se_alt_rec_00_1 = {0x70, 0, 0, 0, 0, {0, 8, 0, 0}, 0};
EmSeRecord em023_se_alt_rec_00_3 = {0x70, 0, 0, 0, 0, {0, 1, 0, 0}, 0};
EmSeRecord em023_se_alt_rec_00_5 = {0x71, 0, 0, 0, 0, {0, 4, 0, 0}, 0};
EmSeEntry em023_se_alt_seq_00[7] = {
    {0x05, {0, 0, 0}, reinterpret_cast<const EmSeRecord*>(0x1AE)},
    {0x00, {0, 0, 0}, &em023_se_alt_rec_00_1},
    {0x0F, {0, 0, 0}, 0},
    {0x01, {0, 0, 0}, &em023_se_alt_rec_00_3},
    {0x03, {0, 0, 0}, reinterpret_cast<const EmSeRecord*>(0x1)},
    {0x00, {0, 0, 0}, &em023_se_alt_rec_00_5},
    {0xFF, {0, 0, 0}, 0},
};

EmSeRecord em023_se_alt_rec_3b_1 = {0x71, 0, 0, 0, 0, {0, 4, 0, 0}, 0};
EmSeEntry em023_se_alt_seq_3b[3] = {
    {0x03, {0, 0, 0}, reinterpret_cast<const EmSeRecord*>(0x1)},
    {0x00, {0, 0, 0}, &em023_se_alt_rec_3b_1},
    {0xFF, {0, 0, 0}, 0},
};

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

/* The route the action-12 walk follows per map kind and area: the move-target ids (0xFF ends a route) and the heading
 * each leg starts with (-1: none). */
u8 em023_route_m1_a07[4] = {1, 2, 3, 0xFF};
f32 em023_route_ang_m1_a07[4] = {0.0f, 0.0f, 0.0f, -1.0f};
u8 em023_route_m1_a12[4] = {1, 2, 3, 0xFF};
f32 em023_route_ang_m1_a12[4] = {0.0f, 0.0f, 0.0f, -1.0f};
u8 em023_route_m3_a02[4] = {0xFF, 0, 0, 0};
f32 em023_route_ang_m3_a02[1] = {-1.0f};
u8 em023_route_m3_a08[4] = {0xFF, 0, 0, 0};
f32 em023_route_ang_m3_a08[1] = {-1.0f};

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

/* The demo-5 key tables `em_demo_key3_apply`/`em_demo_key_apply` interpolate: rows of a frame number and its keyed
 * values (a, c, e: position x/y/z; b, d: rotation x/y/z; f: one rotation value); a frame of -1 ends a table. */
f32 em023_demo5_keys_a[628] = {
    778.0f, -71.85f, 36.43f, -1955.05f,
    788.0f, -71.67f, 36.16f, -1955.12f,
    790.0f, -71.55f, 36.06f, -1955.06f,
    792.0f, -71.41f, 36.01f, -1954.93f,
    794.0f, -71.28f, 36.03f, -1954.73f,
    796.0f, -71.2f, 36.14f, -1954.49f,
    798.0f, -71.19f, 36.38f, -1954.2f,
    800.0f, -71.25f, 36.65f, -1953.96f,
    802.0f, -57.36f, 31.76f, -1952.43f,
    804.0f, -45.26f, 26.11f, -1953.39f,
    806.0f, -34.36f, 19.68f, -1955.67f,
    808.0f, -24.51f, 12.82f, -1958.72f,
    810.0f, -15.26f, 5.75f, -1961.96f,
    812.0f, -6.36f, -1.2f, -1964.92f,
    814.0f, 1.93f, -7.09f, -1966.99f,
    816.0f, 9.04f, -11.04f, -1968.28f,
    818.0f, 15.78f, -11.21f, -1968.22f,
    820.0f, 22.52f, -7.33f, -1967.07f,
    822.0f, 30.22f, -1.45f, -1964.96f,
    824.0f, 39.27f, 4.7f, -1962.31f,
    826.0f, 50.15f, 11.49f, -1959.51f,
    828.0f, 63.58f, 20.13f, -1955.7f,
    830.0f, 75.36f, 23.24f, -1954.18f,
    832.0f, 86.46f, 24.36f, -1953.21f,
    834.0f, 96.82f, 24.75f, -1952.63f,
    836.0f, 106.28f, 24.18f, -1952.19f,
    838.0f, 113.58f, 22.55f, -1951.88f,
    840.0f, 117.11f, 20.31f, -1951.84f,
    842.0f, 116.71f, 16.85f, -1952.07f,
    844.0f, 115.05f, 10.32f, -1953.61f,
    846.0f, 103.89f, -2.01f, -1957.25f,
    848.0f, 89.93f, -21.25f, -1958.69f,
    850.0f, 81.79f, -46.13f, -1961.33f,
    852.0f, 87.7f, -72.28f, -1972.42f,
    854.0f, 106.05f, -95.49f, -1991.25f,
    856.0f, 133.12f, -119.5f, -2016.79f,
    858.0f, 178.3f, -134.81f, -2034.85f,
    860.0f, 237.06f, -128.14f, -2046.99f,
    862.0f, 269.6f, -77.9f, -2054.45f,
    864.0f, 252.75f, -20.27f, -2064.12f,
    866.0f, 223.85f, -2.98f, -2073.26f,
    868.0f, 186.95f, -6.56f, -2076.98f,
    870.0f, 149.02f, -29.0f, -2076.36f,
    872.0f, 111.63f, -65.61f, -2072.62f,
    874.0f, 83.76f, -113.37f, -2070.52f,
    876.0f, 94.09f, -129.99f, -2082.46f,
    878.0f, 92.43f, -152.55f, -2094.75f,
    880.0f, 78.95f, -174.59f, -2103.55f,
    882.0f, 57.57f, -191.1f, -2106.57f,
    884.0f, 33.79f, -199.74f, -2103.83f,
    886.0f, 12.5f, -200.9f, -2097.29f,
    888.0f, -3.65f, -196.91f, -2089.95f,
    890.0f, -14.76f, -190.78f, -2084.7f,
    892.0f, -62.42f, -180.09f, -2067.16f,
    894.0f, -125.83f, -182.36f, -2052.33f,
    896.0f, -203.38f, -192.56f, -2051.95f,
    898.0f, -260.98f, -193.44f, -2092.36f,
    900.0f, -276.85f, -169.03f, -2141.94f,
    902.0f, -275.97f, -136.84f, -2147.42f,
    904.0f, -258.44f, -107.83f, -2133.24f,
    906.0f, -228.25f, -89.41f, -2100.83f,
    908.0f, -186.72f, -84.53f, -2057.19f,
    910.0f, -142.8f, -88.97f, -2003.3f,
    912.0f, -140.77f, -68.98f, -1953.02f,
    914.0f, -113.19f, -54.77f, -1905.67f,
    916.0f, -68.82f, -51.78f, -1872.48f,
    918.0f, -20.59f, -60.4f, -1857.52f,
    920.0f, 21.19f, -76.55f, -1857.82f,
    922.0f, 52.38f, -94.53f, -1866.84f,
    924.0f, 75.65f, -110.35f, -1878.79f,
    926.0f, 96.87f, -124.23f, -1892.08f,
    928.0f, 92.14f, -168.71f, -1935.37f,
    930.0f, 75.29f, -239.2f, -1979.76f,
    932.0f, 49.19f, -329.47f, -2031.4f,
    934.0f, 40.24f, -399.87f, -2102.11f,
    936.0f, 26.58f, -419.61f, -2174.97f,
    938.0f, -26.82f, -412.87f, -2203.99f,
    940.0f, -81.58f, -388.1f, -2200.05f,
    942.0f, -124.2f, -355.07f, -2165.55f,
    944.0f, -143.45f, -322.99f, -2110.53f,
    946.0f, -145.77f, -301.28f, -2039.28f,
    948.0f, -192.54f, -276.64f, -1969.07f,
    950.0f, -199.1f, -247.03f, -1892.85f,
    952.0f, -174.08f, -223.99f, -1829.07f,
    954.0f, -134.33f, -211.55f, -1785.12f,
    956.0f, -93.31f, -206.71f, -1757.83f,
    958.0f, -54.7f, -204.32f, -1739.75f,
    960.0f, -14.07f, -202.29f, -1726.07f,
    962.0f, 34.52f, -203.83f, -1717.97f,
    964.0f, 55.91f, -239.7f, -1752.02f,
    966.0f, 57.29f, -313.55f, -1788.94f,
    968.0f, 40.68f, -420.94f, -1828.47f,
    970.0f, 42.9f, -529.31f, -1890.07f,
    972.0f, 39.63f, -592.72f, -1972.29f,
    974.0f, -13.1f, -611.05f, -2016.32f,
    976.0f, -73.71f, -600.44f, -2030.26f,
    978.0f, -124.03f, -572.03f, -2013.22f,
    980.0f, -150.16f, -539.57f, -1976.05f,
    982.0f, -156.05f, -516.41f, -1919.93f,
    984.0f, -208.71f, -489.53f, -1834.17f,
    986.0f, -216.52f, -459.6f, -1749.65f,
    988.0f, -195.96f, -436.94f, -1682.28f,
    990.0f, -165.29f, -421.78f, -1633.26f,
    992.0f, -132.54f, -408.89f, -1595.06f,
    994.0f, -93.93f, -394.92f, -1560.98f,
    996.0f, -41.2f, -382.91f, -1531.5f,
    998.0f, 28.83f, -381.6f, -1514.05f,
    1000.0f, 55.27f, -403.07f, -1538.02f,
    1002.0f, 48.88f, -463.37f, -1560.06f,
    1004.0f, 12.79f, -561.21f, -1573.23f,
    1006.0f, -11.29f, -687.14f, -1612.5f,
    1008.0f, -35.41f, -782.36f, -1687.55f,
    1010.0f, -86.29f, -813.88f, -1727.17f,
    1012.0f, -138.17f, -811.73f, -1745.84f,
    1014.0f, -176.37f, -789.51f, -1743.11f,
    1016.0f, -194.15f, -764.02f, -1729.63f,
    1018.0f, -194.56f, -748.3f, -1700.71f,
    1020.0f, -224.84f, -719.62f, -1607.17f,
    1022.0f, -219.17f, -695.66f, -1528.03f,
    1024.0f, -198.93f, -678.59f, -1467.93f,
    1026.0f, -175.4f, -662.64f, -1419.28f,
    1028.0f, -145.34f, -642.87f, -1373.53f,
    1030.0f, -98.2f, -621.45f, -1329.74f,
    1032.0f, -27.5f, -607.94f, -1295.82f,
    1034.0f, 61.55f, -614.29f, -1283.2f,
    1036.0f, 97.48f, -623.97f, -1301.7f,
    1038.0f, 92.89f, -665.28f, -1309.51f,
    1040.0f, 53.65f, -741.69f, -1296.13f,
    1042.0f, 8.59f, -867.53f, -1309.27f,
    1044.0f, -41.76f, -980.24f, -1369.89f,
    1046.0f, -92.37f, -1025.59f, -1407.77f,
    1048.0f, -140.74f, -1037.52f, -1435.63f,
    1050.0f, -177.23f, -1028.86f, -1451.46f,
    1052.0f, -201.38f, -1015.04f, -1461.75f,
    1054.0f, -212.54f, -1007.99f, -1457.44f,
    1056.0f, -228.64f, -984.38f, -1369.82f,
    1058.0f, -222.48f, -966.65f, -1300.19f,
    1060.0f, -210.76f, -950.77f, -1244.48f,
    1062.0f, -195.48f, -929.84f, -1192.62f,
    1064.0f, -166.78f, -902.22f, -1139.27f,
    1066.0f, -113.51f, -874.6f, -1088.58f,
    1068.0f, -33.28f, -859.08f, -1051.59f,
    1070.0f, 63.86f, -867.2f, -1039.55f,
    1072.0f, 109.8f, -867.91f, -1054.27f,
    1074.0f, 114.01f, -896.93f, -1055.95f,
    1076.0f, 83.23f, -961.99f, -1033.51f,
    1078.0f, 41.08f, -1088.4f, -1037.07f,
    1080.0f, -6.13f, -1214.04f, -1095.48f,
    1082.0f, -47.88f, -1275.03f, -1143.06f,
    1084.0f, -90.65f, -1303.49f, -1187.29f,
    1086.0f, -126.65f, -1309.56f, -1222.79f,
    1088.0f, -154.95f, -1307.13f, -1252.64f,
    1090.0f, -172.46f, -1307.48f, -1265.54f,
    1092.0f, -179.38f, -1315.98f, -1238.71f,
    1094.0f, -186.71f, -1318.92f, -1176.97f,
    1095.0f, -190.7f, -1311.64f, -1138.37f,
    -1.0f, -190.7f, -1311.64f, -1138.37f,
};

f32 em023_demo5_keys_b[644] = {
    778.0f, -3.04f, -143.11f, 95.5f,
    780.0f, -3.04f, -143.02f, 95.49f,
    782.0f, -3.05f, -142.93f, 95.49f,
    784.0f, -3.06f, -142.85f, 95.48f,
    786.0f, -3.07f, -142.76f, 95.48f,
    788.0f, -3.08f, -142.67f, 95.47f,
    790.0f, -3.09f, -142.48f, 95.46f,
    792.0f, -3.12f, -142.26f, 95.45f,
    794.0f, -3.14f, -142.01f, 95.44f,
    796.0f, -3.17f, -141.72f, 95.42f,
    798.0f, -3.2f, -141.41f, 95.4f,
    800.0f, -3.23f, -141.06f, 95.39f,
    802.0f, -5.59f, -132.31f, 96.78f,
    804.0f, -7.77f, -127.64f, 98.2f,
    806.0f, -9.91f, -124.24f, 99.6f,
    808.0f, -11.8f, -122.69f, 101.25f,
    810.0f, -13.25f, -123.15f, 103.34f,
    812.0f, -14.3f, -124.64f, 105.78f,
    814.0f, -15.19f, -125.99f, 108.31f,
    816.0f, -16.53f, -125.49f, 110.42f,
    818.0f, -18.2f, -124.01f, 112.25f,
    820.0f, -20.79f, -120.35f, 113.3f,
    822.0f, -23.76f, -115.97f, 113.89f,
    824.0f, -26.62f, -112.09f, 114.45f,
    826.0f, -29.24f, -108.94f, 115.16f,
    828.0f, -31.83f, -105.93f, 115.82f,
    830.0f, -34.54f, -102.68f, 116.21f,
    832.0f, -36.81f, -100.55f, 117.14f,
    834.0f, -38.29f, -100.26f, 119.16f,
    836.0f, -39.47f, -100.48f, 121.54f,
    838.0f, -39.8f, -102.13f, 124.9f,
    840.0f, -38.26f, -106.33f, 129.93f,
    842.0f, -35.11f, -111.42f, 135.44f,
    844.0f, -31.58f, -115.39f, 140.67f,
    846.0f, -19.67f, -123.31f, 148.87f,
    848.0f, -7.11f, -127.47f, 153.9f,
    850.0f, 4.94f, -129.09f, 156.97f,
    852.0f, 18.71f, -130.18f, 158.53f,
    854.0f, 24.96f, -127.56f, 160.14f,
    856.0f, 34.44f, -125.99f, 160.61f,
    858.0f, 55.94f, -132.39f, 154.09f,
    860.0f, 74.7f, -161.93f, 123.24f,
    862.0f, 68.97f, -249.22f, 34.29f,
    864.0f, 46.63f, -265.41f, 16.02f,
    866.0f, 34.4f, -265.31f, 12.8f,
    868.0f, 24.21f, -263.2f, 11.54f,
    870.0f, 15.07f, -260.32f, 11.26f,
    872.0f, 3.32f, -257.87f, 11.63f,
    874.0f, -13.56f, -256.92f, 13.15f,
    876.0f, 18.35f, -244.14f, 15.14f,
    878.0f, 49.26f, -224.3f, 25.58f,
    880.0f, 70.69f, -162.75f, 77.44f,
    882.0f, 53.99f, -88.02f, 140.93f,
    884.0f, 23.77f, -61.95f, 152.35f,
    886.0f, -7.05f, -41.44f, 150.78f,
    888.0f, -34.78f, -13.61f, 138.05f,
    890.0f, -50.49f, 35.74f, 104.13f,
    892.0f, -42.95f, 29.91f, 110.24f,
    894.0f, -28.88f, 12.39f, 120.3f,
    896.0f, -14.09f, -1.46f, 122.02f,
    898.0f, 0.12f, -18.57f, 118.01f,
    900.0f, 8.41f, -36.84f, 109.2f,
    902.0f, 7.78f, -45.19f, 100.9f,
    904.0f, 3.71f, -51.05f, 93.99f,
    906.0f, -2.67f, -55.0f, 88.82f,
    908.0f, -10.83f, -60.78f, 86.1f,
    910.0f, -20.31f, -71.76f, 88.44f,
    912.0f, -22.51f, -28.1f, 70.56f,
    914.0f, -9.91f, 12.71f, 52.63f,
    916.0f, 14.57f, 46.13f, 44.36f,
    918.0f, 44.1f, 80.89f, 51.17f,
    920.0f, 63.35f, 151.14f, 101.08f,
    922.0f, 41.6f, 220.29f, 153.64f,
    924.0f, 3.55f, 248.14f, 165.63f,
    926.0f, -37.83f, 269.22f, 165.65f,
    928.0f, -36.21f, 279.77f, 166.94f,
    930.0f, -21.58f, 288.52f, 166.97f,
    932.0f, -6.46f, 296.84f, 163.89f,
    934.0f, 11.81f, 300.82f, 157.48f,
    936.0f, 26.98f, 298.61f, 146.08f,
    938.0f, 29.38f, 297.48f, 133.66f,
    940.0f, 27.51f, 295.55f, 121.01f,
    942.0f, 22.25f, 293.96f, 109.52f,
    944.0f, 14.86f, 290.15f, 99.2f,
    946.0f, 4.89f, 282.09f, 91.82f,
    948.0f, -4.9f, 325.4f, 84.71f,
    950.0f, -1.45f, 369.17f, 70.53f,
    952.0f, 16.55f, 409.57f, 62.73f,
    954.0f, 40.16f, 453.37f, 72.93f,
    956.0f, 49.38f, 518.89f, 114.57f,
    958.0f, 26.75f, 572.94f, 149.53f,
    960.0f, -10.56f, 602.49f, 160.41f,
    962.0f, -52.09f, 629.03f, 157.27f,
    964.0f, -52.23f, 637.81f, 162.12f,
    966.0f, -39.27f, 645.59f, 165.93f,
    968.0f, -25.42f, 656.13f, 164.7f,
    970.0f, -7.71f, 664.33f, 160.37f,
    972.0f, 8.3f, 668.45f, 152.28f,
    974.0f, 12.7f, 673.14f, 141.71f,
    976.0f, 13.98f, 676.0f, 129.61f,
    978.0f, 12.5f, 677.61f, 116.87f,
    980.0f, 9.12f, 675.74f, 103.94f,
    982.0f, 2.26f, 668.78f, 92.58f,
    984.0f, -2.69f, 713.14f, 80.44f,
    986.0f, 8.6f, 756.11f, 68.52f,
    988.0f, 30.45f, 798.26f, 70.32f,
    990.0f, 46.92f, 855.24f, 99.39f,
    992.0f, 34.53f, 917.36f, 140.44f,
    994.0f, 0.72f, 953.19f, 157.4f,
    996.0f, -39.85f, 979.24f, 159.32f,
    998.0f, -77.69f, 1048.57f, 109.73f,
    1000.0f, -78.66f, 1060.19f, 111.76f,
    1002.0f, -68.54f, 1040.74f, 143.16f,
    1004.0f, -54.22f, 1045.22f, 148.41f,
    1006.0f, -35.35f, 1050.37f, 148.05f,
    1008.0f, -17.56f, 1054.22f, 142.64f,
    1010.0f, -9.83f, 1061.52f, 132.44f,
    1012.0f, -4.42f, 1067.15f, 120.7f,
    1014.0f, -1.14f, 1071.14f, 107.88f,
    1016.0f, 0.03f, 1070.93f, 94.49f,
    1018.0f, -3.6f, 1065.24f, 81.66f,
    1020.0f, 5.49f, 1108.4f, 68.24f,
    1022.0f, 26.99f, 1149.23f, 66.41f,
    1024.0f, 47.28f, 1201.88f, 89.77f,
    1026.0f, 41.43f, 1268.84f, 135.17f,
    1028.0f, 10.07f, 1308.94f, 156.84f,
    1030.0f, -29.49f, 1334.59f, 161.7f,
    1032.0f, -70.18f, 1373.27f, 143.45f,
    1034.0f, -60.25f, 1512.97f, 21.55f,
    1036.0f, -60.04f, 1522.64f, 25.73f,
    1038.0f, -68.26f, 1505.84f, 54.23f,
    1040.0f, -64.91f, 1474.11f, 95.13f,
    1042.0f, -49.64f, 1454.21f, 119.13f,
    1044.0f, -31.41f, 1448.25f, 123.45f,
    1046.0f, -20.02f, 1453.4f, 116.28f,
    1048.0f, -10.66f, 1457.76f, 106.95f,
    1050.0f, -3.35f, 1460.74f, 96.06f,
    1052.0f, 1.23f, 1459.41f, 83.9f,
    1054.0f, -0.11f, 1452.77f, 70.84f,
    1056.0f, 17.98f, 1492.43f, 63.45f,
    1058.0f, 41.1f, 1535.93f, 74.23f,
    1060.0f, 49.64f, 1600.75f, 115.74f,
    1062.0f, 27.59f, 1653.6f, 150.02f,
    1064.0f, -8.3f, 1682.49f, 161.06f,
    1066.0f, -48.05f, 1707.04f, 159.66f,
    1068.0f, -79.05f, 1805.06f, 79.36f,
    1070.0f, -44.01f, 1886.28f, 15.24f,
    1072.0f, -45.3f, 1895.07f, 19.81f,
    1074.0f, -57.24f, 1888.41f, 37.35f,
    1076.0f, -61.69f, 1863.44f, 70.76f,
    1078.0f, -52.8f, 1832.42f, 105.43f,
    1080.0f, -36.04f, 1818.97f, 117.4f,
    1082.0f, -23.9f, 1821.3f, 113.53f,
    1084.0f, -13.63f, 1823.77f, 106.71f,
    1086.0f, -5.34f, 1825.16f, 97.94f,
    1088.0f, 0.41f, 1822.18f, 87.57f,
    1090.0f, 0.7f, 1813.29f, 75.75f,
    1092.0f, -5.44f, 1805.61f, 64.74f,
    1094.0f, -14.37f, 1804.22f, 55.73f,
    1095.0f, -19.83f, 1804.54f, 52.09f,
    -1.0f, -19.83f, 1804.54f, 52.09f,
};

f32 em023_demo5_keys_c[68] = {
    1096.0f, 23.0f, -1039.15f, -1721.5f,
    1099.0f, 22.93f, -1064.11f, -1721.48f,
    1102.0f, 22.93f, -1042.96f, -1721.48f,
    1104.0f, 22.93f, -1030.62f, -1721.48f,
    1106.0f, 7.98f, -991.68f, -1717.32f,
    1108.0f, -19.31f, -933.0f, -1711.07f,
    1110.0f, -67.82f, -859.84f, -1682.75f,
    1114.0f, -139.95f, -586.19f, -1626.09f,
    1116.0f, -148.63f, -544.21f, -1597.77f,
    1122.0f, -174.68f, -448.87f, -1561.67f,
    1134.0f, -213.86f, -304.91f, -1546.3f,
    1136.0f, -219.96f, -285.75f, -1542.51f,
    1150.0f, -267.96f, -185.37f, -1507.39f,
    1152.0f, -274.81f, -173.03f, -1502.38f,
    1164.0f, -315.95f, -110.92f, -1472.28f,
    1205.0f, -456.61f, -18.15f, -1369.43f,
    -1.0f, -456.61f, -18.15f, -1369.43f,
};

f32 em023_demo5_keys_d[104] = {
    1096.0f, 169.49f, 225.91f, 190.73f,
    1102.0f, 169.45f, 225.89f, 190.73f,
    1106.0f, 166.4f, 226.18f, 196.7f,
    1110.0f, 163.25f, 226.74f, 203.42f,
    1112.0f, 160.81f, 225.51f, 208.57f,
    1114.0f, 156.03f, 227.73f, 221.14f,
    1116.0f, 155.45f, 227.95f, 222.8f,
    1119.0f, 157.13f, 225.74f, 217.28f,
    1122.0f, 159.62f, 223.78f, 210.68f,
    1125.0f, 162.61f, 223.08f, 203.99f,
    1127.0f, 164.58f, 223.29f, 199.98f,
    1130.0f, 167.16f, 224.26f, 194.98f,
    1134.0f, 169.24f, 225.8f, 191.13f,
    1140.0f, 170.06f, 226.48f, 189.55f,
    1146.0f, 170.58f, 226.57f, 188.53f,
    1151.0f, 170.86f, 226.33f, 187.97f,
    1155.0f, 171.02f, 225.98f, 187.69f,
    1159.0f, 171.09f, 225.53f, 187.52f,
    1163.0f, 171.11f, 225.04f, 187.47f,
    1175.0f, 170.86f, 223.53f, 187.89f,
    1179.0f, 170.71f, 223.06f, 188.19f,
    1185.0f, 170.4f, 222.76f, 188.74f,
    1191.0f, 170.09f, 222.96f, 189.33f,
    1196.0f, 169.85f, 223.57f, 189.84f,
    1205.0f, 169.5f, 225.64f, 190.65f,
    -1.0f, 169.5f, 225.64f, 190.65f,
};

f32 em023_demo5_keys_e[24] = {
    1206.0f, -784.97f, -868.37f, -1809.91f,
    1242.0f, -873.32f, -661.06f, -1616.52f,
    1310.0f, -869.56f, -525.0f, -1721.0f,
    1311.0f, -869.5f, -1957.0f, -1721.0f,
    1418.0f, -869.5f, -1957.0f, -1721.0f,
    -1.0f, -869.5f, -1957.0f, -1721.0f,
};

f32 em023_demo5_keys_f[26] = {
    1206.0f, 251.15f,
    1210.0f, 250.55f,
    1214.0f, 248.96f,
    1219.0f, 245.98f,
    1230.0f, 238.75f,
    1231.0f, 238.26f,
    1234.0f, 237.01f,
    1238.0f, 236.32f,
    1244.0f, 236.29f,
    1260.0f, 236.29f,
    1406.0f, 236.29f,
    1418.0f, 236.29f,
    -1.0f, 236.29f,
};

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
