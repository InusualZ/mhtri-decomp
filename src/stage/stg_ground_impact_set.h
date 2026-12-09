/* stage/stg_ground_impact_set.h - the declarations of `stg_ground_impact_set` and `stg_area_ceiling_get`, which
 * `stage/stg_w.cpp` owns (docs/plan.md 6.5 rule 2); the signatures are the owner's definitions. */
#ifndef MHTRI_STAGE_STG_GROUND_IMPACT_SET_H
#define MHTRI_STAGE_STG_GROUND_IMPACT_SET_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
/* 0x802B0430 */
f32 stg_area_ceiling_get(u8 id);
/* 0x802B43A8 - `origin` is the caller's position (`&self->pos`; the body reads its +0x8 float against the height
 * table), `kind` the effect kind and `flags` the joint-order flags. */
void stg_ground_impact_set(nw4r::math::VEC3* origin, u8 kind, u16 flags);
#ifdef __cplusplus
}
#endif

#endif /* MHTRI_STAGE_STG_GROUND_IMPACT_SET_H */
