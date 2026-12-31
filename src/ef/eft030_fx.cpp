/* ef/eft030_fx.cpp - the eft030 stage-model effect family: the builder, the release, the state dispatcher and its
 *   start/move states (a model shown at random points of the area's stage paths, map 5 only).
 * RANGE. .text 0x8011CC24-0x8011D448 (7 functions); extab 0x8000C61C-0x8000C63C, extabindex 0x80026814-0x80026844,
 *   .data 0x805A0B58-0x805A0C10 (the stage paths and their segment counts), .sdata2 0x80796BC8-0x80796C08.  Cut from
 *   `ef/eft029_fx.cpp` at the seam its pool repeats (eft029's 0.0f and int-to-float magic recur at 0x80796BD0 and
 *   0x80796BF8, which one pool cannot hold twice) and its `.data` follows eft029's jump tables.
 * FLAGS. `cflags_main`; `#pragma peephole off`, `#pragma optimization_level 4` and `#pragma pool_data off` over every
 *   body (as `ef/eft029_fx.cpp`); `#pragma fp_contract off` for `eft030_move`.
 * NAMES. GUESS (from the bodies): `eft030_set|release|dispatch|start|move|state_next|free` and every data name.
 * SHAPES. The alpha is a `u8` local and its fade `x / 8.0f`; the `default:` case of the variant switch comes first.
 */

#include "types.h"
#include "nw4r/math.h"
#include "ef.h"
#include "pl.h"
#include "gx.h"
#include "unsplit/unknown.h"
#include "userdata_util.h"
#include "mh3_pad.h" /* VEC3::VEC3() / VEC3::operator= / VEC3(x, y, z) (rule 2) */
#include "ef/effect.h" /* effect_move / change_paramscale_eff (rule 2) */
#include "ef/eft_res.h" /* eft_res_slot_get / eft_res_models_spawn / eft_res_model_get (rule 2) */
#include "ef/eft001.h" /* mtx34_set_trans (rule 2) */
#include "ef/eft002.h" /* eft_effect_foreach_pm_scale (rule 2) */
#include "ef/eft_rot_vec_copy.h" /* eft_rot_vec_copy (rule 2) */
#include "ef/change_color_scale_eff.h" /* change_color_scale_eff (rule 2) */
#include "ef/fn_800CDB2C.h" /* ran_suu (rule 2) */
#include "Pl/Pl_master_ck.h" /* Pl_master_ck (rule 2) */
#include "Pl/fn_80273B14.h" /* pl_stagger_level_get */
#include "Pl/pl_act.h" /* the player act queries (rule 2) */
#include "Pl/pl_act_class2.h"
#include "sound/se_req.h" /* the player SE requests (rule 2) */
#include "g3d/g3d_calcworld.h" /* VEC3::operator+= (rule 2) */
#include "g3d/g3d_scnroot.h" /* __ct__Q34nw4r4math4VEC2Fv (rule 2) */
#include "stage/get_now_mapno.h" /* get_now_mapno (rule 2) */
#include "ef/eft030_set.h"

#pragma peephole off
#pragma optimization_level 4
#pragma pool_data off

/* The eft030 work block (`eft_res_slot_get(0x14)`): one pooled model, its scale and the stage's path segments the model
 * appears on.  size: 0x14 */
struct _EFT030_WORK {
    /* +0x00 */ s32 count;
    /* +0x04 */ MHchar* models[1];
    /* +0x08 */ f32 scale;
    /* +0x0C */ Vec* path;      /* `seg_count` segments, each a start and an end point */
    /* +0x10 */ u8 seg_count;
    /* +0x11 */ u8 pad_0x11[0x3];
};

extern "C" {
void eft030_release(_EFT* self);
void eft030_dispatch(_EFT* self);
void eft030_start(_EFT* self);
void eft030_move(_EFT* self);
void eft030_state_next(_EFT* self);
void eft030_free(_EFT* self);
}

