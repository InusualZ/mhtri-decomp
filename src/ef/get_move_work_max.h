/* ef/get_move_work_max.h - the leaf header for `ef/system_core.cpp`'s per-kind move-work record count (0x800CFAD0). */
#ifndef MHTRI_EF_GET_MOVE_WORK_MAX_H
#define MHTRI_EF_GET_MOVE_WORK_MAX_H

#include "types.h"

#ifdef __cplusplus
/* How many records the per-kind move-work array holds; the map spells it `get_move_work_max__FUc`, so it is a C++
 * free function (rule 9).  The owner returns a `u16`; this `u32` view is the one its includers measured (a `u16`
 * declaration costs their callers' matches, while other units keep their own `u16` spelling). */
u32 get_move_work_max(u8 index);
#endif

#endif /* MHTRI_EF_GET_MOVE_WORK_MAX_H */
