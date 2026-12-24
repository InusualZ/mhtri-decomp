/* ef/fn_80105314.h - the declarations of `ef/fn_80105314.cpp`'s symbols the enemy/effect units call (docs/plan.md
 * 6.5 rule 2), with the callers' `void*` views of the record and the position (the same pointer registers). */
#ifndef MHTRI_EF_FN_80105314_H
#define MHTRI_EF_FN_80105314_H

#include "types.h"
#include "nw4r/math.h"

struct _ENEMY_WORK;

#ifdef __cplusplus
extern "C" {
#endif

/* The per-frame handler of the enemy-effect controller (state 0 of `eft009`'s dispatcher). */
/* untyped: a caller-owned payload (the effect record the eft009/em_hit_eft_step dispatchers pass under their own views) */
void eft_em_effects_move(void* self);

/* `state_0x05++` and the destroy hook of the same controller. */
void fn_80105550(void* self);
void fn_80105560(void* self);

/* The enemy effect setter (position, scale, trailing id) and the id-only setter. */
void eft_em_attach_set(void* self, u32 a, void* v, f32 scale, u32 id);
void eft013_em_set(void* self, u32 a);
/* 0x8010562C - this unit's joint-effect spawner: r3 (`self`), r4/r5 two scalars, r6 the `VEC3*` and f1 the scale
 * (`enemy/em009_act.cpp` calls it). */
void eft_spawn_type10(struct _ENEMY_WORK* self, u32 type, u32 a, nw4r::math::VEC3* b, f32 scale);
/* 0x80106694 - the second spawner of the same band: r3 (`self`), r4 the `VEC3*`, r5 a byte kind and f1 the scale
 * (`enemy/em009_act.cpp` calls it). */
void eft_spawn_type11(struct _ENEMY_WORK* self, nw4r::math::VEC3* pos, u32 kind, f32 scale);
/* 0x801057FC / 0x80105844 - spawns the effect type in the low byte of `type` at joint `joint` and `pos`: with a
 * scale and the trailing id stored at +0x24, and with a scale of 1.0 and a zero id. */
void eft013_spawn_id(struct _ENEMY_WORK* self, u32 type, u32 joint, nw4r::math::VEC3* pos, f32 scale, u32 id);
void eft013_spawn(struct _ENEMY_WORK* self, u32 type, u32 joint, nw4r::math::VEC3* pos);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_EF_FN_80105314_H */
