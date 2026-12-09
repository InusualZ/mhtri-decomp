/* Declarations `enemy/em_common.cpp` owns from its action/status band (0x8012BDF4-0x8012E968): the `em_*` checks and
 * the `fn_8012C*`/`fn_8012D*` helpers, in the signatures the consumers use.
 */
#ifndef MHTRI_ENEMY_FN_8012BDF4_H
#define MHTRI_ENEMY_FN_8012BDF4_H

#include "types.h"
#include "nw4r/math.h"

struct _ENEMY_WORK;

#ifdef __cplusplus
extern "C" {
#endif

u32 em_act_ck__FP11_ENEMY_WORKUcUc(struct _ENEMY_WORK* enemy, u32 state, u32 sub);
/* `em_act_ck` must not be declared in this `extern "C"` block: the first declaration fixes the linkage, and the
 * map references the mangling `em_act_ck__FP11_ENEMY_WORKUcUc` (the C++ declaration at the bottom). */
u32 em_area_ck__FP11_ENEMY_WORK(struct _ENEMY_WORK* work);
u32 em_die_ck__FP11_ENEMY_WORK(struct _ENEMY_WORK* work);
void fn_8012BDF4(struct _ENEMY_WORK* work);
/* 0x8012CEB4 - r3 the work record, r4 the timer, r5 the slot index; the area-table timer arm the action counters
 * use. */
void em_hit_by_set(struct _ENEMY_WORK* self, s16 timer, u8 index);
void fn_8012C600(struct _ENEMY_WORK* work);
void em_act_pick(struct _ENEMY_WORK* work);
u32 em_pl_target_ck(struct _ENEMY_WORK* enemy, struct _PLW* work);
s32 fn_8012D188(struct _ENEMY_WORK* enemy, struct _ENEMY_WORK* other);
u32 em_busy_ck(struct _ENEMY_WORK* work);
/* 0x8012E728 - ends the running action; `mode` is the caller's 0. */
void em_act_end(struct _ENEMY_WORK* self, u8 mode);
s32 em_pl_slot_leaving_ck(u8 arg0);
u32 em_team_mate_state_ck(struct _ENEMY_WORK* enemy, u32 kind, u32 slot);
s32 fn_8012D3E0(struct _ENEMY_WORK* enemy, u8 kind);
u32 pl_torch_ck(struct _ENEMY_WORK* other);
u32 em_act11_wait_ck(struct _ENEMY_WORK* self);
/* 0x8012E664 - one `self` argument, no return (clears the work record; `enemy/em016_prog.cpp`'s teardown step). */
void em_attack_start(struct _ENEMY_WORK* self);
/* 0x8012E694 - one `self` argument, no return (the finish step `enemy/em016_prog.cpp` runs once
 * `em_mot_end_ck` reports done). */
void em_attack_done_set(struct _ENEMY_WORK* self);
/* 0x8012D8D0 / 0x8012DB3C / 0x8012E21C - in the signatures their call sites set (r3 the work record / the two
 * byte-derived values). */
u32 em_act_trap_ck(struct _ENEMY_WORK* work);
u32 em_act_paralysis_ck(struct _ENEMY_WORK* work);
u32 fn_8012E21C(u32 state, u32 action);
/* 0x8012C300 / 0x8012C3C8 - the owner's own signatures: `(u32 team, u32 state_sub)` and
 * `(u32 team, u32 state_sub, void* ref, f32 radius)`. */
s32 em_team_area_alert_set(u32 team, u32 state_sub);
s32 em_team_area_alert_set_near(u32 team, u32 state_sub, void* ref, f32 radius);

/* Whether more than `seconds` have passed since the last frame stamp. */
s32 fn_8012E8F4(f32 seconds);



/* C++-only: the C consumers spell it with ABI-equivalent prototypes, and MWCC's C front-end rejects a fixed
 * prototype after one of those. */
#ifdef __cplusplus
void em_busy_set(struct _ENEMY_WORK* self);
#endif
/* 0x8012C220 / 0x8012C4E8 - the owner's own signatures (`s32 (u32 team, u32 state_sub)`; `void (u32 team,
 * u32 state_sub, s16 arg3, void* ref, f32 radius)`), which `enemy/em001_prog.cpp` calls them with. */
#ifdef __cplusplus
s32 em_team_member_claim(u32 team, u32 state_sub);
void fn_8012C4E8(u32 team, u32 state_sub, s16 arg3, void* ref, f32 radius);
#endif
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
/* Defined at C++ scope; the target objects reference their manglings (`em_work_die_ck__FP11_ENEMY_WORK`). */
u32 em_work_die_ck(struct _ENEMY_WORK* enemy);
/* The C++ spelling of `em_die_ck__FP11_ENEMY_WORK`. */
u32 em_die_ck(struct _ENEMY_WORK* work);
/* The C++ spelling of `em_area_ck__FP11_ENEMY_WORK` (the `extern "C"` block above spells the mangling). */
u32 em_area_ck(struct _ENEMY_WORK* work);
/* The C++ spelling of `em_act_ck__FP11_ENEMY_WORKUcUc` (the `extern "C"` block above spells the mangling). */
u32 em_act_ck(struct _ENEMY_WORK*, u8, u8);
#endif

#endif /* MHTRI_ENEMY_FN_8012BDF4_H */
