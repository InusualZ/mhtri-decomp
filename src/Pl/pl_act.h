/* Declarations owned by `Pl/pl_act.cpp` (rule 2).  `Pl_condition_ck`/`Pl_dm_condition_ck`, the two condition
 * predicates the enemy units test, are C++ free functions (the map names are their manglings): a C++ consumer calls
 * the real declaration and the front-end mangles it back; a C consumer gets the map's spelling under `extern "C"`
 * (rule 9's C limitation).
 */
#ifndef MHTRI_PL_PL_ACT_H
#define MHTRI_PL_PL_ACT_H

#include "types.h"
#include "nw4r/math.h"

struct _PLW;
struct _EQUIP;

#ifdef __cplusplus
extern "C" {
#endif

u32 pl_item_menu_open_ck(struct _PLW* plw);
void pl_pos_blend_start(struct _PLW* self, s16 frames); /* 0x8027AE28 - starts the blend of the actor's position to `target_pos_0x090` over `frames` */
u32 Pl_motion_input_ck(s32 arg);
/* 0x8026FE44 - whether the actor's item menu shows its second page. */
u32 pl_item_page2_ck(struct _PLW* self);
/* 0x8027EFB4 - the row-table class of equipment kind `kind`. */
s32 equip_kind_table_class(u8 kind);

/* The skill-slot and equipment helpers the lobby page, menu and cockpit units drive (0x802738B8-0x8027EB18). */
u8 fn_802738B8(u8 idx);
void pl_equip_model_set(struct _PLW* plw, u8* rec);
void pl_parts_color_set(struct _PLW* plw, u8 idx, s32 val);
void pl_model_refresh_req(struct _PLW* plw);
/* 0x8027EB18 (0x18): the string-table name of item kind `kind` (kind 85 and up read as 0). */
u32 item_kind_name_get(u8 kind);
/* 0x8027EB30 (0x18): the system string table's name of active skill `id`. */
u32 skill_name_get(u16 id);
/* 0x8027E840 (0x4C): a dyeable piece's own colour (its RGB565 word at +0x04) as an opaque RGBA word. */
s32 equip_custom_color_rgba_get(struct _EQUIP* equip);
/* 0x8027F0F4 (0x28): the class byte (+0x00) of the species record `id` selects. */
u8 item_species_class_get(u16 id);
u32 pl_alive_act_ck(struct _PLW* worker);
/* untyped: the equipment-slot record the caller casts to its own view */
void* equip_armor_ex_rec_find(u8 kind, u16 index);
void pl_act_enter(struct _PLW* plw, s32 a, u16 b, u16 c);

/* The four action helpers `Pl/pl_act_step.cpp`'s main/control cluster (0x80262940-0x802673A4) calls. */
void pl_sub_gauge_skill_add(struct _PLW* self, s32 value);
void Pl_act_set_step_table(struct _PLW* self, u32 table, s32 arg2);   /* the owner's own `void` definition */
void fn_8027AC00(struct _PLW* self);
/* 0x8027D5A4 - applies a signed charge delta to the actor's stored charge, scaled by the two charge skills, and
 * clamps it to 0..100. */
void pl_act_add_charge(struct _PLW* self, s32 delta);
void pl_act_clear_flag5bb(struct _PLW* self);
void fn_8027D4F0(struct _PLW* self);
void pl_guard_latch_set(struct _PLW* self);
/* 0x80277DAC - the ground-height probe `ahead` along the actor's facing, tested against the actor's height plus
 * `band`: 1 when it hit and lies below that height (`above` 0) or above it (`above` nonzero). */
u32 pl_ground_band_ck(struct _PLW* self, f32 ahead, f32 band, s32 above);
/* 0x80277B44 - arms the actor's `+0x396` gauge/hold word (the field's own `s16`; the sibling
 * `pl_act_set_gauge_arm_skilled` at 0x80277B4C scales it by the cat-skill arms 28/29); `Pl/pl_act_step.cpp`'s
 * act-175/act-89 handlers call them. */
void pl_act_set_gauge_arm(struct _PLW* self, s16 value);
u32 pl_act_no_68_71_ck(struct _PLW* self);
void pl_camera_lock_clear(struct _PLW* self);
/* 0x8027A190 - the always-true act predicate (`li r3,1; blr`); its consumer tests the result. */
s32 pl_act_true_ck(struct _PLW* self);
/* 0x80277C94 - the ground-height probe along the actor's facing: 1 and the height in `out->x` when it hits inside
 * the band `ahead`..`ahead + height` above the actor. */
u32 pl_ground_probe_ahead(struct _PLW* self, f32 ahead, f32 height, nw4r::math::VEC3* out);
/* 0x8027D968 - the stage weapon whose reach covers the actor: its kind word, or 0; the position, id and second word
 * of the record go out through the three pointers. */
s32 pl_stg_weapon_near_find(struct _PLW* self, nw4r::math::VEC3* out_pos, s32* out_id, s32* out_word);
u32 pl_dm_condition_ex_ck(struct _PLW* self, u32 mask);
u32 pl_carry_item_get(struct _PLW* self);
/* 0x802731B4 - how many of item `id` the actor carries (pouch and box run). */
int Pl_item_timer_get(struct _PLW* self, u16 id);
/* 0x80273228 - how many of item `id` (up to `value`) the actor still has room for (GUESS name). */
s32 pl_item_room_get(struct _PLW* self, u16 item_id, s16 value);
/* 0x8027D40C - the number of set bits in the actor's action-lock word (one parameter, like the definition). */
s32 fn_8027D40C(struct _PLW* self);

/* The helpers `Pl/pl_act_step.cpp`'s action/handler cluster calls, with their definitions' signatures;
 * `pl_act_set_frame_timer` is declared in the block below. */
void fn_802771A0(struct _PLW* self, s32 value);
u32 pl_target_lock_ck(struct _PLW* self);
void pl_motion_stick_move(struct _PLW* self, u16 a, u8 b);
void pl_act_clear_mode5c4(struct _PLW* self);
void fn_80277BC4(struct _PLW* self, u8 flag);
void pl_act_set_motion_gate(struct _PLW* self, s16 value);
void pl_act_arm_flags(struct _PLW* self, u32 value);
void fn_80276CE8(struct _PLW* self, s16 value);

/* 0x80278310 - the three-argument target-check helper `ai/ai_npc.cpp` and the enemy units call; C linkage
 * (the map row is unmangled). */
u32 pl_area_spot_valid_ck(u8 a, nw4r::math::VEC3* v, u8 b);

/* 0x8027D050 - the actor's stored carve value, scanned out of the item table.  The definition returns `u8`;
 * the retail consumer `Pl/fn_80229ECC.cpp` keeps the raw return in a register and masks
 * it per use (`clrlwi r0,r29,24` before each shift), which MWCC only emits when the declaration is
 * wider than a byte, so the consumer view declared here is 32-bit.  Unmangled (`pl_step_se_kind_get`), so the
 * wider return changes no link name. */
u32 pl_step_se_kind_get(struct _PLW* self);

/* 0x80277C48 (`pl_act_set_step_time`) / 0x80277C58 / 0x80278674 - the three unmangled motion helpers
 * `Pl/pl_act_step.cpp` drives. */
void pl_act_set_step_time(struct _PLW* self, s32 arg);
void pl_act_set_frame_timer(struct _PLW* self);
void pl_sharpness_add(struct _PLW* self, s16 motion, u8 a);

/* The act entry and frame step call these: 0x8027AC2C is the act's status-block store, 0x80278BE4 the act tail
 * the frame step falls into. */
void pl_shell_ids_set(struct _PLW* self, u8 a, u8 b);
void pl_ride_down_set(struct _PLW* self);

/* 0x80277974 - the shared attack set-up the shell band's `pl_weapon2_attack_set` fills its attack entry with
 * (`hit` is this unit's `_HIT_W`, spelled `void*` here so the consumer needs no type of its own). */
void pl_hit_attack_build(struct _PLW* self, void* hit, u8* base, u16 idx, s32* ids, u16 flags);

/* 0x8027B0BC / 0x8027B358 / 0x8027B918 - the three per-frame act entries the cockpit band (`menu/fn_802E4978.cpp`)
 * drives, with the definitions' `_PLW*` parameter. */
void fn_8027B0BC(struct _PLW* self);
void fn_8027B358(struct _PLW* self);
void fn_8027B918(struct _PLW* self);

/* 0x8027C8B4 (0x150): adds a signed delta to the class-7 actor's 0..100 gauge (+0x384), the two charge skills
 * scaling a positive delta. */
void pl_act_add_class7_gauge(struct _PLW* self, s32 delta);
/* 0x8027E048 (0x24): advances the act timer byte (+0x445), saturating at 100. */
void pl_act_timer_step(struct _PLW* self);

#ifdef __cplusplus
}

