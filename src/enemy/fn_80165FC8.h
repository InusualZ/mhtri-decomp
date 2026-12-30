/* What `enemy/em008_prog.cpp`'s 0x80165FC8 state/action band needs from outside it: the `enemy_data_find` entry
 * (`enemy/em_kind.cpp`'s `_ENEMY_DATA` and `enemy/em012_prog.cpp`'s `ENEMY_ENTRY` are the same record), the
 * `ResUserDataAc` accessor (`g3d_resuser_ac.h`, vtable `__vt__13Em008UserData`) whose methods `fn_801661BC`/`fn_801661FC`/
 * `fn_801662D4` fall in the band, and the flat `fn_` callees (C linkage; the mangled ones at C++ scope).
 */
#ifndef MHTRI_ENEMY_FN_80165FC8_H
#define MHTRI_ENEMY_FN_80165FC8_H

#include "types.h"
#include "nw4r/math.h"
#include "stage/stg_w.h" /* stg_area_flag_index_ck (rule 2) */

struct _ENEMY_WORK;

#ifdef __cplusplus
extern "C" {
#endif

/* The record `enemy_data_find` returns lives in `enemy/ENEMY_DATA.h` (rule 1: one home
 * for the type, now that a second unit reads it). */
#include "enemy/ENEMY_DATA.h"
#include "enemy/em_part_spot_nearest_get.h" /* em_part_spot_nearest_get: the owner's declaration */

/* The user-data accessor record `enemy/fn_80138074.c` reconstructs: the vtable at +0 (emitted by the
 * other TU, `__vt__13Em008UserData`), the enemy work at +4, a flag word at +8.  size: 0x0C */
typedef struct ResUserDataAc {
    /* +0x00 */ void* vtable;
    /* +0x04 */ struct _ENEMY_WORK* work;
    /* +0x08 */ u32 flags;
} ResUserDataAc;

/* ---- the range's own flat entry points (called through their map names) ---- */
u32 fn_80165FC8(struct _ENEMY_WORK* self, u32 arg1);
void fn_801661BC(ResUserDataAc* self);
void fn_801661FC(ResUserDataAc* self, nw4r::math::MTX34* mtx, void* cursor, s32 arg3);
ResUserDataAc* fn_801662D4(ResUserDataAc* self, s32 flags);
void fn_80166330(void);
u32 fn_801663E4(struct _ENEMY_WORK* self);
void fn_80166DF8(struct _ENEMY_WORK* self, u32 kind);
void fn_801671A8(void);
void fn_801671AC(struct _ENEMY_WORK* self);
void fn_8016730C(struct _ENEMY_WORK* self);
void fn_80167388(struct _ENEMY_WORK* self);
void fn_80167404(struct _ENEMY_WORK* self);
void fn_80167458(struct _ENEMY_WORK* self);
void fn_801674D4(struct _ENEMY_WORK* self);
void fn_80167550(struct _ENEMY_WORK* self);
void fn_801675CC(struct _ENEMY_WORK* self);
void fn_80167648(struct _ENEMY_WORK* self);
void fn_801676C4(struct _ENEMY_WORK* self);
void fn_80167770(struct _ENEMY_WORK* self);
void fn_801678A0(struct _ENEMY_WORK* self);
void fn_80167968(struct _ENEMY_WORK* self);

/* ---- enemy-band callees owned by other registered units ---- */
void em_move_target_set(struct _ENEMY_WORK* self, u8 point, u8 mode, f32 speed);
void em_action_finish(struct _ENEMY_WORK* self);
void em_act_arm_unless_down(struct _ENEMY_WORK* self, u8 a, u8 b);
u32 em_roll_cooldown_ck(struct _ENEMY_WORK* self, u16 a, u32 b, s16* timer);
u32 em_area_roam_pick(struct _ENEMY_WORK* self, u16 a);
u32 em_area_stun_move_ck(struct _ENEMY_WORK* self);
u8 em_area_break_ck(struct _ENEMY_WORK* self, u8 area);
/* 0x8012A014 - owned by `enemy/fn_801251D0.h`; the spelling here is the owner's (its body
 * forwards r7/r8 to `em_stamina_gate_get` as the pair of table pointers it walks, `cmpwi r4,0`).  The older
 * `u32 d, const void* e` copy was the second declaration that stopped this header and the owner's
 * being included together (same class as `em_act_arm_unless_down`). */
u32 em_pack_area_pick(struct _ENEMY_WORK* self, u8 team, u8 area, u16 rate, struct EmStaminaGate* mate_gates,
                      struct EmStaminaGate* area_gates);
u32 em_area_leave_ck(struct _ENEMY_WORK* self);
void em_reaction_req(struct _ENEMY_WORK* self, u8 kind, u8 sub, u8 index);
void em_hit_by_set(struct _ENEMY_WORK* self, s16 timer, u8 index);
u8 fn_8015D934(struct _ENEMY_WORK* self);
void em_attack_start(struct _ENEMY_WORK* self);
void em_attack_done_set(struct _ENEMY_WORK* self);
void em_mot_set(struct _ENEMY_WORK* self, s32 motion, s32 start, s32 frame);
void em_mot_set_ck(struct _ENEMY_WORK* self, u32 a, u32 b, u32 c);
u32 em_mot_end_ck(struct _ENEMY_WORK* self);
f32 em_fall_height_get(struct _ENEMY_WORK* self);
void em_move_mode_set(struct _ENEMY_WORK* self, u8 a);
void em_fall_start(struct _ENEMY_WORK* self, f32 lift);
void em_motion_kind_set(struct _ENEMY_WORK* self, u32 a, u32 b);
void em_frame_flag_set(void);
void em_fx_flag_set(struct _ENEMY_WORK* self);
void em_busy_timer_reset(struct _ENEMY_WORK* self);
u32 em_hit_timer_ck(struct _ENEMY_WORK* self);
void em_state_refresh(struct _ENEMY_WORK* self);
void em_move_vec2_clr(struct _ENEMY_WORK* self);
void em_move_offset_step(struct _ENEMY_WORK* self, _CP_VECTOR* rot);
void em_wave_amp(nw4r::math::VEC3* out, nw4r::math::VEC3* in, f32 scale, u32 mode, u16 angle);
void em_res_user_data_flag_set(ResUserDataAc* self, u32 a);
void em_user_data_reenter(struct _ENEMY_WORK* self);
void fn_8016C674(struct _ENEMY_WORK* self, u8* a, u8* b);
u32 em012_area_move_armed_ck(void* p);

/* ---- library callees (their owners' headers do not declare these, or declare a different
 * signature; the shapes here are the call sites' - each is a leaf this unit never re-enters) ---- */
void mtx34_identity(void* out);
void mtx34_copy(void* dst, const void* src);
int res_node_mtx_id_get(const void* p);
void res_node_assign(void* obj, const void* sub);
void mtx34_concat_assign(nw4r::math::MTX34* dst, const nw4r::math::MTX34* src);
/* `enemy_data_find`/`enemy_data_grp` (0x803438E4 / 0x803439D4): declared in their owner's header,
 * `ef/eft_slot.h`, since `ef/eft_slot.cpp` registered the band that defines them (rule 2). */
void rotMatrixX(u32 angle, nw4r::math::MTX34* m);
void rotMatrixZ(u32 angle, nw4r::math::MTX34* m);

/* ---- the unit's read-only pool constants and the seat table (referenced, not defined here) ---- */
extern f32 lbl_80797330;
extern f32 lbl_80797338;
extern f32 lbl_807974EC;
extern f32 lbl_807974F0;
extern f32 lbl_807974F4;
extern f32 lbl_807974F8;
extern f32 lbl_807974FC;
extern f32 lbl_80797500;
extern f32 lbl_80797504;
extern f32 lbl_80797508;
extern f32 lbl_8079750C;
extern f32 lbl_80797510;
extern f32 lbl_80797514;
extern u8 lbl_805A5DB4[];
extern nw4r::math::VEC3 vec_pair_80165FC8_0[2];
extern nw4r::math::VEC3 vec_pair_80165FC8_1[2];

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
/* The genuinely mangled callees, at C++ scope so the front-end emits the map's spelling
 * (rule 9: the call site never writes the mangling). */
#include "ef/get_move_work_adrs.h" /* get_move_work_adrs (rule 2) */
#include "ef/get_move_work_max.h" /* get_move_work_max (rule 2) */
s32 ran_suu(s32 n);
u32 em_frame_check(struct _ENEMY_WORK* self, u16 a, f32 b, f32 c);
u32 em_die_ck(struct _ENEMY_WORK* self);
u32 em_act_ck(struct _ENEMY_WORK*, u8, u8);
#endif

#endif /* MHTRI_ENEMY_FN_80165FC8_H */
