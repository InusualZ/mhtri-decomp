/* `gun_set_any_ck`, defined by `src/userdata_util.cpp` (leaf header, rule 2). */
#ifndef MHTRI_GUN_SET_ANY_CK_H
#define MHTRI_GUN_SET_ANY_CK_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Whether any saved gunner set is stored. */
/* untyped: the save block, seen by each caller through its own record view */
u32 gun_set_any_ck(void* userdata);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_GUN_SET_ANY_CK_H */