/* 0x8027CF78 (0x48): starts an afterimage trail on the actor's current motion; defined at C++ scope, so this is
 * the callable spelling of the map name `Pl_zanzo_set__FP4_PLWlUc` (rule 9). */
void Pl_zanzo_set(struct _PLW* self, s32 duration, u8 kind);

u32 Pl_condition_ck(struct _PLW* work, u32 condition);    /* -> Pl_condition_ck__FP4_PLWUl */
u32 Pl_dm_condition_ck(struct _PLW* work, u32 condition); /* -> Pl_dm_condition_ck__FP4_PLWUl */

/* 0x80278814 - the gunner predicate `Pl/pl_act_step.cpp` gates a motion on; defined at C++ scope, so this is the
 * callable spelling of the map name `Pl_suimen_ck__FP4_PLW` (rule 9). */
u32 Pl_suimen_ck(struct _PLW* work);

/* 0x8027A1CC - whether the actor's bari (rage) state covers the action class `arg1`; defined at C++ scope, so this
 * is the callable spelling of the map name `Pl_bari_ck__FP4_PLWl` (rule 9). */
u32 Pl_bari_ck(struct _PLW* self, s32 arg1);

/* 0x8027CC44 / 0x8027CDF0 - the gunner's aim position and origin the shell band reads; this unit
 * (`Pl/pl_act.cpp`) defines both at C++ scope, so these are the callable spellings of the map names
 * `Pl_get_gunner_pos__FP4_PLWPQ34nw4r4math4VEC3l` and `Pl_get_gunner_vec__FP4_PLWP10_CP_VECTOR`. */
