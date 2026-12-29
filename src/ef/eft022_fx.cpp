/* ef/eft022_fx.cpp - the eft021 and eft022 effect families.  Each creator takes the 0x48-byte `_EFT` record with a work
 *   block from `eft_res_slot_get`, stamps `+0x03` and installs its hooks: 21 `fn_80115460` (0x25C `_EFT_WORK_B`,
 *   release `fn_80115554`, dispatch `fn_80115664`), 22 `eft022_set` (0x8 `_EFT_WORK_C`, `fn_801164F0`, `fn_8011652C`).
 * RANGE. .text 0x801153D0-0x80116770 (20 functions); extab 0x8000C3F4-0x8000C464, extabindex 0x800264D8-0x80026580,
 *   .data 0x805A0208-0x805A0380, .sdata 0x80791930-0x80791938, .sdata2 0x80796A30-0x80796A60.  Family 20 below
 *   0x801153D0 is `ef/fn_80114E34.cpp`; the eft023/eft024 job machines from 0x80116770 are `ef/eft023_fx.cpp` (their
 *   own `.sdata2` pool repeats this one's constants).
 * FLAGS. `cflags_main`; `#pragma peephole off` over every body (playbook 39).
 *   `#pragma optimization_level 4` scoped to `fn_80115A80` (retail's range-test switch lowering; same size).
 * NAMES. `eft022_set` is the runtime dump's own name; the map has only `fn_` stems for the rest, so plain definitions
 *   are `extern "C"`.
 *   GUESS: `EftModelCallback` and its `Attach` hook (the model object, an ICalcWorldCallback whose table is
 *   0x805A0360; the +0x18 slot runs right after the object is installed on the model).
 *   GUESS: the `.data`/`.sdata` table names (`eft021_offset_tbl` .. `eft021_null_node_name`), from their users.
 * RESIDUALS. None: the unit links byte-identical (Matching).  The tables are defined at the end of the file (a
 *   table defined before its user is addressed through one `...data.0` base, -4 B in `ExecCallbackC`).
 * SHAPES. `fn_801156A0` reads the tint through a `const _GXColor*` local (`color = *tint`), which puts the type byte in r3 and the row pointer in r4 as retail does.
 * SHAPES. `fn_801156A0` adds the matrix translation `z` in place (`m[2][3] += v.z`) after the x and y adds, as retail loads it.
 * SHAPES. The model object is built with placement `new` over `operator new` (no landing pad, as retail), and its
 *   later stores go through `work->objects[i]` (retail reloads it).  Functions are defined in retail's address order.  u8 area stores take `get_now_areano()` uncast (a `(u8)`
 *   cast keeps a `clrlwi` under peephole off); type tests that retail compares signed are `(s32)` casts.
 *   `fn_8011661C` bumps its phase twice (`field_0x07++; field_0x07++;`: one `clrlwi` between the adds) and tests
 *   `--timer <= 0` first.
 * FLAGS. `EftModelCallback::ExecCallbackC` takes a scoped `#pragma fp_contract off` (retail multiplies and adds with `fmuls`/`fadds`;
 *   the `cflags_main` default fuses them into `fmadds`, +56 B against the 744 B target).
 * SHAPES. ExecCallbackC: the `b` table row is read after the node lookup and after the `a` row (`a` is a local, then `b`, then the blend call), as retail loads them;
 *   `k` is `u32`; the `a` table word is read in the `mtx34_blend` call; the half-sums are `(x + y) / 2.0f`; the
 *   three `VEC3` locals are the ones retail constructs (the middle one holds the blended position) and the matrix temporaries are
 *   declared `out`, `ma`, `mb`, `mc`; the scaled column is `m[i][2]`.  Both `ResNode` locals are constructed, but every
 *   lookup goes through the first (`h0`, sp+0x14) as retail addresses it; `h1` (sp+0x10) is constructed and never read (playbook 464).
 * FLAGS. `fn_801156A0` takes a scoped `#pragma optimization_level 4` (932 B, the target size).
 */

