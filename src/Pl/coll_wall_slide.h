/* Leaf header (docs/plan.md 6.5 rule 2): `Pl/pl_coll.cpp`'s `coll_wall_slide`, for `lobby/lb_npc.cpp`, `ef/eft018.cpp` and `enemy/em_prog_support.cpp`.
 * C linkage (the map row is a plain name).  GUESS name. */
#ifndef MHTRI_PL_COLL_WALL_SLIDE_H
#define MHTRI_PL_COLL_WALL_SLIDE_H

#include "types.h"
#include "nw4r/math.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 0x8029208C - slides the sphere of `radius` along the move `to` -> `from` over the walls of area `area` (the parameter
 * order follows the definition in `Pl/pl_coll.cpp`), writing the resting point to `pos`. */
s32 coll_wall_slide(VEC3* to, VEC3* from, f32 radius, VEC3* pos, u32 kind, u16 layers, u8 mode, u8 area);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_PL_COLL_WALL_SLIDE_H */
