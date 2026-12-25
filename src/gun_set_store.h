/* `gun_set_store`, defined by `src/userdata_util.cpp` (leaf header, rule 2). */
#ifndef MHTRI_GUN_SET_STORE_H
#define MHTRI_GUN_SET_STORE_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Stores the worn bowgun ids in saved gunner set `index`. */
/* untyped: the save block, seen by each caller through its own record view */
void gun_set_store(void* userdata, u8 index);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_GUN_SET_STORE_H */
