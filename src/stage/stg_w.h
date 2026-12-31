/* The stage loader unit `stage/stg_w.cpp`.
 *
 * Declarations owned by that unit that other translation units call (docs/plan.md 6.5 rule 2).
 */
#ifndef MHTRI_STAGE_STG_W_H
#define MHTRI_STAGE_STG_W_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 0x802B0598 - the stage's area/kind classifier the player act band (`Pl/fn_80273B14.cpp`), the
 * player act helpers (`Pl/pl_act.cpp`) and the stage units read; the owner defines it `extern "C"`
 * at `stage/stg_w.cpp:489`.  The consumer narrows the result to a byte, so the declaration here is
 * `u8` where the definition's own return is `u32`. */
u8 pl_act_kind_get(u8 id);

/* 0x802AFF00 - the number of areas of map `id` (the head byte of its record group; 0 for the unmapped id 0xFF);
 * the map's icon lists are walked at most this far.  GUESS name: read off its one consumer, `hud/cockpit_quest.cpp`. */
u32 stage_map_area_count_get(u8 id);

/* 0x802B0668 - the stage kind of map `mapno` (table lookup; 0xFF maps to itself); the pit map is kind 9. */
u8 stage_map_kind_get(u8 mapno);

/* 0x802B0230 - the stage's screen projection record (two scales and two offsets, `QuestScreen` in
 * `hud/cockpit_quest.h`). */
struct QuestScreen;
const struct QuestScreen* screen_projection_get(void);

/* 0x802B06A0 - the area's entry point `idx` (0 or 1): writes its position and an extra word (the pit map copies
 * the stage record's, the others a fixed table's). */
#ifdef __cplusplus
void stage_area_point_get(u8 area, u8 idx, nw4r::math::VEC3* pos, u32* extra);
#endif

/* 0x802B0688 - the stage resource query the light unit's `camera_kill_cut_start_split` hands a block to; added with
 * the `light/light.cpp` registration (rule 2: this range owns the address).  The owner defines it
 * `extern "C" u32 stage_pos_z_low_ck(void* self)` at `stage/stg_w.cpp:275`. */
u32 stage_pos_z_low_ck(void* self);

/* 0x802B0A98 - the stage table selector `enemy/em020_handlers.cpp`'s `em020_area_model_set` calls
 * for the two em020 area models: `idx` indexes the two-byte records at 0x805DEF38, whose bytes are
 * handed to `stage_area_event_raise`, and `value` is stored into the stage work block's +0x2EAC byte
 * (`0x806BB7AC`) once per call.  Added with that registration (rule 2: this range owns the address;
 * the signature is the callee's own body - `clrlwi r3,24` for the index, a `stb` for the value). */
void stage_area_event_pair_raise(u8 idx, u8 value);

#ifdef __cplusplus
namespace nw4r { namespace math { struct VEC3; } }
/* 0x802B07B4 - the start position and facing of the stage's area `area` (`quest/quest_entry.cpp`'s warp
 * writes them into the player).  GUESS name from that use. */
void stage_area_start_get(u8 area, nw4r::math::VEC3* pos, s32* angle);
/* 0x802AFD50 - the start position and facing of the stage the quest phase `phase` names.  GUESS name from
 * that use. */
void stage_start_get(u8 phase, nw4r::math::VEC3* pos, s32* angle);
/* 0x802B00AC - the current area's position, returned by value; every caller passes an area byte the body does not
 * read.  GUESS name. */
nw4r::math::VEC3 get_now_area_pos(u8 area);
/* 0x802B039C - the stage effect colour the area's records give for the position (-1 for area 255); the
 * position-keyed sibling of `get_stg_eft_col`.  GUESS name. */
u32 get_stg_eft_col_pos(u8 area, nw4r::math::VEC3* pos);
/* 0x802B01AC - the area-local position of the world point `pos` in area `area`, returned by value. */
nw4r::math::VEC3 get_worldlocal_pos(nw4r::math::VEC3* pos, u8 area);
#endif

/* 0x802AEC00 - the stage pack reset `light/light.cpp`'s `light_demo_end` calls; added with that
 * registration (rule 2: this range owns the address).  The owner's body does not exist yet, so the
 * signature is the call site's view: no arguments, no result. */
void stage_area_ambient_apply(void);

/* 0x802B2E2C - copies the current area's staged colour record out of the stage block and drives it (no arguments). */
void stage_area_colour_update(void);

/* 0x802B4C5C - re-drives every live area object's own per-frame update (no arguments). */
void stage_area_objects_refresh(void);

/* 0x802AFF38 / 0x802AFFF4 - the water tests for a shell's two area bits; each answers 1 while the point is under
 * water (no arguments, the answer in r3).  `stage_water_enabled_ck` is `s32` because `stage/stage_light_blend_set.h` declares it so. */
s32 stage_water_enabled_ck(void);
u32 stage_water_area_ck(void);
/* 0x802AFF58 - bit 1 of the stage flag byte, the second water test. */
/* free: C linkage evidenced - the map row is the unmangled `stage_water_b_enabled_ck` */
bool stage_water_b_enabled_ck(void);

#ifdef __cplusplus
}

