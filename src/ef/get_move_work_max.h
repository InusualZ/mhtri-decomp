/* ef/get_move_work_max.h - the leaf header for `ef/system_core.cpp`'s per-kind move-work record count (0x800CFAD0). */
#ifndef MHTRI_EF_GET_MOVE_WORK_MAX_H
#define MHTRI_EF_GET_MOVE_WORK_MAX_H

#include "types.h"

#ifdef __cplusplus
/* How many records the per-kind move-work array holds; the map spells it `get_move_work_max__FUc`, so it is a C++
 * free function (rule 9).  The owner returns a `u16` (`lhzx`, identical under either width); this `u32` view is the
 * one its includers' callers need (no `clrlwi` after the call).  One width for every unit is not reachable:
 * declaring `u16` here costs 68 functions in 31 units, declaring `u32` for the `u16` callers costs 55 functions in
 * 13 units, and a `(u16)` cast at those call sites still leaves 45 of them (the cast places the `clrlwi` early and
 * colours differently). */
u32 get_move_work_max(u8 index);
#endif

#endif /* MHTRI_EF_GET_MOVE_WORK_MAX_H */