#include "ef/eft_res_model_get.h" /* eft_res_model_get (rule 2: the owner's header) */
#include "ef/eft_res_slot_get.h" /* eft_res_slot_get (rule 2: the owner's header) */
#include "ef/eft_res_slot_release.h" /* eft_res_slot_release (rule 2: the owner's header) */
#include "ef/eft_state_flags_set.h" /* eft_state_flags_set (rule 2: the owner's header) */
#include "ef/eft_res_spawn_gate_ck.h" /* eft_res_spawn_gate_ck (rule 2: the owner's header) */
#include "ef/eft_res_models_spawn.h" /* eft_res_models_spawn (rule 2: the owner's header) */
#include "ef/mtx34_trans_get.h" /* mtx34_trans_get (rule 2: the owner's header) */
#include "nw4r/math_types.h" /* nw4r::math::MTX34Zero (rule 2) */
#include "types.h"
#include "nw4r/math.h"
#include "gx.h"
#include "unsplit/unknown.h"
#include "unsplit/enemy.h"
#include "enemy/fn_8012BDF4.h"
#include "sys_mem.h"
#include "Pl/Pl_master_ck.h"
#include "Pl/fn_802693C4.h"
#include "ef/fn_8011722C.h"
#include "g3d/g3d_scnmdlsmpl.h" /* ScnMdlSimple, ICalcWorldCallback (rule 2) */
#include "MSL/new.h" /* the placement `operator new` */
#include "g3d/g3d_calcview.h" /* res_node_mtx_id_get (rule 2) */
#include "g3d/g3d_resnode.h" /* nw4r::g3d::ResNode (rule 2) */
#include "g3d/g3d_resmat.h" /* nw4r::g3d::ResMdl (rule 2) */
#include "unsplit/sound.h"
#include "unsplit/Pl.h"
#include "unsplit/ef.h"
#include "sound/fn_800D7F54.h"
#include "mh3_pad.h" /* VEC3::VEC3() / VEC3::operator= / VEC3(x, y, z) (rule 2) */
#include "userdata_util/mtx.h" /* the matrix helpers */
#include "ef/fn_80114E34_types.h"

/* The engine's own 3-float vector.  It is NOT `nw4r::math::VEC3`: `vec_to_mh_vec3` exists to convert
 * between the two (`nw4r::math::VEC3* dst, Vec* src`), so they are distinct types that happen to share
 * a layout.  `ef.h` carries the canonical copy; this unit views its records locally, so it repeats the
 * type here (docs/plan.md 6.5 rule 1 debt, tracked in the campaign note). size: 0x0C */
typedef struct Vec {
    /* +0x00 */ f32 x;
    /* +0x04 */ f32 y;
    /* +0x08 */ f32 z;
} Vec; /* size: 0x0C */

/* The channel selector `setMatColor` takes; the call sites pass `GX_COLOR0A0` (4). */
enum _GXChannelID {
    GX_COLOR0,
    GX_COLOR1,
    GX_ALPHA0,
    GX_ALPHA1,
    GX_COLOR0A0,
    GX_COLOR1A1,
    GX_COLORZERO,
    GX_ALPHA0A0,
    GX_ALPHA1A1,
    GX_ALPHAZERO
};

/* A model object the eft021 record owns: the world-matrix callback each model runs (its table is `.data`
 * 0x805A0360), its owner and its slot index.  It overrides ExecCallbackC and adds an attach hook at +0x18; the
 * class name and `Attach` are GUESSes.  size: 0x0C (`operator new(0xC)`) */
class EftModelCallback : public nw4r::g3d::ICalcWorldCallback {
public:
    EftModelCallback();
    virtual ~EftModelCallback();
    virtual void ExecCallbackC(nw4r::math::MTX34* pMtxArray, nw4r::g3d::ResMdl mdl,
                               nw4r::g3d::FuncObjCalcWorld* pFuncObj);
    virtual void Attach();

    /* +0x04 */ _EFT* owner_0x04;
    /* +0x08 */ s32 index_0x08;
};

/* The eft021 work block. size: 0x25C */
struct _EFT_WORK_B {
    /* +0x000 */ s32 count;
    /* +0x004 */ MHchar* models[2];
    /* +0x00C */ nw4r::math::MTX34 mtx[2][6];
    /* +0x24C */ void* objects[2];
    /* +0x254 */ s32 joint_num;
    /* +0x258 */ u16 field_0x258;
    /* +0x25A */ u16 field_0x25A;
};

/* The eft022 work block. size: 0x08 */
struct _EFT_WORK_C {
    /* +0x00 */ s32 count;
    /* +0x04 */ nw4r::ef::Effect* effects[1];
};

/* size: 0x148 (lower bound) */