extern "C" {
/* The eft030 `.data`: the stage paths per area (map 5), each segment a start and an end point, and their segment
 * counts. */
Vec eft030_path_0[4] = {
    { -22000.0f, 19250.0f, -37000.0f }, { -30000.0f, 19250.0f, -37000.0f },
    { 38000.0f, 26000.0f, -37000.0f }, { 60000.0f, 26000.0f, -37000.0f },
};
Vec eft030_path_1[2] = { { -1700.0f, 44000.0f, -65000.0f }, { 83000.0f, 44000.0f, -43000.0f } };
Vec eft030_path_3[2] = { { 820.0f, 34600.0f, -47415.0f }, { 58691.0f, 34600.0f, -24746.0f } };
Vec eft030_path_6[2] = { { -2800.0f, 170000.0f, -170000.0f }, { 130000.0f, 170000.0f, -100000.0f } };
Vec* eft030_paths[12] = {
    eft030_path_0, eft030_path_1, NULL, eft030_path_3, NULL, NULL, eft030_path_6, NULL, NULL, NULL, NULL, NULL,
};
u8 eft030_path_counts[16] = { 2, 1, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
}

/* 0x8011CC24 (0xC4): Allocates the eft030 record with one pooled model and installs its hooks. */
extern "C" void eft030_set(void)
{
    _EFT* rec;
    _EFT030_WORK* work;
    s32 i;

    rec = (_EFT*)eft_res_slot_get(0x14);
    if (rec == NULL) {
        return;
    }
    rec->dispatch_0x34 = eft030_dispatch;
    rec->release_0x40 = eft030_release;
    work = (_EFT030_WORK*)rec->work_0x38;
    work->count = 1;
    for (i = 0; i < work->count; i++) {
        work->models[0] = (MHchar*)eft_res_model_get();
        if (work->models[0] == NULL) {
            eft_res_slot_release(rec);
            return;
        }
    }
    rec->source_0x30 = NULL;
    rec->field_0x03 = 30;
    eft_state_flags_set(rec, 8, 0);
}

/* 0x8011CCE8 (0x54): Returns the pooled models. */
extern "C" void eft030_release(_EFT* self)
{
    s32 i;
    _EFT030_WORK* work = (_EFT030_WORK*)self->work_0x38;

    for (i = 0; i < work->count; i++) {
        eft_res_models_release(work->models, 1);
    }
}

/* 0x8011CD3C (0x3C): Runs the record's state: start, move, end, release. */
extern "C" void eft030_dispatch(_EFT* self)
{
    switch (self->state_0x05) {
    case 0:
        eft030_start(self);
        break;
    case 1:
        eft030_move(self);
        break;
    case 2:
        eft030_state_next(self);
        break;
    case 3:
        eft030_free(self);
        break;
    }
}

/* 0x8011CD78 (0x14C): Creates the model, takes the area's path (map 5 only) and resets the model's scale and rotation;
 * no path ends the record. */
extern "C" void eft030_start(_EFT* self)
{
    _EFT030_WORK* work = (_EFT030_WORK*)self->work_0x38;
    s32 i;

    for (i = 0; i < work->count; i++) {
        if (res_eft_model_create(work->models[0], 38, 76) == NULL) {
            eft030_free(self);
            return;
        }
    }
    self->state_0x05++;
    self->flag_0x01 = 1;
    self->area_0x44 = get_now_areano();
    self->timer_0x0C = 0;
    self->field_0x10 = 0;
    if (get_now_mapno() == 5) {
        work->path = eft030_paths[self->area_0x44];
        work->seg_count = eft030_path_counts[self->area_0x44];
    }
    if (work->path == NULL) {
        eft030_state_next(self);
        return;
    }
    for (i = 0; i < work->count; i++) {
        setVector3(&work->models[0]->scale_0x1C, 1.0f, 1.0f, 1.0f);
        work->models[0]->field_0x28 = 0;
        work->models[0]->field_0x2C = 0;
        work->models[0]->field_0x28 = 0;
        work->models[0]->ready = 1;
    }
    eft030_move(self);
}

#pragma fp_contract off
/* 0x8011CEC4 (0x570): Waits, then shows the model at a random point of a random path segment with a random variant,
 * height, spin and scale, and fades it in while it rises. */
extern "C" void eft030_move(_EFT* self)
{
    s32 j;
    s32 seg;
    f32 t;
    f32 rise;
    u8 alpha;
    s32 i;
    _EFT030_WORK* work = (_EFT030_WORK*)self->work_0x38;

    nw4r::math::VEC3 a;
    nw4r::math::VEC3 b;
    _GXColor col = { 0xFF, 0xFF, 0xFF, 0xFF };
    for (i = 0; i < work->count; i++) {
        switch (self->field_0x06) {
        case 0:
            if (--self->timer_0x0C < 0) {
                self->field_0x06++;
                self->field_0x07 = ran_suu(1) % 5;
                self->demo_flag_0x08 = 0;
                self->timer_0x0C = 12;
                switch (self->field_0x07) {
                default:
                    rise = 0.0f;
                    self->field_0x10 = (ran_suu(1) & 0x7FF) - 0x400;
                    work->scale = 1.0f;
                    break;
                case 2:
                    rise = 7300.0f + (ran_suu(1) & 0x3FF);
                    self->field_0x10 = (ran_suu(1) & 0xFFF) - 0x800;
                    work->scale = 1.0f;
                    break;
                case 3:
                    rise = 6000.0f + (ran_suu(1) & 0x3FF) * 3;
                    self->field_0x10 = (ran_suu(1) & 0xFFF) - 0x800;
                    work->scale = 1.0f;
                    break;
                case 4:
                    rise = 7000.0f + (ran_suu(1) & 0x7FF);
                    self->field_0x10 = 0;
                    work->scale = 0.7f + 0.0003f * (ran_suu(1) & 0x3FF);
                    break;
                }
                t = ran_suu(1) / 65535.0f;
                seg = (u8)(ran_suu(1) % work->seg_count) * 2;
                vec_to_mh_vec3(&a, &work->path[seg]);
                vec_to_mh_vec3(&b, &work->path[seg] + 1);
                self->pos_0x18 = *(&(((b - a) * t) + a));
                self->pos_0x18.y += rise;
                setVector3(&work->models[0]->scale_0x1C, work->scale, work->scale, work->scale);
                work->models[0]->field_0x30 = self->field_0x10;
                for (j = 0; j < 10; j++) {
                    if (j == self->field_0x07 * 2 + 1) {
                        work->models[0]->setVisibility(j + 1, 1);
                    } else {
                        work->models[0]->setVisibility(j + 1, 0);
                    }
                }
            }
            break;
        case 1:
            if (self->timer_0x0C < 8) {
                alpha = 255.0f * (self->timer_0x0C / 8.0f);
            } else {
                alpha = 255;
            }
            col.a = alpha;
            work->models[0]->setMatColor(0, (_GXChannelID)4, col, 0);
            if (--self->timer_0x0C <= 0) {
                self->field_0x06 = 0;
                self->timer_0x0C = (ran_suu(1) & 0x3F) + 1;
            } else if (self->timer_0x0C < 11 && self->demo_flag_0x08 == 0) {
                work->models[0]->setVisibility(self->field_0x07 * 2 + 2, 0);
                work->models[0]->setVisibility(self->field_0x07 * 2 + 1, 1);
                self->demo_flag_0x08++;
            }
            work->models[0]->pos_0x04 = self->pos_0x18;
            work->models[0]->move(0);
            eft_res_models_spawn(self, (void**)work->models, 2, 1, 0);
            break;
        }
    }
}

#pragma fp_contract reset

/* 0x8011D434 (0x10): Advances the record's state. */
extern "C" void eft030_state_next(_EFT* self)
{
    self->state_0x05++;
}

/* 0x8011D444 (0x4): Releases the record. */
extern "C" void eft030_free(_EFT* self)
{
    eft_res_slot_release(self);
}
