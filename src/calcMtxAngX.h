/* calcMtxAngX.h - leaf header (docs/plan.md 6.5 rule 2) for `calcMtxAngX`, which `userdata_util.cpp` owns, with the
 * owner's signature. */
#ifndef MHTRI_CALCMTXANGX_H
#define MHTRI_CALCMTXANGX_H

#include "types.h"
#include "nw4r/math.h"

#ifdef __cplusplus
extern "C" {
#endif
/* 0x80050DE4 (0x7C): the 16-bit pitch angle of the matrix's Z axis. */
u32 calcMtxAngX(Mtx34*);
#ifdef __cplusplus
}
#endif

#endif /* MHTRI_CALCMTXANGX_H */
