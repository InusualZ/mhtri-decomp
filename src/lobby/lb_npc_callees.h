/* The callees `lobby/lb_npc.cpp`'s control band takes from other units (`enemy/em020_prog.cpp`,
 * `lobby/fn_801E7530.cpp`, `lobby/lb_unlock.cpp`), typed as the callees' own bodies show. */
#ifndef MHTRI_LOBBY_LB_NPC_CALLEES_H
#define MHTRI_LOBBY_LB_NPC_CALLEES_H

#include "types.h"
#include "lobby/lb_npc.h"   /* LbNpcUserData */
#include "ef/fn_800CDB2C.h" /* game_ready_ck (rule 2) */

#ifdef __cplusplus
extern "C" {
#endif

/* The lobby user-data block pointer (`lobby_world_block`, `.sbss` 0x80794880, 4 bytes).  `lb_item_db_toggle`
 * toggles the block's byte 0x3E00. */
extern LbNpcUserData* lobby_world_block;

void lb_hunt_day_advance(void);
void lb_farm_day_pass(void);
void lb_kujira_day_step(void);
u32 lobby_net_busy_ck(void);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_LOBBY_LB_NPC_CALLEES_H */
