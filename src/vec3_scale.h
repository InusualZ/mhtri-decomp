/*
 * Leaf header (docs/plan.md 6.5 rule 2): `vec3_scale` (0x80051EE0, `out = in * scale`), owned by
 * `src/userdata_util.cpp`.  `userdata_util.h` includes this one, so there is one declaration; it is separate so
 * `ef/ef_particlemanager.cpp`, whose local declarations disagree with several of that header's, can reach it.
 */
#ifndef MHTRI_VEC3_SCALE_H
#define MHTRI_VEC3_SCALE_H

#include "types.h"
#include "nw4r/math.h"

#ifdef __cplusplus
extern "C" {
#endif


#ifdef __cplusplus
}
#endif

#endif /* MHTRI_VEC3_SCALE_H */
