/*
 * ef/eft036.cpp - the camera screen filter (`_EFT` type 0x24): `em_sub_area_fx2_set` pools it with one model, and its
 *   state steps create the UV-animated filter model, keep it in front of the camera, fade it inside the area's
 *   camera-hide spheres and release it.
 * RANGE. .text 0x802FA804-0x802FAFC8 (7 functions); extab 0x800156A4-0x800156C4, extabindex 0x8003405C-0x8003408C,
 *   .data 0x805D8B00-0x805D8BA0 (the sphere tables), .sdata2 0x8079AC20-0x8079AC40.  Seams (recut from
 *   `enemy/em_sub_state_prog.cpp`'s tail and `lobby/fn_802FA9A0.cpp`'s head): the `.sdata2` run starting at 0x8079AC20
 *   pools 1.0f, 0.0f and 255.0f again where `enemy/em_sub_state_prog.cpp`'s run already holds them, so the steps are
 *   another TU than the area effect's; like every effect TU (`ef/eft038.cpp`, the area effect before it) this one
 *   opens with its spawner (`em_sub_area_fx2_set`, 0x802FA804, right after `eft037_release`) and ends with its
 *   release step (`eft036_release`, 0x802FAFC4); its `.data` is the five sphere tables only, the lobby predicates'
 *   id tables follow at 0x805D8BA0 and their `.sdata` lists at 0x80792948, and none of the seven functions reaches
 *   them.
 * FLAGS. The lobby library's `cflags_lobby` (Wii/1.3, the same set as `cflags_main`), file-scope `#pragma peephole off`
 *   (both halves carried it) and `#pragma pool_data off` (each sphere table is addressed with its own `lis`/`addi`).
 *   eft036_move uses optimization_level 4 on the promoted byte switch to emit cmplwi 1 and cmpwi 2 (at level 3 the
 *   signed switch adds eight bytes, and casting to u32 gives cmplwi 2).
 * NAMES. No `__FILE__` string; named after the effect type it seeds, like the `ef/eftNNN.cpp` units.
 *   `em_sub_area_fx2_set` is `stage/stg_w.cpp`'s spelling.  GUESS: eft036_*, `eft036_spheres_m<map>_a<area>`.
 * DATA. The sphere tables are defined above their user, `Vec` rows (`VEC3` has constructors, which would move them to
 *   `.bss` and a `__sinit`).
 * RESIDUALS. None.
 */
#include "types.h"
#include "ef/eft036.h"
#include "lobby/fn_802FA9A0.h"
#include "userdata_util.h"
#include "ef/fn_800CDB2C.h"
#include "ef/eft_res.h"
#include "enemy/fn_8012EC74.h"
#include "Runtime.PPCEABI.H/memset.h"
#include "MSL_C/printf.h"
#include "lobby/LbStr.h"
#include "enemy/em020_ai.h"
#include "stage/stg_w.h"
#include "mh3_pad/lb_param_w.h"
#include "ef/eft038.h"
#include "lobby/lb_npc_appear_ck.h"
#include "lobby/lb_npc_dress_refresh_all.h"
#include "lobby/fn_801E7530.h"
#include "enemy/ENEMY_WORK.h"
#include "mh3_pad.h"
#include "camera/camera_angle_x_get.h"
#include "stage/get_now_mapno.h"
#include "Pl/pl_hit_sphere.h"
#include "sound/mhchar_mat_alpha_set.h"
#include "ef/get_move_work_adrs.h"
#include "ef/get_move_work_max.h" /* get_move_work_max (rule 2) */
#include "ef/effect.h"
#include "ef/push_eft_effect_heap_num.h"
#include "ef/res_eft_create_ex.h"
#include "stage/stage_torch_unlit_ck.h"
#include "sound/se_torch_slot_req.h"
#include "sound/fn_800D7F54.h"
#include "light/light.h"
#include "light/light_point_scale_set.h"
#include "lobby/lb_server_sel_trans.h"
#include "enemy/fn_8012BDF4.h"
#include "unsplit/enemy.h"
#include "enemy/enemy_control.h"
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
#include "lobby/lb_cmd_pressed_ck.h"
#include "lobby/weight_table_index_u8.h"
#include "ef/system_core.h"
#include "ef/eft052_item_get_open.h"
#include "userdata_item.h"
#include "ef/res_eft_UV_model_create_name.h"
#include "lobby/lb_menu_pos_tbl.h"
#include "stage/stage_area_word_get.h"
#include "stage/stage_char_res_body_get.h"
#include "sound/mhchar_mat_num_get.h"
#include "MSL_C/strcat.h"
#include "MSL/mathf.h"

#pragma peephole off
#pragma pool_data off

