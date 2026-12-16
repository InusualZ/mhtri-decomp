/* lobby/lb_npc_appear_ck.h - leaf header (docs/plan.md 6.5 rule 2): `lobby/fn_802FA9A0.cpp`'s `lb_npc_appear_ck`, for
 *   `lobby/lb_npc.cpp`.  C linkage (the map row is a plain name). */
#ifndef MHTRI_LOBBY_LB_NPC_APPEAR_CK_H
#define MHTRI_LOBBY_LB_NPC_APPEAR_CK_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Whether the NPC of `kind` is placed on the current map. */
u32 lb_npc_appear_ck(u8 kind);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_LOBBY_LB_NPC_APPEAR_CK_H */
