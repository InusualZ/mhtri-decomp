/* `my_set_any_ck`, defined by `src/userdata_util.cpp` (leaf header, rule 2). */
#ifndef MHTRI_MY_SET_ANY_CK_H
#define MHTRI_MY_SET_ANY_CK_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Whether any saved equipment set is stored. */
/* untyped: the save block, seen by each caller through its own record view */
u32 my_set_any_ck(void* userdata);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_MY_SET_ANY_CK_H */