extern "C" void* eft021_pl_create(void*, s32, u8);
extern "C" void* fn_80115460(u8);
extern "C" void fn_80115554(_EFT*);
extern "C" void fn_80115664(_EFT*);
extern "C" void fn_801156A0(_EFT*);
extern "C" void fn_80115A80(_EFT*);
extern "C" void fn_80115FA0(_EFT*);
extern "C" void fn_80115FB0(_EFT*);
extern "C" void eft022_spawn(void*, nw4r::math::VEC3*, u8);
extern "C" void fn_801164F0(_EFT*);
extern "C" void fn_8011652C(_EFT*);
extern "C" void fn_80116568(_EFT*);
extern "C" void fn_8011661C(_EFT*);
extern "C" void fn_8011675C(_EFT*);
extern "C" void fn_8011676C(_EFT*);

/* The library entry points, declared by their map spelling (a mangled callee is not evidence of a
 * C++ unit; only a mangled definition is). */


extern "C" void mtx34_copy(void* dst, void* src);

extern "C" void screen_fade_start(s32 a);
extern "C" void screen_fade_ease(void);
extern "C" void res_node_assign(void* ctx, void* val);
extern "C" s32 res_node_get_id(void* ctx);
extern "C" u32 res_node_is_valid(void* ctx);
extern "C" void mtx34_blend(void* out, void* a, void* b, f32 wa, f32 wb, u8 keep_unit);

extern "C" u32 get_joint_num__6MHcharFv(void* chr);
extern "C" void setVisibility__6MHcharFUlb(void* chr, u32 joint, u32 visible);
extern "C" void setMatColor__6MHcharFUl12_GXChannelID8_GXColorb(void* chr, u32 idx,
                                                                _GXChannelID channel,
                                                                _GXColor color, u32 keep);
extern "C" void move2__6MHcharFPQ34nw4r4math5MTX34Us(void* chr, nw4r::math::MTX34* m, u16 a);

/* The unit's `.data` and `.sdata` tables, defined at the end of the file: retail addresses each one with its own
 * `lis`/`addi` pair, which MWCC does only for an object not yet defined at the use. */
extern nw4r::math::_VEC3 eft021_offset_tbl[5];
extern f32 eft021_scale_z_tbl[5];
extern _GXColor eft021_tint_tbl[5];
extern _GXColor eft021_fade_color_tbl[3];
extern nw4r::math::_VEC2 eft021_blend_weight_tbl[8];
extern nw4r::math::_VEC3 eft021_pos_weight_tbl[6];
extern nw4r::math::_VEC3* eft021_pos_weight_ptr_tbl[12];
extern nw4r::math::_VEC2* eft021_blend_weight_ptr_tbl[12];
extern char eft021_null_node_name[8];


#pragma peephole off

/* Creates the actor's eft021 record and seeds its work block. */
extern "C" void* eft021_pl_create(void* source, s32 timer, u8 type)
{
    _EFT* effect;
    _EFT_WORK_B* work;

    effect = (_EFT*)fn_80115460(type);
    if (effect == 0) {
        return 0;
    }
    work = (_EFT_WORK_B*)effect->work_0x38;
    work->field_0x258 = Get_motion_no((_PLW*)source);
    work->field_0x25A = 0xFFFF;
    effect->source_0x30 = source;
    effect->area_0x44 = ((_PLW*)source)->area_0x16;
    effect->timer_0x0C = timer;
    return effect;
}

/* Creates the eft021 record: one or two models, each with its own effect object. */
extern "C" void* fn_80115460(u8 type)
{
    _EFT* effect;
    _EFT_WORK_B* work;
    s32 i;

    effect = (_EFT*)eft_res_slot_get(0x25C);
    if (effect == 0) {
        return 0;
    }
    effect->type_0x02 = type;
    effect->release_0x40 = fn_80115554;
    work = (_EFT_WORK_B*)effect->work_0x38;
    if (type != 2) {
        work->count = 1;
    } else {
        work->count = 2;
    }
    for (i = 0; i < work->count; i++) {
        work->objects[i] = 0;
        work->models[i] = (MHchar*)eft_res_model_get();
        if (work->models[i] == 0) {
            eft_res_slot_release(effect);
            return 0;
        }
    }
    effect->field_0x03 = 21;
    eft_state_flags_set(effect, 1, 0);
    effect->dispatch_0x34 = fn_80115664;
    return effect;
}

/* Releases the eft021 record's models and effect objects. */
extern "C" void fn_80115554(_EFT* self)
{
    s32 i;
    s32 j;
    _EFT_WORK_B* work;
    EftModelCallback* object;

    work = (_EFT_WORK_B*)self->work_0x38;
    eft_res_models_release((void**)work->models, work->count);
    for (i = 0; i < work->count; i++) {
        for (j = 0; j < 6; j++) {
            nw4r::math::MTX34Zero(&work->mtx[i][j]);
        }
        object = (EftModelCallback*)work->objects[i];
        delete object;
    }
    work->count = 0;
    work->field_0x258 = 0;
    work->field_0x25A = 0;
}

