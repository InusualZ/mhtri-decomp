/*
 * Leaf header (docs/plan.md 6.5 rule 2) for `PSVECSubtract` (0x80050CF4), the SDK vector subtract that `userdata_util.cpp`'s range owns, in the
 * `Vec*` spelling the `ef` draw-strategy units call it with (the owner's full header `userdata_util.h` spells it with `f32*`).
 */
#ifndef MHTRI_USERDATA_UTIL_PSVECSUBTRACT_H
#define MHTRI_USERDATA_UTIL_PSVECSUBTRACT_H

#include "types.h"
#include "nw4r/math.h"

#ifdef __cplusplus
extern "C" {
#endif

void PSVECSubtract(Vec* out, Vec* a, Vec* b);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_USERDATA_UTIL_PSVECSUBTRACT_H */
