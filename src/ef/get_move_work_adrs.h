/* ef/get_move_work_adrs.h - the leaf header for `ef/system_core.cpp`'s per-kind move-work accessor (0x800CFA90),
 * which hands out the per-kind work arrays (kind 2 players, kind 3 enemies); its record count is declared in
 * `ef/get_move_work_max.h`. */
#ifndef MHTRI_EF_GET_MOVE_WORK_ADRS_H
#define MHTRI_EF_GET_MOVE_WORK_ADRS_H

#include "types.h"

#ifdef __cplusplus
/* The per-kind move-work array (enemy records for kind 3, player records for kind 2); the map spells it
 * `get_move_work_adrs__FUc`, so it is a C++ free function (rule 9).  The record type depends on the kind, so
 * each caller casts the base to its record type. */
void* get_move_work_adrs(u8 index /* untyped: opaque handle - the base of a per-kind record array */);
#endif

#endif /* MHTRI_EF_GET_MOVE_WORK_ADRS_H */