/* 0x80115608 (0x5C): Destroys the model callback through the world-callback base (called out of line). */
#pragma dont_inline on
EftModelCallback::~EftModelCallback()
{
}
#pragma dont_inline reset

/* Runs the state handler the eft021 record's `state_0x05` selects. */
extern "C" void fn_80115664(_EFT* self)
{
    switch (self->state_0x05) {
    case 0:
        return fn_801156A0(self);
    case 1:
        return fn_80115A80(self);
    case 2:
        return fn_80115FA0(self);
    case 3:
        return fn_80115FB0(self);
    }
}

/* ---------------------------------------------------------------------------------------------------
 * eft022 (fn_801164F0 release, fn_8011652C dispatch)
 * ------------------------------------------------------------------------------------------------- */

#pragma push
#pragma optimization_level 4
/* Moves the eft021 record's models and tints them from the shared key tables. */
extern "C" void fn_801156A0(_EFT* self)
{
    nw4r::math::VEC3 v;
    nw4r::math::MTX34 mtx;
    _EFT_WORK_B* work;
    EftModelCallback* obj;
    _GXColor color;
    s32 i;
    s32 j;
    _PLW* plw;

    work = (_EFT_WORK_B*)self->work_0x38;
    self->state_0x05++;
    for (i = 0; i < work->count; i++) {
        if (res_eft_model_create(work->models[i], 8, 0xC) == 0) {
            fn_80115FB0(self);
            return;
        }
    }
    switch (self->type_0x02) {
    case 0:
        plw = (_PLW*)self->source_0x30;
        setVisibility__6MHcharFUlb(work->models[0], 1, 1);
        setVisibility__6MHcharFUlb(work->models[0], 2, 0);
        mhchar_joint_mtx_get(&plw->physics_0x13C->chr_0x04, 7, &work->mtx[0][0]);
        self->field_0x24 = (s32)plw->param_0x54;
        self->field_0x28 = (s32)plw->field_0x058;
        self->field_0x2C = (s32)plw->rot_z_0x5C;
        break;
    case 1:
    case 3:
    case 4:
        plw = (_PLW*)self->source_0x30;
        setVisibility__6MHcharFUlb(work->models[0], 1, 0);
        setVisibility__6MHcharFUlb(work->models[0], 2, 1);
        mhchar_joint_mtx_get(&plw->physics_0x13C->chr_0x04, 7, &work->mtx[0][0]);
        self->field_0x24 = (s32)plw->param_0x54;
        self->field_0x28 = (s32)plw->field_0x058;
        self->field_0x2C = (s32)plw->rot_z_0x5C;
        break;
    default:
        fn_80115FB0(self);
        return;
    }
    for (i = 0; i < work->count; i++) {
        obj = (EftModelCallback*)operator new(sizeof(EftModelCallback));
        new (obj) EftModelCallback;
        if (obj == 0) {
            fn_80115FB0(self);
            return;
        }
        work->objects[i] = obj;
        ((EftModelCallback*)work->objects[i])->owner_0x04 = self;
        ((EftModelCallback*)work->objects[i])->index_0x08 = i;
        ((nw4r::g3d::ScnMdlSimple*)work->models[i]->field_0x118)->SetCalcWorldCallback(
            (EftModelCallback*)work->objects[i]);
        ((EftModelCallback*)work->objects[i])->Attach();
        work->models[i]->field_0x40 = 0;
        work->joint_num = get_joint_num__6MHcharFv(work->models[i]);
        vec_to_mh_vec3(&v, (Vec*)&eft021_offset_tbl[self->type_0x02]);
        if (i == 1) {
            v.x *= -1.0f;
        }
        mulVecMat(&v, &work->mtx[i][0]);
        work->mtx[i][0].m[0][3] += v.x;
        work->mtx[i][0].m[1][3] += v.y;
        work->mtx[i][0].m[2][3] += v.z;
        mtx34_trans_get(&work->mtx[i][0], &self->pos_0x18);
        work->models[i]->pos_0x04 = self->pos_0x18;
        work->models[i]->field_0x28 = self->field_0x24;
        work->models[i]->field_0x2C = self->field_0x28;
        work->models[i]->field_0x30 = self->field_0x2C;
        const _GXColor* tint = &eft021_tint_tbl[self->type_0x02];
        color = *tint;
        switch (self->type_0x02) {
        case 0:
            setMatColor__6MHcharFUl12_GXChannelID8_GXColorb(work->models[i], 0, GX_COLOR0A0, color, 0);
            break;
        case 1:
        case 3:
        case 4:
            setMatColor__6MHcharFUl12_GXChannelID8_GXColorb(work->models[i], 1, GX_COLOR0A0, color, 0);
            break;
        }
        for (j = 0; j < 5; j++) {
            mtx34_copy(&work->mtx[i][j + 1], &work->mtx[i][j]);
        }
    }
}
#pragma pop

