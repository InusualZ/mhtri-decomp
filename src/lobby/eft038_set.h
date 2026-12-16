/* lobby/eft038_set.h - leaf header (docs/plan.md 6.5 rule 2): `lobby/fn_802FA9A0.cpp`'s `eft038_set`, for
 *   `stage/stg_w.cpp`.  C linkage (the map row is a plain name). */
#ifndef MHTRI_LOBBY_EFT038_SET_H
#define MHTRI_LOBBY_EFT038_SET_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Spawns the torch effect for torch `index`. */
void eft038_set(u8 index);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_LOBBY_EFT038_SET_H */
