/*
 * nw4r/math_geometry.cpp - nw4r::math's axis-aligned box transform and the frustum-box test.
 * RANGE. .text 0x805016D0-0x80501A4C (2 functions); .sdata2 0x8079D4E0-0x8079D4E8 (0.0f and the pool's padding).
 * RANGE. The edges with the neighbouring nw4r files (math_types .. ut_LockedCache, 0x805012C4-0x80502828) are the
 *   namespace/class runs in link order; each file pools its own `.sdata2` constants (0.0f once per file).
 * FLAGS. the `nw4r` lib block: GC/3.0a5.2 with `cflags_nw4r` (`cflags_os` + `-fp_contract off`); evidence in docs/nw4r.md.
 * NAMES. File from NW4R's math_geometry.cpp (AABB, Frustum). GUESS from the nw4r source, read off the bodies:
 *   AABB::Set (Set__Q34nw4r4math4AABBFPCQ34nw4r4math4AABBPCQ34nw4r4math5MTX34) and Frustum::IntersectAABB_Ex (IntersectAABB_Ex__Q34nw4r4math7FrustumCFPCQ34nw4r4math4AABB).
 * SHAPES. AABB::Set declares its locals by row pair and swaps through the `swapT` template, after
 *   github.com/ACreTeam/cf-decomp (CC0) ecef279ab1d5 `src/lib/nw4r/math/math_geometry.cpp`;
 *   VEC3Dot declares byz before ax, which colours
 *   Frustum::IntersectAABB_Ex's two dot products as retail.
 */

#include "nw4r/math.h"
#include "nw4r/math_geometry.h"

namespace nw4r {
namespace math {

/* The dot product of two vectors in paired singles. */
inline f32 VEC3Dot(register const _VEC3* a, register const _VEC3* b) {
    register f32 res;
    register f32 yz;
    register f32 byz;
    register f32 ax;
    register f32 bx;

    asm {
        psq_l yz, 4(a), 0, 0
        psq_l byz, 4(b), 0, 0
        psq_l ax, 0(a), 1, 0
        ps_mul yz, yz, byz
        psq_l bx, 0(b), 1, 0
        ps_madd byz, ax, bx, yz
        ps_sum0 res, byz, yz, yz
    }
    return res;
}

/* The signed distance of `p` from the plane. */
inline f32 PLANE::Test(const _VEC3& p) const {
    return d + VEC3Dot(&N, &p);
}

/* Exchanges two values. */
template <class T> inline void swapT(T& a, T& b) {
    T t = a;
    a = b;
    b = t;
}

/* 0x805016D0 (0x1D8): sets this box to the axis-aligned bounds of `box` transformed by `mtx`. */
void AABB::Set(const AABB* box, const MTX34* mtx) {
    f32 x0, y0, z0;
    f32 x1, y1, z1;
    f32 a0, a1;
    f32 b0, b1;

    x0 = mtx->m[0][0] * box->min.x + mtx->m[0][3];
    x1 = mtx->m[0][0] * box->max.x + mtx->m[0][3];

    a0 = mtx->m[0][1] * box->min.y;
    a1 = mtx->m[0][1] * box->max.y;

    b0 = mtx->m[0][2] * box->min.z;
    b1 = mtx->m[0][2] * box->max.z;

    if (x0 > x1) {
        swapT(x0, x1);
    }

    if (a0 < a1) {
        x0 += a0;
        x1 += a1;
    } else {
        x0 += a1;
        x1 += a0;
    }

    if (b0 < b1) {
        x0 += b0;
        x1 += b1;
    } else {
        x0 += b1;
        x1 += b0;
    }

    y0 = mtx->m[1][0] * box->min.x + mtx->m[1][3];
    y1 = mtx->m[1][0] * box->max.x + mtx->m[1][3];

    a0 = mtx->m[1][1] * box->min.y;
    a1 = mtx->m[1][1] * box->max.y;

    b0 = mtx->m[1][2] * box->min.z;
    b1 = mtx->m[1][2] * box->max.z;

    if (y0 > y1) {
        swapT(y0, y1);
    }

    if (a0 < a1) {
        y0 += a0;
        y1 += a1;
    } else {
        y0 += a1;
        y1 += a0;
    }

    if (b0 < b1) {
        y0 += b0;
        y1 += b1;
    } else {
        y0 += b1;
        y1 += b0;
    }

    z0 = mtx->m[2][0] * box->min.x + mtx->m[2][3];
    z1 = mtx->m[2][0] * box->max.x + mtx->m[2][3];

    a0 = mtx->m[2][1] * box->min.y;
    a1 = mtx->m[2][1] * box->max.y;

    b0 = mtx->m[2][2] * box->min.z;
    b1 = mtx->m[2][2] * box->max.z;

    if (z0 > z1) {
        swapT(z0, z1);
    }

    if (a0 < a1) {
        z0 += a0;
        z1 += a1;
    } else {
        z0 += a1;
        z1 += a0;
    }

    if (b0 < b1) {
        z0 += b0;
        z1 += b1;
    } else {
        z0 += b1;
        z1 += b0;
    }

    min.x = x0;
    min.y = y0;
    min.z = z0;

    max.x = x1;
    max.y = y1;
    max.z = z1;
}

/* Whether two axis-aligned boxes overlap. */
static inline bool IntersectAABB(const AABB* a, const AABB* b) {
    if (a->min.x > b->max.x || b->min.x > a->max.x || a->min.y > b->max.y || b->min.y > a->max.y ||
        a->min.z > b->max.z || b->min.z > a->max.z) {
        return false;
    }
    return true;
}

/* 0x805018A8 (0x1A4): classifies `box` against the frustum: 0 outside, 1 inside, 2 crossing a plane. */
int Frustum::IntersectAABB_Ex(const AABB* box) const {
    int result;
    int i;

    if (!IntersectAABB(box, &this->box)) {
        return 0;
    }

    result = 1;
    for (i = 0; i < 6; i++) {
        _VEC3 nearPt;
        _VEC3 farPt;

        if (planes[i].N.x >= 0.0f) {
            nearPt.x = box->min.x;
            farPt.x = box->max.x;
        } else {
            nearPt.x = box->max.x;
            farPt.x = box->min.x;
        }
        if (planes[i].N.y >= 0.0f) {
            nearPt.y = box->min.y;
            farPt.y = box->max.y;
        } else {
            nearPt.y = box->max.y;
            farPt.y = box->min.y;
        }
        if (planes[i].N.z >= 0.0f) {
            nearPt.z = box->min.z;
            farPt.z = box->max.z;
        } else {
            nearPt.z = box->max.z;
            farPt.z = box->min.z;
        }

        if (planes[i].Test(nearPt) > 0.0f) {
            return 0;
        }
        if (planes[i].Test(farPt) > 0.0f) {
            result = 2;
        }
    }
    return result;
}

}  // namespace math
}  // namespace nw4r