/* 0x80115A44 (0x3C): Constructs the model callback: the world-callback base, then this class's table. */
EftModelCallback::EftModelCallback()
{
}

/* Moves the eft021 record's models through their pose animation. */
#pragma push
#pragma optimization_level 4
extern "C" void fn_80115A80(_EFT* self)
{
    _PLW* plw;
    s32 moved;
    s32 i;
    _EFT_WORK_B* work;
    s32 j;
    u16 motion;
    s8 r;
    _GXColor color;
    s16 t;
    f32 f0;
    f32 f1;

    nw4r::math::VEC3 v;
    nw4r::math::MTX34 mtx;
    work = (_EFT_WORK_B*)self->work_0x38;
    if (self->type_0x02 != 2) {
        plw = (_PLW*)self->source_0x30;
        if (plw != 0) {
            self->type_0x02 = plw->field_0x65E;
            self->area_0x44 = plw->area_0x16;
        }
    }
    self->timer_0x0C = 0;
    for (i = 0; i < work->count; i++) {
        if ((u32)(self->type_0x02 - 3) <= 1U) {
            if (eft_res_spawn_gate_ck(self, 0) == 0) {
                self->flag_0x01 = 0;
                self->state_0x05++;
                return;
            }
            plw = (_PLW*)self->source_0x30;
            r = pl_stagger_level_get(plw);
            if (r == 0) {
                t = plw->field_0x384;
                if (t < 0x3C) {
                    f0 = 0.0f;
                } else {
                    f0 = (f32)(t - 0x3C) / 60.0f;
                }
                if (f0 > 1.0f) {
                    f0 = 1.0f;
                }
                color.r = 0xFF;
                color.g = 0xFF - (s32)(204.0f * f0);
                color.b = 0xFF - (s32)(204.0f * f0);
                if (t < 0x14) {
                    f1 = 0.0f;
                } else {
                    f1 = (f32)(t - 0x14) / 20.0f;
                }
                if (f1 > 1.0f) {
                    f1 = 1.0f;
                }
                color.a = (u8)(255.0f * f1);
            } else {
                color = eft021_fade_color_tbl[(s8)(r - 1)];
            }
            setMatColor__6MHcharFUl12_GXChannelID8_GXColorb(work->models[i], 1, GX_COLOR0A0, color, 0);
        }
        if (eft_res_spawn_gate_ck(self, 0) == 0) {
            self->flag_0x01 = 0;
            self->state_0x05++;
            return;
        }
        plw = (_PLW*)self->source_0x30;
        switch (plw->field_0x65E) {
        case 0:
            setVisibility__6MHcharFUlb(work->models[0], 1, 1);
            setVisibility__6MHcharFUlb(work->models[0], 2, 0);
            break;
        case 1:
        case 3:
        case 4:
            setVisibility__6MHcharFUlb(work->models[0], 1, 0);
            setVisibility__6MHcharFUlb(work->models[0], 2, 1);
            break;
        }
        motion = Get_motion_no(plw);
        if (plw->field_0x662 <= 0 || (plw->field_0x664 != motion && plw->field_0x666 != motion)) {
            moved = 0;
            mhchar_joint_mtx_get(&plw->physics_0x13C->chr_0x04, 7, &work->mtx[i][0]);
            for (j = 0; j < 5; j++) {
                mtx34_copy(&work->mtx[i][j + 1], &work->mtx[i][j]);
            }
        } else {
            moved = 1;
        }
        for (j = 5; j > 0; j--) {
            mtx34_copy(&work->mtx[i][j], &work->mtx[i][j - 1]);
        }
        mhchar_joint_mtx_get(&plw->physics_0x13C->chr_0x04, 7, &work->mtx[i][0]);
        self->flag_0x01 = plw->field_0x001;
        self->field_0x24 = (s32)plw->param_0x54;
        self->field_0x28 = (s32)plw->field_0x058;
        self->field_0x2C = (s32)plw->rot_z_0x5C;
        vec_to_mh_vec3(&v, (Vec*)&eft021_offset_tbl[self->type_0x02]);
        if (i == 1) {
            v.x *= -1.0f;
        }
        mulVecMat(&v, &work->mtx[i][0]);
        work->mtx[i][0].m[0][3] += v.x;
        work->mtx[i][0].m[1][3] += v.y;
        work->mtx[i][0].m[2][3] += v.z;
        mtx34_trans_get(&work->mtx[i][0], &self->pos_0x18);
        work->models[i]->pos_0x04 = self->pos_0x18;
        work->models[i]->field_0x28 = self->field_0x24;
        work->models[i]->field_0x2C = self->field_0x28;
        work->models[i]->field_0x30 = self->field_0x2C;
        move2__6MHcharFPQ34nw4r4math5MTX34Us(work->models[i], &work->mtx[i][0], 0);
        if (moved == 1U) {
            eft_res_models_spawn(self, (void**)&work->models[i], 2, 1, NULL);
        }
    }
}
#pragma pop

