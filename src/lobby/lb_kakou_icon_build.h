/* `lb_kakou_icon_build`, defined by `lobby/fn_80212810.cpp` (leaf header, rule 2). */
#ifndef MHTRI_LOBBY_LB_KAKOU_ICON_BUILD_H
#define MHTRI_LOBBY_LB_KAKOU_ICON_BUILD_H

#include "types.h"

struct _EQUIP;

#ifdef __cplusplus
extern "C" {
#endif

/* Builds the records crafting `equip` would give into `out[4]` and their prices into `prices[4]`; returns the
   crafting state bits (the callers read the low 16). */
u16 lb_kakou_icon_build(struct _EQUIP* equip, s32 wearer, struct _EQUIP* out, s32* prices);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_LOBBY_LB_KAKOU_ICON_BUILD_H */
