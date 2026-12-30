/* hud/pl_frame_sync.h - the step tables and entry points `hud/pl_frame_sync.cpp` defines (docs/plan.md 6.5 rule 2). */
#ifndef MHTRI_HUD_PL_FRAME_SYNC_H
#define MHTRI_HUD_PL_FRAME_SYNC_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 0x805E2074 / 0x805E2458: the attack-range step tables for weapon kind 8 (default, and kind_0x09 == 3) */
extern u16 pl_steps_kind8[0xE7];
extern u16 pl_steps_kind8_slot3[0xBB];

struct _PLW;
/* 0x80331104 (0x28): whether the weapon-kind-8 actor is free (its mode-8 state is idle). */
u32 pl_mode8_free_ck(struct _PLW* plw);

/* 0x805E2248 / 0x805E25D0: the guard variants of the two step tables. */
extern u16 pl_steps_kind8_guard[0x108];
extern u16 pl_steps_kind8_slot3_guard[0xDC];

/* 0x8033112C (0x74): 1 while the actor is alive in mode 8 and free to act. */
u32 pl_mode8_alive_ck(struct _PLW* plw);
/* 0x803311A0 (0x70): the gauge level 0-4 from the +0x36C gauge. */
u8 pl_gauge_level_get(struct _PLW* plw);
/* 0x80331210 (0x28): the colour index of the actor's blade record. */
u8 pl_frame_eft_color_get(struct _PLW* plw);
/* 0x8033132C: whether the player's charge gauge flashes. */
u32 pl_charge_flash_ck(struct _PLW* plw);

/* The player-act handlers the dispatcher calls: each takes the player work and, for all but three, the index
 * of the act variant it serves (the signatures are the call sites'). */
void pl_act_handler_00(struct _PLW* plw, s32 variant);
void pl_act_handler_01(struct _PLW* plw, s32 variant);
void pl_act_handler_02(struct _PLW* plw, s32 variant);
void pl_act_handler_03(struct _PLW* plw, s32 variant);
void pl_act_handler_04(struct _PLW* plw, s32 variant);
void pl_act_handler_05(struct _PLW* plw, s32 variant);
void pl_act_handler_06(struct _PLW* plw, s32 variant);
void pl_act_handler_07(struct _PLW* plw, s32 variant);
void pl_act_handler_08(struct _PLW* plw, s32 variant);
void pl_act_handler_10(struct _PLW* plw, s32 variant);
void pl_act_handler_11(struct _PLW* plw, s32 variant);
void pl_act_handler_12(struct _PLW* plw, s32 variant);
void pl_act_handler_13(struct _PLW* plw, s32 variant);
void pl_act_handler_14(struct _PLW* plw, s32 variant);
void pl_act_handler_16(struct _PLW* plw, s32 variant);
void pl_act_handler_17(struct _PLW* plw, s32 variant);
void pl_act_handler_18(struct _PLW* plw, s32 variant);
void pl_act_handler_19(struct _PLW* plw, s32 variant);
void pl_act_handler_20(struct _PLW* plw, s32 variant);
void pl_act_handler_21(struct _PLW* plw, s32 variant);
void pl_act_handler_22(struct _PLW* plw, s32 variant);
void pl_act_handler_23(struct _PLW* plw, s32 variant);
void pl_act_handler_24(struct _PLW* plw, s32 variant);
void pl_act_handler_25(struct _PLW* plw, s32 variant);
void pl_act_handler_26(struct _PLW* plw, s32 variant);
void pl_act_handler_27(struct _PLW* plw, s32 variant);
void pl_act_handler_29(struct _PLW* plw, s32 variant);

void pl_act_handler_09(struct _PLW* plw);
void pl_act_handler_15(struct _PLW* plw);
void pl_act_handler_28(struct _PLW* plw);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_HUD_PL_FRAME_SYNC_H */