/* Bumps the record's `state_0x05` state index. */
extern "C" void fn_80115FA0(_EFT* self)
{
    self->state_0x05++;
}

/* Releases the eft021 record: the family-21 state-3 step. */
extern "C" void fn_80115FB0(_EFT* self)
{
    eft_res_slot_release(self);
}

/* Releases the eft021 model's texture handles. */
void EftModelCallback::Attach()
{
    EftModelCallback* obj = this;
    nw4r::g3d::ResNode h((void*)0);
    _EFT* effect = obj->owner_0x04;
    s32 id;
    s32 i;
    _EFT_WORK_B* work = (_EFT_WORK_B*)effect->work_0x38;

    for (i = 0; i < work->count; i++) {
        s32 handle = work->models[i]->field_0x118;
        ((nw4r::g3d::ScnMdlSimple*)handle)->EnableScnMdlCallbackTiming((nw4r::g3d::ScnObj::Timing)4);
        id = (s32)reinterpret_cast<const nw4r::g3d::ResMdl*>(&work->models[i]->field_0x114)->GetResNode((const char*)eft021_null_node_name).mpData;
        res_node_assign(&h, &id);
        if (res_node_is_valid(&h) == 1U) {
            ((nw4r::g3d::ScnMdlSimple*)handle)->SetCalcWorldNodeID(res_node_get_id(&h));
        }
    }
}

#pragma push
#pragma fp_contract off
/* Places one eft021 model's pose from the shared offset tables. */
void EftModelCallback::ExecCallbackC(nw4r::math::MTX34* mtx_arr, nw4r::g3d::ResMdl mdl,
                                     nw4r::g3d::FuncObjCalcWorld* pFuncObj)
{
    EftModelCallback* obj = this;
    _EFT* effect;
    _EFT_WORK_B* work;
    s32 group;
    s32 inner;
    u32 k;
    nw4r::math::MTX34* src;
    nw4r::math::MTX34* dst;
    nw4r::math::_VEC3* b;

    effect = obj->owner_0x04;
    work = (_EFT_WORK_B*)effect->work_0x38;
    nw4r::math::VEC3 scratch0;
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 scratch2;
    nw4r::math::MTX34 out;
    nw4r::math::MTX34 ma;
    nw4r::math::MTX34 mb;
    nw4r::math::MTX34 mc;
    nw4r::g3d::ResNode h0((void*)0);
    nw4r::g3d::ResNode h1((void*)0);
    s32 id0;
    s32 id1;
    src = &work->mtx[obj->index_0x08][0];
    id0 = (s32)mdl.GetResNode((u32)3).mpData;
    res_node_assign(&h0, &id0);
    copyMat33(&mtx_arr[res_node_mtx_id_get(&h0)], src);
    k = 4;
    for (group = 0; group < 4; group++) {
        mtx34_copy(&ma, &src[group]);
        mtx34_copy(&mb, &src[group + 1]);
        mtx34_copy(&mc, &src[group + 2]);
        for (inner = 0; inner < 6; inner++) {
            id1 = (s32)mdl.GetResNode((u32)k).mpData;
            res_node_assign(&h0, &id1);
            dst = &mtx_arr[res_node_mtx_id_get(&h0)];
            nw4r::math::_VEC2* a = eft021_blend_weight_ptr_tbl[inner];
            b = eft021_pos_weight_ptr_tbl[inner];
            mtx34_blend(&out, &ma, &mb, a->x, a->y, 1);
            out.m[0][2] *= eft021_scale_z_tbl[effect->type_0x02];
            out.m[1][2] *= eft021_scale_z_tbl[effect->type_0x02];
            out.m[2][2] *= eft021_scale_z_tbl[effect->type_0x02];
            pos.x = b->z * ((mb.m[0][3] + mc.m[0][3]) / 2.0f) +
                 (b->x * ((ma.m[0][3] + mb.m[0][3]) / 2.0f) + mb.m[0][3] * b->y);
            pos.y = b->z * ((mb.m[1][3] + mc.m[1][3]) / 2.0f) +
                 (b->x * ((ma.m[1][3] + mb.m[1][3]) / 2.0f) + mb.m[1][3] * b->y);
            pos.z = b->z * ((mb.m[2][3] + mc.m[2][3]) / 2.0f) +
                 (b->x * ((ma.m[2][3] + mb.m[2][3]) / 2.0f) + mb.m[2][3] * b->y);
            
            out.m[0][3] = pos.x;
            out.m[1][3] = pos.y;
            out.m[2][3] = pos.z;
            mtx34_copy(dst, &out);
            k++;
            if (k >= 0x1B) {
                return;
            }
        }
    }
}

