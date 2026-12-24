/* g3d/g3d_resanmchr.h - the cross-unit declarations of `g3d/g3d_resanmchr.cpp`. */
#ifndef MHTRI_G3D_G3D_RESANMCHR_H
#define MHTRI_G3D_G3D_RESANMCHR_H

#include "types.h"
#include "nw4r/math.h"

struct _ENEMY_WORK;

#ifdef __cplusplus
extern "C" {
#endif

/* 0x8008EE68 - the caller's 3x3 rotation times the joint's world matrix. */
void anm_chr_result_rot_mul(void* arg0, const nw4r::math::MTX33* rot);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_G3D_G3D_RESANMCHR_H */
