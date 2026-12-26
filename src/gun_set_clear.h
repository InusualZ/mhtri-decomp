/* `gun_set_clear`, defined by `src/userdata_util.cpp` (leaf header, rule 2). */
#ifndef MHTRI_GUN_SET_CLEAR_H
#define MHTRI_GUN_SET_CLEAR_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Clears saved gunner set `index`. */
/* untyped: the save block, seen by each caller through its own record view */
void gun_set_clear(void* userdata, u8 index);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_GUN_SET_CLEAR_H */
