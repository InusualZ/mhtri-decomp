/* ef/get_move_work_max.h - the leaf header for `ef/system_core.cpp`'s per-kind move-work record count (0x800CFAD0). */
#ifndef MHTRI_EF_GET_MOVE_WORK_MAX_H
#define MHTRI_EF_GET_MOVE_WORK_MAX_H

#include "types.h"

#ifdef __cplusplus
/* How many records the per-kind move-work array holds; the map spells it `get_move_work_max__FUc`, so it is a C++
 * free function (rule 9).  The one declaration every unit uses (owner ruling 2026-12-30): `u32`, the owner's
 * `lhzx` reads the same under either width.  Callers that keep the count as `u16` narrow it at the call site; the
 * register-allocation cost of the callers that retail compiled against a `u16` view is recorded on each unit's
 * RESIDUALS line. */
u32 get_move_work_max(u8 index);
#endif

#endif /* MHTRI_EF_GET_MOVE_WORK_MAX_H */