extern "C" {

/* One camera-hide sphere of the screen-filter effect's tables: inside it the filter fades out; a negative radius ends
 * a table.  size: 0x10 */
struct Eft036Sphere {
    /* +0x00 */ Vec center_0x00;
    /* +0x0C */ f32 radius_0x0C;
};

/* The work block of the camera-attached screen-filter effect (type 0x24): one pooled model, its UV-animated model
 * object, the handle pair the create files, the kind and the current alpha.  size: 0x1C (the size
 * `eft_res_slot_get(0x1C)` pools in its spawner) */
struct Eft036Work {
    /* +0x00 */ s32 count_0x00;
    /* +0x04 */ MHchar* models_0x04[1];
    /* +0x08 */ EftUvModelObject* uv_0x08;
    /* +0x0C */ struct _g3d_work* works_0x0C[1][2];
    /* +0x14 */ u8 kind_0x14;        /* 0 water surface, 1 lobby area filter, 2 the third map filter */
    /* +0x15 */ u8 pad_0x15[3];
    /* +0x18 */ f32 alpha_0x18;      /* the filter's alpha, 0..1 */
};

/* Starts the camera screen filter `kind` (type 0x24) with one pooled model. */
void em_sub_area_fx2_set(u8 kind) {
    s32 i;
    _EFT* self;
    Eft036Work* work;

    self = (_EFT*)eft_res_slot_get(sizeof(Eft036Work));
    if (self != NULL) {
        self->dispatch_0x34 = eft036_dispatch;
        self->release_0x40 = eft036_models_release;
        work = (Eft036Work*)self->work_0x38;
        work->count_0x00 = 1;
        for (i = 0; i < work->count_0x00; i++) {
            work->models_0x04[i] = (MHchar*)eft_res_model_get();
            if (work->models_0x04[i] == NULL) {
                eft_res_slot_release(self);
                return;
            }
        }
        memset(work->works_0x0C, 0, sizeof(work->works_0x0C));
        self->field_0x03 = 36;
        eft_state_flags_set(self, 8, 0);
        work->kind_0x14 = kind;
    }
}

/* Returns the screen filter's g3d works (last first) and its pooled models. */
void eft036_models_release(_EFT* self) {
    s32 i;
    s32 j;
    Eft036Work* work = (Eft036Work*)self->work_0x38;

    for (i = 0; i < work->count_0x00; i++) {
        for (j = 1; j >= 0; j--) {
            if (work->works_0x0C[i][j] != NULL) {
                push_g3d_wk(work->works_0x0C[i][j]);
            }
        }
        eft_res_models_release(&work->models_0x04[i], 1);
    }
}

/* Steps the screen filter's state: create, move, end, release. */
void eft036_dispatch(_EFT* self) {
    switch (self->state_0x05) {
    case 0:
        eft036_model_create(self);
        break;
    case 1:
        eft036_move(self);
        break;
    case 2:
        eft036_end(self);
        break;
    case 3:
        eft036_release(self);
        break;
    }
}

/* The camera-hide sphere tables of map 3 (areas 0, 8, 9, 10) and map 21 (area 1). */
Eft036Sphere eft036_spheres_m03_a00[2] = {
    {{-800.0f, 0.0f, -2000.0f}, 3000.0f},
    {{0.0f, 0.0f, 0.0f}, -1.0f},
};
Eft036Sphere eft036_spheres_m03_a08[2] = {
    {{-3800.0f, 3000.0f, -400.0f}, 1000.0f},
    {{0.0f, 0.0f, 0.0f}, -1.0f},
};
Eft036Sphere eft036_spheres_m03_a09[2] = {
    {{-4700.0f, 0.0f, 0.0f}, 3000.0f},
    {{0.0f, 0.0f, 0.0f}, -1.0f},
};
Eft036Sphere eft036_spheres_m03_a10[2] = {
    {{-4770.0f, 0.0f, 770.0f}, 2000.0f},
    {{0.0f, 0.0f, 0.0f}, -1.0f},
};
Eft036Sphere eft036_spheres_m21_a01[2] = {
    {{1500.0f, 220.0f, -1560.0f}, 700.0f},
    {{0.0f, 0.0f, 0.0f}, -1.0f},
};

/* Creates the filter's UV model for every pooled model, seeds the effect and the models' scale and the model's
 * scalar per kind, then runs the first move. */
void eft036_model_create(_EFT* self) {
    Eft036Work* w = (Eft036Work*)self->work_0x38;
    u32 i;
    s32 id;
    f32 scalar;
    f32 scale;

    for (i = 0; i < w->count_0x00; i++) {
        switch (w->kind_0x14) {
        case 0:
            id = 51;
            break;
        case 1:
            id = 64;
            break;
        case 2:
            id = (get_now_mapno() == 6) ? 65 : 66;
            break;
        }
        w->uv_0x08 = (EftUvModelObject*)res_eft_UV_model_create(w->models_0x04[i], id, 332, 0, w->works_0x0C[i], 1, 1);
        if (w->uv_0x08 == NULL) {
            eft036_release(self);
            return;
        }
    }
    self->state_0x05++;
    self->field_0x06 = 0;
    self->flag_0x01 = 1;
    self->timer_0x0C = 0;
    self->field_0x10 = 0;
    self->area_0x44 = get_now_areano();
    scale = 1.0f;
    w->alpha_0x18 = scale;
    switch (w->kind_0x14) {
    case 0:
        scalar = 2.0f;
        break;
    case 1:
        scalar = 20.0f;
        scale = 1.5f;
        break;
    case 2:
        scalar = 2.0f;
        break;
    }
    for (i = 0; i < w->count_0x00; i++) {
        setVector3(&w->models_0x04[i]->scale_0x1C, scale, scale, scale);
        w->models_0x04[i]->field_0x28 = 0;
        w->models_0x04[i]->field_0x2C = 0;
        w->models_0x04[i]->field_0x30 = 0;
        w->models_0x04[i]->ready = 3;
        w->uv_0x08->set_scalar(scalar);
    }
    eft036_move(self);
}

/* Places the filter model in front of the camera each frame and fades it: kind 0 shows it only under water, kinds
 * 1 and 2 fade it out inside the area's camera-hide spheres or past the third map's line. */
#pragma push
#pragma optimization_level 4
void eft036_move(_EFT* self) {
    Eft036Work* w = (Eft036Work*)self->work_0x38;
    VEC3 cam_pos;
    f32 dist;
    f32 alpha_max;
    u8 hide;
    Eft036Sphere* sphere;
    EmAreaWork* players;
    u32 i;
    EmAreaWork* player;

    dist = 0.0f;
    alpha_max = 1.0f;
    hide = 0;
    VEC3 dir;
    VEC3 center;
    sphere = NULL;
    players = (EmAreaWork*)get_move_work_adrs(2);
    player = players + (s8)my_player_no();
    if (w->kind_0x14 != 1 || (lb_event_gate2_ck() != 1 && LbCheckKujiraEvent() != 0)) {
        switch (w->kind_0x14) {
        case 0:
        case 1:
            cam_pos = *(&get_camera_pos());
            switch (get_now_mapno()) {
            case 3:
                switch (self->area_0x44) {
                case 0:
                    sphere = eft036_spheres_m03_a00;
                    break;
                case 8:
                    sphere = eft036_spheres_m03_a08;
                    break;
                case 9:
                    sphere = eft036_spheres_m03_a09;
                    break;
                case 10:
                    sphere = eft036_spheres_m03_a10;
                    break;
                }
                break;
            case 21:
                if (self->area_0x44 == 1) {
                    sphere = eft036_spheres_m21_a01;
                }
                break;
            }
            if (sphere != NULL) {
                for (; sphere->radius_0x0C > 0.0f; sphere++) {
                    vec_to_mh_vec3(&center, &sphere->center_0x00);
                    if (hit_point_sphr(&cam_pos, &center, sphere->radius_0x0C) == 1) {
                        hide = 1;
                        break;
                    }
                }
            }
            break;
        case 2:
            hide = !(player->vec_0x3C.x <= -2100.0f);
            break;
        }
        if (self->field_0x06 == 0) {
            if (hide) {
                w->alpha_0x18 = 0.0f;
            }
            self->field_0x06++;
        }
        if (hide) {
            w->alpha_0x18 -= 0.05f;
            if (w->alpha_0x18 < 0.0f) {
                w->alpha_0x18 = 0.0f;
            }
        } else {
            w->alpha_0x18 += 0.05f;
            if (w->alpha_0x18 > alpha_max) {
                w->alpha_0x18 = alpha_max;
            }
        }
        for (i = 0; i < w->count_0x00; i++) {
            dir = *(&get_camera_direction());
            vec3_normalize_into(&dir, &dir);
            if (w->kind_0x14 != 0) {
                dist = 20.0f;
            }
            w->models_0x04[i]->pos_0x04 = *(&get_camera_pos()) + (dir * dist);
            w->models_0x04[i]->field_0x28 = camera_angle_x_get();
            w->models_0x04[i]->field_0x2C = camera_angle_y_get();
            w->models_0x04[i]->field_0x30 = 0;
            w->models_0x04[i]->move(0);
            w->uv_0x08->update();
            switch (w->kind_0x14) {
            case 0:
                if (stage_water_enabled_ck() != 0 && camera_underwater_ck() != 0) {
                    hide = 1;
                }
                if (hide) {
                    self->flag_0x01 = 0;
                } else {
                    self->flag_0x01 = 1;
                }
                break;
            case 1:
                if (sphere != NULL) {
                    mhchar_mat_alpha_set(w->models_0x04[i], 4, (u8)(255.0f * w->alpha_0x18), 0);
                }
                break;
            case 2:
                mhchar_mat_alpha_set(w->models_0x04[i], 4, (u8)(255.0f * w->alpha_0x18), 0);
                break;
            }
            eft_res_models_spawn(self, (void**)&w->models_0x04[i], 2, 1, 0);
        }
    }
}
#pragma pop

/* Advances the effect to its end state. */
void eft036_end(_EFT* self) {
    self->state_0x05++;
}

/* Releases the effect's pooled slot. */
void eft036_release(_EFT* self) {
    eft_res_slot_release(self);
}

} /* extern "C" */