#pragma pop

/* Creates the effect's eft022 record at the current area. */
void eft022_set(nw4r::math::VEC3* pos, u8 area)
{
    _EFT* effect;
    _EFT_WORK_C* work;

    if ((u8)area != (u8)get_now_areano()) {
        return;
    }
    effect = (_EFT*)eft_res_slot_get(8);
    if (effect == 0) {
        return;
    }
    work = (_EFT_WORK_C*)effect->work_0x38;
    work->count = 1;
    effect->release_0x40 = fn_801164F0;
    effect->field_0x03 = 22;
    effect->area_0x44 = area;
    effect->pos_0x18 = *pos;
    effect->type_0x02 = 0;
    effect->timer_0x0C = 0;
    effect->flag_0x01 = 1;
    eft_state_flags_set(effect, 0, 0);
    effect->dispatch_0x34 = fn_8011652C;
}

/* Creates the effect's eft022 record for an actor. */
extern "C" void eft022_spawn(void* source, nw4r::math::VEC3* pos, u8 area)
{
    _EFT* effect;
    _EFT_WORK_C* work;

    if ((u8)area != (u8)get_now_areano()) {
        return;
    }
    effect = (_EFT*)eft_res_slot_get(8);
    if (effect == 0) {
        return;
    }
    work = (_EFT_WORK_C*)effect->work_0x38;
    work->count = 1;
    effect->release_0x40 = fn_801164F0;
    effect->field_0x03 = 22;
    effect->area_0x44 = area;
    effect->pos_0x18 = *pos;
    effect->type_0x02 = 1;
    effect->timer_0x0C = 0;
    effect->flag_0x01 = 1;
    effect->source_0x30 = source;
    eft_state_flags_set(effect, 0, 0);
    effect->dispatch_0x34 = fn_8011652C;
}

/* Frees an eft022 record once the effect is gone. */
extern "C" void fn_801164F0(_EFT* self)
{
    _EFT_WORK_C* work = (_EFT_WORK_C*)self->work_0x38;

    push_eft_effect_heap_num(work->effects, work->count);
    work->count = 0;
}

/* Runs the state handler the eft022 record's `state_0x05` selects. */
extern "C" void fn_8011652C(_EFT* self)
{
    switch (self->state_0x05) {
    case 0:
        return fn_80116568(self);
    case 1:
        return fn_8011661C(self);
    case 2:
        return fn_8011675C(self);
    case 3:
        return fn_8011676C(self);
    }
}

/* Spawns the record's effect and hands its position to the enemy it belongs to. */
extern "C" void fn_80116568(_EFT* self)
{
    _EFT_WORK_C* work = (_EFT_WORK_C*)self->work_0x38;
    _ENEMY_WORK* enemy;

    self->state_0x05++;
    work->effects[0] = res_eft_create(0x2D, 7, 0);
    if (work->effects[0] == 0) {
        fn_8011676C(self);
        return;
    }
    SetRootMtxTrans(work->effects[0], &self->pos_0x18);
    fn_8011661C(self);
    if ((s32)self->type_0x02 != 1) {
        fn_800DA864(&self->pos_0x18);
        return;
    }
    enemy = (_ENEMY_WORK*)self->source_0x30;
    if (em_work_die_ck(enemy) == 0) {
        fn_800DCB18(enemy->field_0xB14, &self->pos_0x18);
    }
}

