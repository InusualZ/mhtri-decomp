/* Declarations `enemy/fn_80138074.c` owns, in the signatures its consumers use (the wider form where only the
 * parameter spelling differed).
 */
#ifndef MHTRI_ENEMY_FN_80138074_H
#define MHTRI_ENEMY_FN_80138074_H

#include "types.h"
#include "nw4r/math.h"

struct _ENEMY_WORK;

#ifdef __cplusplus
class ResUserDataAc;
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* 0x8013A9F4 - r3 `self`; the joint-effect release `enemy/em025_prog.cpp`'s `fn_801A9540` calls before it walks
 * the slots. */
void fn_8013A9F4(struct _ENEMY_WORK* self);
u32 fn_8013A884(struct _ENEMY_WORK* self, s32 value);
u32 fn_8013A8B4(struct _ENEMY_WORK* enemy, s32 a, s32 b);
u8 em_userdata_state_kind_get(struct _ENEMY_WORK* enemy);
void em_user_data_reenter(struct _ENEMY_WORK* enemy);
u32 fn_8013AB74(struct _ENEMY_WORK *self, u32 a, u32 b);

/* The user-data accessors `enemy/fn_8013ACC4.cpp`'s interpreter drives (its call sites' arity). */
void em_userdata_state_exit(struct _ENEMY_WORK* self, u8 arg);
void em_userdata_state_reenter_alt(struct _ENEMY_WORK* self);
void em_userdata_motion_head_load(struct _ENEMY_WORK* self);
u32 em_userdata_roll(struct _ENEMY_WORK* self, u16 index); /* `ran_suu(1)`'s tail: the state's next roll */
u8 em_userdata_record_find_back(struct _ENEMY_WORK* self, u8 index, u8 key);

/* The user-data accessors `enemy/em015_prog.cpp` calls. */
s32 em_res_user_data_ck(struct _ENEMY_WORK* self);
void em_res_user_data_set(struct _ENEMY_WORK* self, void* arg1);
#ifdef __cplusplus
/* 0x8013A654 - r3 `self` and r4, stored at +0x8 of the record at +0x4. */
void em_res_user_data_flag_set(ResUserDataAc* self, u32 a);
#endif

#ifdef __cplusplus
}

#include "enemy/res_user_data_ac.h" /* ResUserDataAc, UserDataItem */
#endif

#endif /* MHTRI_ENEMY_FN_80138074_H */