/* 0x802AFC84 - the current area number, a C++ free function (the map spells it `get_now_areano__Fv`),
 * so the declaration sits at C++ scope (rule 9).  Every effect setter gates its spawn on it; added
 * with `ef/eft035.cpp` (rule 2: this range owns the address). */
u8 get_now_areano(void);

/* 0x802B0100 - the world-space position of the area-local point `pos` in area `area`, returned by value (the hidden
 * result pointer is `r3`, which is why the map's `get_worldworld_pos__FPQ34nw4r4math4VEC3Uc` - the retail name, carried
 * by the `.sel` export table - spells two parameters for a three-register body). */
nw4r::math::VEC3 get_worldworld_pos(nw4r::math::VEC3* pos, u8 area);
#endif

/* Declarations moved here from `unsplit/stage.h` (docs/plan.md 6.5 rule 2: the owner declares). */
#ifdef __cplusplus
extern "C" {
#endif

extern u8 stage_w[]; /* the block itself, viewed as `StageMapView` by a cast (the band's own idiom) */

/* 0x802ADD78: places the actor's barrel bomb (the place act's variant 0) */
void stg_barrel_bomb_place(struct _PLW* self);
/* 0x802ADE0C: places the actor's trap (the place act's variant 1) */
void stg_trap_place(struct _PLW* self);
/* 0x802ADE8C: fires the slinger's special shell (item 0x180) */
void stg_slinger_special_fire(struct _PLW* self);
#ifdef __cplusplus
}
#endif

/* Quest entry points and gates (GUESS names from the quest callers).  0x802AFC94 / 0x802AFE08: entry point
 * `entry` of map `map` - its position (a static VEC3) and its angle; 0x802B20A4 / 0x802B47B0: the stage gates the
 * special quest elements 2 and 3 wait on; 0x802B085C: the stage's own bonus pick for name index `name`. */
#ifdef __cplusplus
extern "C" {
#endif
nw4r::math::VEC3* stage_entry_pos_get(u8 map, u8 entry);
u32 stage_entry_angle_get(u8 map, u8 entry);
u32 stage_gate_a_ck(void);
u32 stage_gate_b_ck(void);
u8 stage_bonus_pick(u8 name);
/* 0x802AD9CC .. 0x802B2318 - the stage work's reset, the area load and entry, the area slot (0, 1, -1), a cell
 * word of the area grid, and the map's resource and object loads (GUESS names). */
void stage_work_init(void);
s32 stage_area_load(u32 mode, u8 map, u8 area);
s32 stage_area_enter(u8 map, u8 area);
s32 stage_area_slot_get(u8 map, u8 area);
u32 stage_cell_get(u8 i, u8 j);
/* The cell word `stage_cell_get` returns, read byte by byte by its callers (0xFA/0xFF/0xFF marks the gallery
 * cell).  size: 0x4 */
typedef union StageCell {
    /* +0x0 */ u32 word;
    /* +0x0 */ u8 bytes[4];
} StageCell;
void stage_map_res_load(u8 map);
void stage_map_obj_load(u8 map);

/* 0x802AFBA0 - releases stage area slot `slot` (GUESS name). */
void stage_area_slot_release(s8 slot);
/* 0x802AFB10 - the free stage area slot (0 or 1), -1 when both are taken (GUESS name). */
s8 stage_area_free_slot_get(void);

/* 0x802B0B04 */
bool stg_area_flag_ck(u8 index, u8 bit);

/* 0x802B1FDC */
void stage_demo_event_set(void);

/* 0x802AFA40 - frees both side area slots. */
void stage_area_slots_reset(void);
/* 0x802B0420 - the four area effect emitters of the stage block. */
/* free: C linkage evidenced - the map row is the unmangled `stage_effect_block_get` */
struct StageEftSeat* stage_effect_block_get(void);
/* 0x802B0430 - the ceiling height of the current map's area `id` (10000.0f for none). */
f32 stg_area_ceiling_get(u8 id);
/* 0x802B04A0 - the current map's 0xFF-ended joint byte list for area `id` (0 for none). */
/* free: C linkage evidenced - the map row is the unmangled `stage_area_word_get` */
u8* stage_area_word_get(u8 id);
/* 0x802B08DC - the map-6 area-1 model's animation rate target. */
/* free: C linkage evidenced - the map row is the unmangled `stage_anim_rate_target_set` */
void stage_anim_rate_target_set(f32 f);
/* 0x802B0998 - the area event flag `index` names (`stg_area_flag_ck` of its byte pair). */
u32 stg_area_flag_index_ck(u8 index);
/* 0x802B09B8 - sets area `id`'s part flag `j` when the map has that part. */
/* free: C linkage evidenced - the map row is the unmangled `stage_area_flag_set` */
void stage_area_flag_set(u8 id, u8 j);
/* 0x802B45D4 - bit 0 of the stage block's one-shot flag byte. */
/* free: C linkage evidenced - the map row is the unmangled `stage_oneshot_clear_ck` */
s32 stage_oneshot_clear_ck(void);
/* 0x802B45F4 - arms area `index`'s timer. */
void stage_area_timer_arm(u8 index);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_STAGE_STG_W_H */
