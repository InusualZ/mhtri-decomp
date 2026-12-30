/*
 * ef/eft038.cpp - the lobby torch effect (`_EFT` type 0x26): `eft038_set` pools it at one of the six torch positions,
 *   lights its point light, and its state steps create, flicker and fade the flame.
 * RANGE. .text 0x802FBA94-0x802FBE44 (7 functions); extab 0x8001572C-0x80015754, extabindex 0x80034128-0x80034164,
 *   .data 0x805D8FF8-0x805D9040 (`eft038_torch_pos`), .sdata2 0x8079AC40-0x8079AC48.  Seams (from the former
 *   `lobby/fn_802FA9A0.cpp` band): the `.sdata2` run pools 1.0f again at 0x8079AC40 where `lobby/fn_802FA9A0.cpp`'s
 *   run already holds it (0x8079AC20), so the effect is a TU of its own; `eft038_torch_pos` follows a 4-byte fill at
 *   0x805D8FF4; `enemy/em023_prog.cpp`'s runs begin right after (its `em023_work_clear` at 0x802FBE44, `.sdata2`
 *   0x8079AC48, `.data` 0x805D9040).
 * FLAGS. The lobby library's `cflags_lobby` (Wii/1.3) and the file-scope `#pragma peephole off` the band carried, the
 *   source moved byte-identically.
 * NAMES. No `__FILE__` string; named after the effect type it seeds, like the `ef/eftNNN.cpp` units.  GUESS: eft038_*,
 *   `eft038_torch_pos`.
 * DATA. `eft038_torch_pos` is defined at the foot as `Vec` rows (`VEC3` has constructors, which would move it to `.bss`
 *   and a `__sinit`); `eft038_set` reads it through a `Vec*`.
 * RESIDUALS. None; the unit is Matching.
 */
#include "types.h"
#include "lobby/fn_802FA9A0.h"
#include "ef/eft038.h"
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

/* The work block of the lobby torch effect (type 0x26): one pooled effect, the point light it lights and the torch
 * index.  size: 0x0C (the size `eft038_set` pools) */
struct Eft038Work {
    /* +0x00 */ s32 count_0x00;               /* the pooled effects in `effect_0x04` (1) */
    /* +0x04 */ nw4r::ef::Effect* effect_0x04;
    /* +0x08 */ u16 light_0x08;               /* the point light id `light_id_next` handed out */
    /* +0x0A */ u8 index_0x0A;                /* the torch index (0..5) */
    /* +0x0B */ u8 pad_0x0B;
};

/* The six lobby torch positions, by torch index. */
extern Vec eft038_torch_pos[6];

void eft038_effect_release(_EFT* self);
void eft038_dispatch(_EFT* self);
void eft038_create(_EFT* self);
void eft038_move(_EFT* self);
void eft038_fade(_EFT* self);
void eft038_release(_EFT* self);

/* Spawns the torch effect for torch `index` at its table position: torches 1..4 stand in area 4, torches 0 and 5 in
 * area 6. */
void eft038_set(u8 index) {
    VEC3 unused;
    _EFT* self;
    Vec* pos;
    Eft038Work* work;

    self = (_EFT*)eft_res_slot_get(12);
    if (self != NULL) {
        pos = &eft038_torch_pos[index];
        self->source_0x30 = NULL;
        work = (Eft038Work*)self->work_0x38;
        work->count_0x00 = 1;
        work->index_0x0A = index;
        self->field_0x03 = 38;
        self->type_0x02 = 0;
        switch (index) {
        case 0:
        case 5:
            self->area_0x44 = 6;
            break;
        case 1:
        case 2:
        case 3:
        case 4:
            self->area_0x44 = 4;
            break;
        default:
            eft038_release(self);
            return;
        }
        eft_state_flags_set(self, 1, 0);
        self->pos_0x18.x = pos->x;
        self->pos_0x18.y = pos->y;
        self->pos_0x18.z = pos->z;
        self->release_0x40 = eft038_effect_release;
        self->dispatch_0x34 = eft038_dispatch;
    }
}

/* Returns the torch's pooled effects to the effect heap. */
void eft038_effect_release(_EFT* self) {
    Eft038Work* work = (Eft038Work*)self->work_0x38;

    push_eft_effect_heap_num(&work->effect_0x04, work->count_0x00);
    work->count_0x00 = 0;
}

/* Steps the torch effect's state: create, burn, fade, release. */
void eft038_dispatch(_EFT* self) {
    switch (self->state_0x05) {
    case 0:
        eft038_create(self);
        break;
    case 1:
        eft038_move(self);
        break;
    case 2:
        eft038_fade(self);
        break;
    case 3:
        eft038_release(self);
        break;
    }
}

/* Creates the flame effect and takes a point light for it, then runs the first burn step. */
void eft038_create(_EFT* self) {
    VEC3 unused;
    Eft038Work* work;

    work = (Eft038Work*)self->work_0x38;
    self->state_0x05++;
    work->effect_0x04 = res_eft_create_ex(0x732, 60, 0, 200);
    if (work->effect_0x04 == NULL) {
        eft038_release(self);
        return;
    }
    self->flag_0x01 = 1;
    work->light_0x08 = light_id_next();
    eft038_move(self);
}

/* Burns while the torch is lit: in the torch's own area plays its sound, moves the flame and sets its light; once the
 * stage puts the torch out, starts the 30-frame fade. */
void eft038_move(_EFT* self) {
    VEC3 unused;
    Eft038Work* work;

    work = (Eft038Work*)self->work_0x38;
    if (stage_torch_unlit_ck(work->index_0x0A) == 1) {
        self->state_0x05++;
        self->field_0x06 = 0;
        self->field_0x10 = 30;
        return;
    }
    if (self->area_0x44 == get_now_areano()) {
        shell_se_req(NULL, &self->pos_0x18, 15, work->index_0x0A);
        SetRootMtxTrans(work->effect_0x04, &self->pos_0x18);
        effect_move(work->effect_0x04);
        if (get_demo_no() != 33) {
            light_point_scale_set(work->light_0x08, &self->pos_0x18, 1.0f, 1);
        }
        eft_res_models_spawn(self, (void**)&work->effect_0x04, 1, work->count_0x00, 0);
    }
}

/* Puts the flame out: stops its sound and retires its emitters, then lets the effect run down for `field_0x10`
 * frames before advancing to the release. */
void eft038_fade(_EFT* self) {
    Eft038Work* work = (Eft038Work*)self->work_0x38;

    switch (self->field_0x06) {
    case 0:
        se_torch_slot_req(work->index_0x0A);
        self->flag_0x01 = 1;
        self->field_0x06++;
        work->effect_0x04->RetireEmitterAll();
    case 1:
        effect_retire(work->effect_0x04, 0);
        if (--self->field_0x10 < 0) {
            self->state_0x05++;
            break;
        }
        eft_res_models_spawn(self, (void**)&work->effect_0x04, 1, work->count_0x00, 0);
        break;
    }
}

/* Releases the torch effect's pooled slot. */
void eft038_release(_EFT* self) {
    eft_res_slot_release(self);
}

/* The six torch positions (a plain `Vec` so the table initialises statically). */
Vec eft038_torch_pos[6] = {
    {-603.0f, 255.0f, -2463.0f},
    {4721.0f, 288.0f, -31.0f},
    {1997.0f, 233.0f, 1117.0f},
    {-1431.0f, 245.0f, -1110.0f},
    {-3072.0f, 214.0f, 1477.0f},
    {100.0f, 257.0f, 1578.0f},
};

} /* extern "C" */