/* Advances the eft022 record's timer through its four substates. */
extern "C" void fn_8011661C(_EFT* self)
{
    _EFT_WORK_C* work = (_EFT_WORK_C*)self->work_0x38;

    if (effect_move(work->effects[0]) == 1) {
        eft_res_models_spawn(self, (void**)&work->effects[0], 1, work->count, NULL);
    }
    switch (self->field_0x07) {
    case 0:
        if (++self->timer_0x0C >= 0x18) {
            self->timer_0x0C = 5;
            screen_fade_start(1);
            self->field_0x07++;
            self->field_0x07++;
        }
        break;
    case 1:
        self->field_0x07++;
        break;
    case 2:
        if (--self->timer_0x0C <= 0) {
            self->timer_0x0C = 0x5A;
            screen_fade_start(2);
            self->field_0x07++;
        } else {
            screen_fade_ease();
        }
        break;
    case 3:
        if (--self->timer_0x0C <= 0) {
            self->flag_0x01 = 0;
            self->state_0x05++;
            self->field_0x06 = 0;
            self->field_0x07 = 0;
        } else {
            screen_fade_ease();
        }
        break;
    }
}

/* Bumps the eft022 record's `state_0x05` state index. */
extern "C" void fn_8011675C(_EFT* self)
{
    self->state_0x05++;
}

/* Releases the eft022 record: the family-22 state-3 step. */
extern "C" void fn_8011676C(_EFT* self)
{
    eft_res_slot_release(self);
}

/* The unit's `.data` (0x805A0208-0x805A0360, before the callback table) and `.sdata`, in retail's order. */

/* Per-type model offset, added through the placement matrix (`fn_80115460`, `fn_80115A80`). */
nw4r::math::_VEC3 eft021_offset_tbl[5] = {
    {0.0f, 0.0f, 90.0f}, {0.0f, 0.0f, 14.0f}, {-35.0f, 30.0f, 115.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f},
};
/* Per-type scale of the matrices' third column (`ExecCallbackC`). */
f32 eft021_scale_z_tbl[5] = {1.0f, 1.0f, 1.0f, 2.7f, 2.7f};
/* Per-type material tint (`fn_80115460`). */
_GXColor eft021_tint_tbl[5] = {
    {0x1F, 0x00, 0x00, 0xFF}, {0xFF, 0xFF, 0xFF, 0xCF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF},
    {0xFF, 0x33, 0x33, 0xFF},
};
/* The three fade colours `fn_801156A0` steps through. */
_GXColor eft021_fade_color_tbl[3] = {{0xBA, 0x5C, 0x64, 0xFF}, {0xFF, 0x67, 0x14, 0xFF}, {0xFF, 0x00, 0x00, 0xFF}};
/* The joint-blend weight pairs `ExecCallbackC` hands to `mtx34_blend`. */
nw4r::math::_VEC2 eft021_blend_weight_tbl[8] = {
    {1.0f, 0.0f},         {0.83334f, 0.16666f},     {0.66666996f, 0.33333f}, {0.5f, 0.5f},
    {0.33332998f, 0.66667f}, {0.16667002f, 0.83333f}, {1.0f, 0.0f},          {0.5f, 0.5f},
};
/* The position weights `ExecCallbackC` mixes the three joint translations with. */
nw4r::math::_VEC3 eft021_pos_weight_tbl[6] = {
    {1.0f, 0.0f, 0.0f},
    {0.69445556f, 0.27776888f, 0.027775554f},
    {0.44444883f, 0.4444422f, 0.11110889f},
    {0.25f, 0.5f, 0.25f},
    {0.11110887f, 0.4444422f, 0.44444892f},
    {0.027778897f, 0.27778226f, 0.6944389f},
};
/* Per-step views of the two tables (twelve slots, eight used). */
nw4r::math::_VEC3* eft021_pos_weight_ptr_tbl[12] = {
    &eft021_pos_weight_tbl[0], &eft021_pos_weight_tbl[1], &eft021_pos_weight_tbl[2], &eft021_pos_weight_tbl[3],
    &eft021_pos_weight_tbl[4], &eft021_pos_weight_tbl[5], &eft021_pos_weight_tbl[0], &eft021_pos_weight_tbl[1],
};
nw4r::math::_VEC2* eft021_blend_weight_ptr_tbl[12] = {
    &eft021_blend_weight_tbl[0], &eft021_blend_weight_tbl[1], &eft021_blend_weight_tbl[2], &eft021_blend_weight_tbl[3],
    &eft021_blend_weight_tbl[4], &eft021_blend_weight_tbl[5], &eft021_blend_weight_tbl[6], &eft021_blend_weight_tbl[7],
};

/* The node `fn_80115A80` looks up on each model (`.sdata`). */
char eft021_null_node_name[8] = "Null1_1";
