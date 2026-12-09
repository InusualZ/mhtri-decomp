/* enemy/em_eft_fx_spawn_at.h - the declarations of `em_eft_fx_spawn_at` and `em_eft_fx_spawn_free`, which `enemy/em_eft_fx.cpp` owns (docs/plan.md 6.5
 * rule 2); the signatures are the owner's definitions. */
#ifndef MHTRI_ENEMY_EM_EFT_FX_SPAWN_AT_H
#define MHTRI_ENEMY_EM_EFT_FX_SPAWN_AT_H

#include "types.h"
#include "nw4r/math.h"
#include "ef/cp_vector.h"

#ifdef __cplusplus
extern "C" {
#endif
/* 0x8011D4AC */
void em_eft_fx_spawn_at(struct _ENEMY_WORK*, u32, u32, f32, u32, const nw4r::math::VEC3*);
/* 0x8011D7B0 */
void em_eft_fx_spawn_free(u32, const nw4r::math::VEC3*, const _CP_VECTOR*, f32, u8, u8);
#ifdef __cplusplus
}
#endif

#endif /* MHTRI_ENEMY_EM_EFT_FX_SPAWN_AT_H */
