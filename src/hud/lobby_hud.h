/* The entry points `src/hud/lobby_hud.cpp` defines that other units call (docs/plan.md 6.5 rule 2). */
#ifndef MHTRI_HUD_LOBBY_HUD_H
#define MHTRI_HUD_LOBBY_HUD_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 0x8032422C - resets the ten slots and runs the screen's two post steps. */
void lobby_hud_reset(void);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_HUD_LOBBY_HUD_H */
