/*
 * Leaf header (docs/plan.md 6.5 rule 2) for the `.bss` block `lbl_8066ACF8` that `src/screen_filter.cpp` owns, as `src/draw_shape_arm.cpp` views it
 * (its own record `GameDrawState` is private to `screen_filter.cpp`; the full owner header cannot carry both views).  The view's record,
 * `DrawShapeState`, is `draw_shape_arm.h`'s.
 */
#ifndef MHTRI_SCREEN_FILTER_DRAW_STATE_LEAF_H
#define MHTRI_SCREEN_FILTER_DRAW_STATE_LEAF_H

#include "draw_shape_arm.h"

#ifdef __cplusplus
extern DrawShapeState lbl_8066ACF8;
#endif

#endif /* MHTRI_SCREEN_FILTER_DRAW_STATE_LEAF_H */
