/* Declarations `enemy/em_common.cpp` owns from its 0x8012EC74-0x80137604 band (the arming helpers the action units
 * call); for the unwritten bodies the signatures are the call sites' registers.
 */
#ifndef MHTRI_ENEMY_FN_8012EC74_H
#define MHTRI_ENEMY_FN_8012EC74_H

#include "types.h"
#ifdef __cplusplus
#include "nw4r/math.h"
#endif

struct _ENEMY_WORK;

#ifdef __cplusplus
extern "C" {
#endif

/* The status and action-flag helpers the enemy net receiver (`hud/pl_frame_sync.cpp`) drives. */
void em_status_set(struct _ENEMY_WORK* self, u8 kind);
void em_alt_mode_set(struct _ENEMY_WORK* self, u8 value);
void em_level_raise(struct _ENEMY_WORK* work, u8 kind);
u32 em_status_ck(struct _ENEMY_WORK* self, u8 bits);
void em_status_start(struct _ENEMY_WORK* work);
void em_status_advance(struct _ENEMY_WORK* work);
void em_net_flag_apply_0(struct _ENEMY_WORK* work);
void em_net_flag_apply_1(struct _ENEMY_WORK* work);
void em_net_flag_apply_2(struct _ENEMY_WORK* work);
void em_net_flag_apply_4(struct _ENEMY_WORK* work);
void em_net_flag_apply_5(struct _ENEMY_WORK* work);
void em_net_flag_apply_7(struct _ENEMY_WORK* work);
void em_net_flag_apply_3(struct _ENEMY_WORK* work);
void em_net_flag_apply_6(struct _ENEMY_WORK* work);
void em_state_refresh(struct _ENEMY_WORK* work);

/* 0x8012ED68 / 0x8012EE80 - the team-wide damage window scans: whether a live record of `team` has taken at
 * most (100 - `kind`) % / at least `kind` % of its health.  GUESS names from the two ratios they compare. */
u32 em_team_damage_under_ck(u8 team, u8 kind);
u32 em_team_damage_over_ck(u8 team, u8 kind);
/* 0x80133BB4 - r3 the work record; the hit-part refresh the action band calls. */
void em_finish_flag_set(struct _ENEMY_WORK* enemy);
/* r3 (`self`) and f1; its callers `fadds` the return into a value they build. */
f32 em_float_depth_get(struct _ENEMY_WORK* self);
/* r3 (`self`), f1; no return (`enemy/em016_prog.cpp`'s `em016_swim_rise` passes the sum it just built). */
void em_surface_clamp(struct _ENEMY_WORK* self, f32 a);
/* r3 (`self`); returns a word compared against 1 (`cmplwi`) - the teardown step of
 * `enemy/em016_prog.cpp` runs `em_attack_start` only when it answers 1. */
u32 em_hit_timer_ck(struct _ENEMY_WORK* self);
/* 0x80133638 - nonzero while the +0x810 mark timer runs (> 0); the cockpit's quest marker asks it. */
u32 em_mark_timer_ck(struct _ENEMY_WORK* self);
/* 0x8013364C - 0 for the team-0x28 record and for a kind-4 record that is not grounded; else 1. */
u32 em_markable_ck(struct _ENEMY_WORK* self);
/* 0x8012F1D8 - the motion-timer window test of the skill-0xBE blink. */
u32 em_motion_window_ck(struct _ENEMY_WORK* self);
/* 0x80131F2C - sets bit `bit` of the work's +0x820 status byte and re-arms its +0x821 hold to 2. */
void em_status_bit_set(struct _ENEMY_WORK* self, u32 bit);
/* 0x80135764 - the oscillation amplitude helper: mode 0 and 1 answer the sine/cosine of the angle's high bits,
 * any other mode scales `scale` by the angle's low byte.  The two vector pointers the callers pass are
 * not read by the body.  The float sits third because the callers evaluate it first. */
#ifdef __cplusplus
void em_wave_amp(nw4r::math::VEC3* out, nw4r::math::VEC3* in, f32 scale, u32 mode, u16 angle);
#endif
/* r3 (`self`) and r4/r5; the arming helper the action band's functions call. */
void em_camera_req(struct _ENEMY_WORK* self, u32 a, u32 b);
/* r3 (`self`) and f1, the fade duration it stores and passes on.  `enemy/em001_prog.cpp` calls
 * it with two arguments too, but this is the form its own C++ consumer needs. */
#ifdef __cplusplus
void em_height_follow(struct _ENEMY_WORK* self, f32 a);
#else
void em_height_follow();
#endif
/* `UpdateValue` (0x8012FDA0): its map name is unmangled, so it is declared at C linkage; the answer is in r3. */
u32 UpdateValue(struct _ENEMY_WORK* self, f32 lift);
/* 0x80135AC4 - the enemy's rank byte (a weak enemy answers 0 or 1); `stage/shell.cpp`'s
 * `shell_attack_set` drops an attack bit for a weak master. */
u8 em_get_rank(struct _ENEMY_WORK* self);
/* 0x80132154 - r3 the work record and nothing else. */
void em_flag_0x116_set(struct _ENEMY_WORK* self);
/* 0x801339AC - r3 the work record, the answer in r3 (compared against 1 by every call site). */
u32 em_break_state_ck(struct _ENEMY_WORK* self);
/* 0x80133DB0 - the angle stepper: three `u16` arguments (`enemy/em001_prog.cpp` passes three `(u16)` casts) and a
 * 16-bit angle back. */
u16 em_angle_approach(u16 a, u16 b, u16 c);

/* 0x80130350 - r3 `self` and r4 (the `VEC3*` the caller builds); the body writes through r4 only, so no caller
 * reads a return value. */
void em_move_vec_set(struct _ENEMY_WORK* self, void* vec);
/* 0x8013072C - r3 (`self`), r4 (narrowed with `clrlwi r4,r4,24`) and r5; the action-mode/latch setter
 * the enemy program functions call.  Names of the two scalars are this unit's call sites' (2/0 and
 * 0/0); the body compares r4 against `self->+0x43B`. */
void em_motion_kind_set(struct _ENEMY_WORK* self, u32 mode, u32 value);
/* 0x80131FA0 - r3 (`self`) and r4 (the scalar the motion modes pass: 80). */
void em_max_hp_set(struct _ENEMY_WORK* self, s32 a);
/* The effect-slot step band the per-action state machines drive the motion through; the signatures are the call
 * sites' (each is a leaf this unit never re-enters). */
/* `em_mot_speed_set` is deliberately NOT declared here: it is one of the 0x8012F symbols whose C
 * consumer (`enemy/em001_prog.cpp`) calls it with `self` only and relies on the old-style
 * declaration, so `unsplit/enemy.h` carries its `#ifdef __cplusplus` / `#else void
 * em_mot_speed_set();` split form - the shape `em_ground_ck`, `em_height_add`, `em_turn_in_window2` and
 * `em_move_offset_step_update` keep there too, and the form the C++ consumers that do not include this header
 * (`enemy/em003_prog.cpp`, `enemy/em008_prog.cpp`) reach it through.  A prototype here is an
 * MWCC 10563 redeclaration against that declaration as soon as a C consumer includes both
 * headers, which is what `enemy/em001_prog.cpp` does. */
void em_approach_start(struct _ENEMY_WORK* self, f32 speed, u16 flags);
/* r3 the work record, r4/r5 two scalars; returns 1 while the running motion has not finished. */
u32 em_approach_step(struct _ENEMY_WORK* self, u16 yaw_offset, u16 step);
/* r3 the work record, r4 the effect table, r5/r6/r7 the three scalars the spawn helper takes. */
void em_turn_seq_start(struct _ENEMY_WORK* self, void* tbl, s32 a, s32 b, u16 c);
/* r3 the work record, r4 the effect table; returns 1 once the effect has finished. */
u32 em_turn_seq_step(struct _ENEMY_WORK* self, void* tbl);
/* r3 the work record; the normalized motion-frame ratio. */
f32 em_mot_frame_get(struct _ENEMY_WORK* self);
/* r3 the work record; the per-frame motion tick the escaping actions run at their head. */
void em_frame_flag_set(struct _ENEMY_WORK* self);
/* r3 the work record; plays the armed motion's end reaction. */
void em_flag_0x115_set(struct _ENEMY_WORK* self);

/* Called by `enemy/em022_prog.cpp`. */
void em_height_move_apply(struct _ENEMY_WORK* self);
void em_height_move_step(struct _ENEMY_WORK* self);
void em_wave_segment(VEC3* out, VEC3* a, VEC3* b, f32 e, u32 c, u16 d);

/* 0x80136DF4 - r3 the work record; the per-frame refresh `enemy/em035_prog.cpp`'s angle-reset steps call once at the
 * sub-state entry and once per wait frame (none reads a result). */
void em_ground_snap(struct _ENEMY_WORK* self);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
/* The C++ spellings of three mangled definitions (`enemy/em018_prog.cpp` calls all three); each mangles back to its
 * map name. */
u32 em_water_check(struct _ENEMY_WORK* self);
f32 get_em_chg_scale(struct _ENEMY_WORK* self);
/* `em_ally_find` is deliberately NOT declared here: its map name is the plain `em_ally_find`, so its
 * consumers reach the `extern "C"` form `unsplit/enemy.h` already carries.  A C++-linkage
 * copy here is an MWCC 10505 "illegal overloading" against that one. */
/* 0x80135940 - the model scale, declared at C++ scope for `get_em_scale__FP11_ENEMY_WORK`. */
f32 get_em_scale(struct _ENEMY_WORK* self);
/* Three mangled definitions the action units reach (`em_get_mot_no__FP11_ENEMY_WORK`,
 * `em_after_frame_check__FP11_ENEMY_WORKUsff`, `get_joint_wmat_em__FP11_ENEMY_WORKUlPQ34nw4r4math5MTX34`). */
u16 em_get_mot_no(struct _ENEMY_WORK* self);
u32 em_after_frame_check(struct _ENEMY_WORK* self, u16 a, f32 b, f32 c);
void get_joint_wmat_em(struct _ENEMY_WORK* self, u32 joint, nw4r::math::MTX34* out);
/* 0x8013011C - `em_magma_check__FP11_ENEMY_WORK`: 1 when the work sits on lava (`enemy/em009_act.cpp` branches on
 * it before spawning an effect). */
u32 em_magma_check(struct _ENEMY_WORK* self);
/* 0x8012F304 - `em_sleep_ck__FP11_ENEMY_WORKUc`: whether the enemy sleeps (`kind` 1: the reaction test). */
u32 em_sleep_ck(struct _ENEMY_WORK* self, u8 kind);
#endif

#endif