void Pl_get_gunner_pos(struct _PLW* self, nw4r::math::VEC3* out, s32 arg2);
void Pl_get_gunner_vec(struct _PLW* self, struct _CP_VECTOR* out);
#else
u32 Pl_condition_ck__FP4_PLWUl(struct _PLW* work, u32 condition);
u32 Pl_dm_condition_ck__FP4_PLWUl(struct _PLW* work, u32 condition);
#endif

/* Further helpers of this unit (rule 2: the owner declares). */
struct _PLW;

#ifdef __cplusplus
extern "C" {
#endif

void Pl_act_set_motion(struct _PLW* self, u16 a, u32 b, u32 c);

void Pl_act_set_motion_slot(struct _PLW* self, u32 a, u32 b, u32 c);

/* The helpers `Pl/pl_act_step.cpp`'s act state-machine band calls; each signature is the callee's own body (its
 * prologue's argument saves and the width it narrows them to). */
void pl_act_reenter(struct _PLW* self, s32 a, s32 b, s32 c);

/* The act-entry section's act/motion request entry point, with `Pl/fn_80273B14.h`'s signature (two C-linkage
 * spellings of one name would be an illegal overload).  The `u16` third parameter is what retail's callers narrow to
 * (`pl_act_enter`/`pl_act_enter_down` emit `clrlwi r6,r6,16`). */
void pl_act_enter_raw(struct _PLW* self, u8 kind, u16 no, u16 mask);

/* 0x80274918 - the act-name table row `index` for the player's stance (`force` picks the stance table) (GUESS name). */
u8* pl_act_name_row_get(struct _PLW* plw, s32 force, s32 index);
/* 0x8027FAC4 - clears `out` and builds the equipment record item `item_id` stands for (the five equipment-ticket
 * ids 110/111/440/441/442 pick their builders).  GUESS name; added with `menu/menu_result.cpp` (rule 2). */
struct _EQUIP;
void equip_from_item_id(u16 item_id, struct _EQUIP* out);

/* 0x8027D530 */
s32 pl_act_grabbed_ck(_PLW* self);
/* 0x8027D584 */
void pl_act_hold_motion_set(_PLW* self, u8* arg1);
/* The charge-level and weapon queries `ef/eft029_fx.cpp` reads: the player's charge stage, a signed frame value of the
 * act tables and the weapon tip's world position. */
u8 pl_charge_stage_get(struct _PLW* plw);
s32 pl_act_frame_get(struct _PLW* plw, u8 mode, s32 elapsed);
void pl_impact_pos_get(struct _PLW* plw, nw4r::math::VEC3* out);

u8 pl_attack_range_tier_get(struct _PLW* self);
void pl_motion_scratch_clear(struct _PLW* self);
/* 0x8027E220 - whether the player holds an act its hit filter respects; the second parameter is never read. */
u32 pl_act_held_ck(_PLW* self);
void pl_held_item_refresh(struct _PLW* self);
u32 pl_act_dash_input_ck(struct _PLW* self);
void pl_stun_tick(struct _PLW* self);
void pl_attack_up_set(struct _PLW* self, s32 arg1, s8 arg2);
u32 pl_defense_up_set(struct _PLW* self, s32 arg1, s8 arg2);
void pl_stamina_add(struct _PLW* self, s32 arg1);
void pl_jump_gravity_set(struct _PLW* self, s32 arg);
void pl_camera_heading_update(struct _PLW* self);
/* 0x805C7A0C: the guard act's step table for weapon kind 0 */
extern u32 pl_steps_guard_kind0[];
/* 0x805C7A38: the guard-walk act's step table for weapon kind 0 */
extern u32 pl_steps_guard_walk_kind0[];
void pl_act_set_gauge_arm_skilled(struct _PLW* self, s16 arg1);
void pl_dodge_motion_start(struct _PLW* self, s32 arg1, s32 arg2);
void pl_motion_request_latch(struct _PLW* self, s16 value);
u32 pl_carry_light_ck(struct _PLW* self);
s32 pl_equip_slot_count_get(struct _PLW* plw, u16 slot);
/* 0x802829B4: the class-0 weapon act dispatcher */
void pl_weapon0_act_dispatch(struct _PLW* self);
/* 0x805C7A64 / 0x805C7C34: the attack-range step tables for weapon kind 0 (default, and kind_0x09 == 3) */
extern u32 pl_steps_kind0[];
extern u32 pl_steps_kind0_slot3[];
/* 0x802840DC: the class-1 weapon act dispatcher */
void pl_weapon1_act_dispatch(struct _PLW* self);
/* The weapon-1 TU's step tables (`.data` 0x805C8134-0x805C9568, defined in `Pl/pl_act.cpp`): the act handlers',
 * the flinch/guard/evade acts' and the attack-range tables for weapon kind 1 (`pl_steps_kind1`, `_slot3`). */
extern u32 pl_weapon1_steps_combo_a[]; /* 0x805C8134 */
extern u32 pl_weapon1_steps_combo_b[]; /* 0x805C8228 */
extern u32 pl_weapon1_steps_combo_c[]; /* 0x805C831C */
extern u32 pl_weapon1_steps_shell_a[]; /* 0x805C8410 */
extern u32 pl_weapon1_steps_shell_b[]; /* 0x805C8494 */
extern u32 pl_weapon1_steps_double[]; /* 0x805C8518 */
extern u32 pl_weapon1_steps_chain[]; /* 0x805C859C */
extern u32 pl_weapon1_steps_turn[]; /* 0x805C85C8 */
extern u32 pl_weapon1_steps_swing2_a[]; /* 0x805C864C */
extern u32 pl_weapon1_steps_swing2_b[]; /* 0x805C86E8 */
extern u32 pl_weapon1_steps_single[]; /* 0x805C8784 */
extern u32 pl_flinch_steps_kind1[]; /* 0x805C87F8 */
extern u32 pl_weapon1_steps_kick[]; /* 0x805C8850 */
extern u32 pl_steps_guard_kind1[]; /* 0x805C887C */
extern u32 pl_steps_guard_walk_kind1[]; /* 0x805C8918 */
extern u32 pl_weapon1_steps_combo3_a[]; /* 0x805C89B8 */
extern u32 pl_weapon1_steps_combo3_b[]; /* 0x805C8AC0 */
extern u32 pl_weapon1_steps_combo3_c[]; /* 0x805C8BC8 */
extern u32 pl_weapon1_steps_double3[]; /* 0x805C8CC0 */
extern u32 pl_weapon1_steps_rise[]; /* 0x805C8DC8 */
extern u32 pl_weapon1_steps_single3[]; /* 0x805C8E64 */
extern u32 pl_weapon1_steps_finisher3_a[]; /* 0x805C8F2C */
extern u32 pl_weapon1_steps_finisher3_b[]; /* 0x805C8FF4 */
extern u32 pl_weapon1_steps_kick3[]; /* 0x805C90BC */
extern u32 pl_weapon1_steps_chain3[]; /* 0x805C90E8 */
extern u32 pl_evade_steps_kind1[]; /* 0x805C9118 */
extern u32 pl_steps_kind1[]; /* 0x805C9170 */
extern u32 pl_steps_kind1_slot3[]; /* 0x805C93C4 */
#ifdef __cplusplus
}
#endif

#endif /* MHTRI_PL_PL_ACT_H */
