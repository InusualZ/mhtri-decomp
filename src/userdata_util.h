/*
 * Declarations for the symbols `src/userdata_util.cpp` owns (docs/plan.md 6.5, rule 2).  The parameters
 * are the owner's `long`, which is the mangling's (`wii_sysmsg_gen__FlPcl`) - `int` would ask for a
 * different symbol.
 */
#ifndef MHTRI_USERDATA_UTIL_H
#define MHTRI_USERDATA_UTIL_H

#include "types.h"
#include "nw4r/math.h"
#include "userdata_util/mtx.h" /* MTX34::MTX34() / set_slot_none - the two this unit's consumers share */
#include "userdata_util/get_qResult_work.h" /* get_qResult_work (leaf header) */
#include "vec3_scale.h" /* vec3_scale (leaf header) */
#include "draw_rect.h" /* _DRAW_RECT_2D_TEX, DrawRect */
#include "vs_user_data.h" /* _vs_user_data */

#ifdef __cplusplus
void wii_sysmsg_gen(long id, char* buf, long a);

/* 0x8004D140 - the quest-result record accessor this range owns (`get_qResult_work__Fv`, a
 * 12-byte `lis`/`addi`/`blr` over the 0x438 B `qResult` buffer `src/userdata_util.cpp` defines).
 * Added with `menu/menu_result.cpp`, whose whole band reads the record (rule 2: the declaration
 * belongs with the owner, which had not declared it yet - `src/lobby/lb_pane_ui.cpp` carried a
 * local copy of this spelling). */
/* (C++ scope: the owner defines it without `extern "C"`, so the map row is the mangling and the
 * declaration reproduces it - `quest/quest_entry.cpp`'s relocations name `get_qResult_work__Fv`.  It is
 * declared in the leaf header `userdata_util/get_qResult_work.h`, included below the guard.) */

/* `_vs_user_data` lives in `vs_user_data.h`, included above. */

/* 0x8004D14C - one of the two 0x100 B VS user slots, or null when the index is out of range (the
 * owner defines it with the same `long` parameter, which is what its mangling `__Fl` asks for).
 * Added with `menu/menu_result.cpp`, its first consumer (rule 2). */
_vs_user_data* get_vsUser_work(long index);
/* 0x8004F508 - nonzero when the two VS user blocks belong to the same player (C++ scope, the map's mangling). */
s32 ck_mydata_vs(_vs_user_data* mine, _vs_user_data* other);
/* 0x8004F5D8 - starts a remote-memory access for player `a` (both arguments are the player). */
void wpad_memory_access_init(u8 a, u8 b);
/* 0x8004F620 - steps the remote-memory write of player `player`'s block: 0 busy, 1 done, negative on failure. */
s32 write_wpad_memory(u8 player, u8 mode);
/* 0x8004FA54 - steps the remote-memory read into `dst`: 0 busy, 1 done, negative on failure. */
s32 read_wpad_memory(_vs_user_data* dst, u8 mode);
#endif

/* 0x80050A90 - `calcVecAng2`, the two-vector angle helper: it loads the two vectors' x/z floats and
 * tail-calls 0x80050A40, so the angle comes back in r3.  Added when `enemy/fn_80147CE0.cpp`
 * registered as a consumer (rule 2); the return is the 16-bit angle its three consumers mask
 * (`clrlwi r3,r3,16`) and sign-extend (`extsh`), spelled `s32` here as `enemy/em003_prog.cpp` does.
 * C++ linkage (outside the `extern "C"` block below): the map name is the mangling, not a plain
 * name, and `enemy/em003_prog.cpp` declares it that way. */
#ifdef __cplusplus
s32 calcVecAng2(VEC3* a, VEC3* b);
/* 0x80050D18 / 0x80051064 - the two nw4r-math helpers this range owns.  C++ linkage (the map names are the
 * manglings of exactly these signatures: `calcVecAngXY__FPQ34nw4r4math4VEC3PUlPUl`, `rotVecY__FPQ34nw4r4math4VEC3Ul`),
 * so they are declared here rather than inside the `extern "C"` block - rule 9.  Consumers used to spell them
 * locally in their own sources. */
void calcVecAngXY(nw4r::math::VEC3* v, u32* x, u32* y);
/* 0x80050B48 - the vector's X (pitch) angle in the low 16 bits of the returned word (`calcVecAngX__FPQ34nw4r4math4VEC3`). */
u32 calcVecAngX(nw4r::math::VEC3* v);
void rotVecY(nw4r::math::VEC3* v, u32 angle);
/* 0x80050FB8 / 0x80051114 - the x- and z-axis rotations beside `rotVecY` (`rotVecX__FPQ34nw4r4math4VEC3Ul`,
 * `rotVecZ__FPQ34nw4r4math4VEC3Ul`); `enemy/em_common.cpp`'s approach step calls them. */
void rotVecX(nw4r::math::VEC3* v, u32 angle);
void rotVecZ(nw4r::math::VEC3* v, u32 angle);
/* 0x80050AA4 / 0x80050B48 - the vector's yaw and pitch (`calcVecAng3__FPQ34nw4r4math4VEC3`,
 * `calcVecAngX__FPQ34nw4r4math4VEC3`): 16-bit angles, masked by their callers (`clrlwi r3,r3,16`). */
s32 calcVecAng3(nw4r::math::VEC3* v);
u32 calcVecAngX(nw4r::math::VEC3* v);
#endif

/* C linkage: the target symbol is the unmangled `mtx34_const_ptr` (.text 0x80051570, a 4-byte `blr`).
 * Moved out of `src/g3d/g3d_anmchr.cpp` on landing (docs/plan.md 6.5, rule 2): that range was
 * written before this owner registered, so its local `extern "C"` declaration was a boundary
 * artefact. */
#ifdef __cplusplus
extern "C" {
u32 userdata_progress_flag_ck(s32 id);
/* 0x8004CDA4 - rebuilds the save's worn equipment records from their equipment-box indices. */
void userdata_worn_refresh(struct Q_UserData* user);
/* 0x8004D3D0 - sets bit `bit` of the equipment record's flag byte in the save's equipment flags. */
void userdata_equip_rec_flag_set(struct _EQUIP* rec, u16 bit);
/* 0x8004D8FC / 0x8004DC2C - whether saved equipment set / bowgun set `index` uses equipment-box record `box`. */
u32 my_set_box_used_ck(struct Q_UserData* user, u16 box, u8 index);
u32 gun_set_box_used_ck(struct Q_UserData* user, u16 box, u8 index);
/* 0x8004D328 - whether the user data `userdata` holds item `id` in its box (`ef/eft052.cpp`'s item box). */
s32 userdata_box_item_ck(struct LbItemDb* userdata, u16 id);
/* 0x8004D4BC - whether flag `bit` of equipment record `rec` is set. */
u32 userdata_equip_rec_flag_ck(struct _EQUIP* rec, u16 bit);
/* 0x8004D210 - sets progress flag `id` (the halfword bit run at +0x47DA `userdata_progress_flag_ck` reads).  GUESS. */
void userdata_progress_flag_set(u32 id);
/* 0x8004D70C - the event-flag test that shares the same table `userdata_progress_flag_ck` reads; added with
 * `src/lobby/fn_802FA9A0.cpp` as the second consumer (it was declared locally by four
 * `src/lobby/*.cpp` files, which is the rule-2 backlog this declaration closes). */
s32 userdata_flag_ck(s32 id);
/* 0x8004DE7C - the hunter-rank cap for the lobby data block `block` (its rank byte and the user record). */
u16 get_hunter_rank_max(const u8* block);
/* 0x8004D774 / 0x8004D79C - sets / tests the save's event bit `event - 9000` (the halfword at +0x52E2).  GUESS
 * names, from the bodies; added with `menu/menu_result.cpp`, their first consumer (rule 2). */
void userdata_event_bit_set(u16 event);
u32 userdata_event_bit_ck(u16 event);
/* 0x8004E424 - credits `points` hunter points to the save (tail call into 0x8004E1C4 with the save block) and
 * returns its rank state.  GUESS name. */
s32 userdata_hunter_points_add(s32 points);
/* 0x8004E4D4 - folds 41 measured sizes (`sizes`, a stride-4 run) into the save's records: `which` 0 keeps the
 * smallest, 1 the largest.  GUESS name. */
void userdata_size_records_update(const u16* sizes, u8 which);
/* 0x8004E634 - the crown class of a monster size: 0xFF when the monster has no size table, else 0..3.  GUESS
 * name. */
u8 monster_size_crown_get(u8 monster, u16 size);
/* 0x8004E8BC / 0x8004E8E8 - ORs the two unlock words into `system_w`'s announced set / raises the unlock bit
 * an event id maps to in the root move work's +0x148 words.  GUESS names. */
void unlock_seen_mark(const u32* bits);
void unlock_bit_raise(u8 event);
#endif
/* 0x8004D0E8 - clamp `*value += delta` into [0, 9999999], the score/point accumulator the VS result
 * and skill bands credit.  The owner defines it at C linkage, so the declaration sits inside the
 * `extern "C"` region (rule 2: added with `menu/menu_result.cpp`, its second consumer). */
void score_add_clamped(s32 delta, s32* value);
u32 mtx34_const_ptr(u32);
/* 0x8005220C - an 8-byte `fabs f1,f1; blr` helper (caller: `gx/fn_8009ACE4.c`, rule 2: this range
 * owns the address). */
f32 abs_f32(f32 value);
/* The VEC3 helpers this range owns, added when `src/ef/ef_util.cpp` registered as a consumer (rule 2).
 * Signatures are the owners' own bodies, not the call sites' guesses: 0x80050EDC is the squared length
 * (`ps_mul`/`ps_madd`/`ps_sum0` of the vector with itself), 0x80050F24 the length (`PSVECMag`),
 * 0x80051424 the scale-by-scalar (`out = in * s`), 0x80051820 the cross product (returns `out`),
 * 0x80052214 the dot product, 0x80050BC0 the square root (`x * FrSqrt(x)`). */
f32 vec3_length_sq(const f32* v);
f32 vec3_len(const f32* v);
void vec3_scale_by(f32* out, const f32* in, f32 s);
f32* vec3_cross(f32* out, const f32* a, const f32* b);
f32 vec3_dot(const f32* a, const f32* b);
/* 0x80050BC0 - the square root: `x * FrSqrt(x)` for x > 0, 0 for x == 0, and a `nw4r::db::Warning`
 * for x < 0.  ONE float argument, settled from the callee's own body (it reads only f1 and never
 * touches f2), not from the call sites: the `f2` a retail caller materialises before the call is the
 * hoisted common subexpression `1.0f - t` that its `else` branch reuses (ef_disc 0x800CCA7C/0x800CCA98,
 * ef_cylinder 0x800CBD20/0x800CBD3C).  The `(f32, f32)` spelling this symbol used to carry in
 * `ef.h` was the wrong view and made every TU including both headers fail to compile. */
f32 sqrt_f32(f32 x);
/* 0x8005024C - the `SinFIdx` wrapper `enemy/em015_prog.cpp`'s `em015_tev_color_update` alpha computation calls: it narrows
 * its argument to u16 (`clrlwi r3,r3,16`), scales the `anim_tick_angle` result and returns
 * `nw4r::math::SinFIdx`, so the signature is `(u16) -> f32` (settled from the callee's own body,
 * docs/plan.md 6.5 rule 6). */
f32 sin_idx_get(u16 idx);
/* 0x80050CF4 - the SDK vector subtract (`ps_sub` on two paired loads): `dst = a - b`. */
void PSVECSubtract(f32* dst, const f32* a, const f32* b);
/* 0x800504D4/0x8005050C - the two GX pipe-setup helpers `g3d/g3d_state.cpp` calls (rule 2, moved
 * out of that unit's local extern block on landing). */
void mtx34_identity(void* pOut);
/* 0x80051574 - `dst = dst * src` (the 3x4 matrix product) and 0x80050AF4 - the packed angle word of a
 * direction vector. */
void mtx34_concat_assign(MTX34* dst, const MTX34* src);
s32 vec3_angle_xy(const f32* v);
/* `MTX34::MTX34()` (0x8005050C) and `set_slot_none` (0x8004CAD8) live in `userdata_util/mtx.h`, included
 * below - this header's other declarations still disagree with several consumers, so a band that
 * only needs those two takes the light one. */
/* 0x80052BC0/0x800534B0 - the `ResTex`/`ResPltt` value-type constructors the
 * `g3d/g3d_resanmtexsrt.cpp` `ResFile` accessors use (rule 2: declared in their owner's header). */
void* res_tex_ctor(void* out, u32 v);
void* res_pltt_ctor(void* out, u32 v);
/* 0x80052B84/0x80053A90 - assign one `ResTex`/`ResPltt` handle from another (the source is the word a
 * `ResFile` lookup returned); 0x800528DC - whether the texture has a palette (colour-indexed format);
 * 0x80052844 - stores the texture/palette pair in the draw-shape work's slot `index` (the palette handle
 * only when the texture has one); 0x800529A0 - clears the work's texture slots `first`..`last`.  Added
 * with `quest/arenatask.cpp`'s `arena_resource_load` (rule 2: this range owns the addresses). */
#ifdef __cplusplus
u32* res_tex_assign(u32* dst, const u32& src);
u32* res_pltt_assign(u32* dst, const u32& src);
#endif
void draw_shape_tex_slot_set(const u32* tex, const u32* pltt, u16 index, s8 flag);
void draw_shape_tex_slots_clear(u32 first, u32 last);
/* 0x80050508 - the 4-byte `blr` twin of __ct__Q34nw4r4math5MTX34Fv.  Its body does not touch r3, and the retail
 * call sites use the pointer it hands back as the following call's first argument
 * (`GXLoadTexMtxImm(mtx34_get_ptr(&mtx), id, ...)` in `src/g3d/g3d_gpu.cpp`, `GXLoadPosMtxImm(
 * mtx34_get_ptr(&mtx), 0)` in `src/ef/ef_drawlinestrategy.cpp`), so the pointer-returning shape is the
 * one the target's call sites require (added when `src/g3d/g3d_gpu.cpp` registered as the consumer). */
void* mtx34_get_ptr(void* pOut);
/* 0x80050EF4 - the two-pointer distance helper: r3 and r4 are the two `VEC3*` (its body moves r3
 * into r5 and calls `__mi__Q34nw4r4math4VEC3CFRCQ34nw4r4math4VEC3(&out, r4, r3)`, then `vec3_len(&out)`), so it takes two
 * pointers and returns the float.  Moved here from `enemy/em003_prog.cpp` on landing (rule 2):
 * this unit owns the address, and the three-argument form the consumer used was wrong
 * (`enemy/em003_prog` sets only r3/r4). */
f32 vec3_distance(void* a, void* b);
/* 0x80050CA0 / 0x80050F80 - the vector difference and the distance between two positions, both owned here.
 * Signatures are the CALLEES' OWN BODIES, not the callers' guesses: `__mi__Q34nw4r4math4VEC3CFRCQ34nw4r4math4VEC3(out, a, b)` is
 * `VEC3::VEC3()(out); PSVECSubtract(out, a, b)`, and `calcVecDistXZ(a, b)` calls `__mi__Q34nw4r4math4VEC3CFRCQ34nw4r4math4VEC3(&local, b, a)`
 * then the length helper `vec3_len(&local)`, i.e. `|a - b|`.  Ten consumer files used to declare these
 * locally (four spellings, one of them a `MTX34*` misnomer); they now include this header, so the home is
 * here.  All parameters are pointers - a declaration cannot change a call site's codegen. */
f32 calcVecDistXZ(const void* a, const void* b);
f32 calcVecDistXZ(const void* a, const void* b);
/* 0x80050EAC - the SQUARED distance between two positions (the callers compare it against a squared
 * radius constant, e.g. `enemy/fn_801B0010.cpp` against `lbl_80798B3C` = 2250000.0f = 1500^2). */
f32 vec3_dist_sq(const void* a, const void* b);
/* 0x80051378 - the three-pointer vector helper this range owns (unmangled `__pl__Q34nw4r4math4VEC3CFRCQ34nw4r4math4VEC3`, so C
 * linkage).  Its body saves r3/r4/r5, zeroes the first through `VEC3::VEC3()`, then tail-forwards all
 * three to `vec3_add_ps`, i.e. `void (VEC3*, VEC3*, VEC3*)`; added with its first consumer
 * (rule 2) - the owner header did not declare it yet. */
/* 0x80050850 - the in-place normaliser this range owns (unmangled `vec3_normalize_into`, so C
 * linkage).  Its body saves r3/r4 in r29/r30, hands r3 to `PSVECNormalize`'s `src` (r3) and
 * r4 to its `dst` (the target body reads 0(r3)/8(r3) and stores 0(r4)/8(r4)), then restores
 * `mr r3,r29`, so the shape is `dst = normalize(src); return dst;`: two pointers, the source
 * read-only, the destination returned.  Declared here because this unit owns the address
 * (rule 2).  `void*`/`const void*` is the spelling every call site reaches without a cast
 * (`ef`, `g3d` and `enemy` callers mix `VEC3*` and `void*` pointers) - the body moves
 * pointers and cannot distinguish them. */
void* vec3_normalize_into(void* dst, const void* src);
/* 0x80052370 - the animation key-frame reader the C++ pair below sits beside (plain `fn_` map name,
 * so it stays at C linkage).  Added with `lobby/lb_equip_page.cpp`. */
void anim_key_curve_eval(f32* keys, f32 frame, f32* out0, f32* out1);
/* 0x800513CC / 0x80050028 / 0x80051EE0 / 0x800513F0 - the four vector helpers the `Pl` hit tests and
 * the `ef`/`enemy` effect code call (rule 2: this range owns the addresses).  `vec3_add_ps(out, a, b)`
 * is the paired-single add `out = a + b`, `vec3_copy(out, src)` the field-by-field three-float copy,
 * `vec3_scale(out, in, s)` the scale (`VEC3::VEC3()` then `vec3_scale_by`; in its leaf header), and `vec3_scale_in_place` the
 * in-place scale.  Added with `Pl/fn_8028F66C.cpp`, the first consumer to need them here.  The
 * parameter spellings are the ones the consumers that already include this header declare
 * (`ef/fn_801173AC.cpp`, `enemy/fn_801B7020.cpp`, `enemy/em033_prog.cpp`): `vec3_scale_in_place`'s return
 * value is ignored at every call site in the tree, so it is declared `void` - a `VEC3*` return here
 * would be a second overload and `(10505) illegal overloading`. */
void vec3_add_ps(VEC3* out, VEC3* a, VEC3* b);
void vec3_copy(VEC3* out, const VEC3* src);
void vec3_scale_in_place(VEC3* v, f32 scale);
/* 0x80053960 / 0x80054178 - the two draw-shape helpers the cockpit band (`menu/fn_802E4978.cpp`,
 * 0x802E4978-0x802E7408) calls (rule 2: this range owns the addresses; the signatures are that
 * consumer's call sites, neither body being written yet).  0x80053960 sets a four-word colour run on
 * the draw-shape state, 0x80054178 takes the 2D vertex pair it rewrites. */
void drawshape_set_corner_colors(u32, s32, s32, u32);
void drawshape_set_offset_ivec2(s16* pos);
/* 0x800501B4 / 0x800501E4 - the animation clock's cosine and its angle: `t` is a tick count (16-bit wrapped). */
f32 anim_tick_cos(u16 t);
f32 anim_tick_angle(u16 t);

/* `_DRAW_RECT_2D_TEX` and `DrawRect` live in `draw_rect.h`, included above. */

/* The draw-shape band's setters the cockpit quest HUD drives (0x80053xxx-0x80054xxx); names are guesses from
 * the callers (the owner's bodies are not written yet).  The vec2 arguments are two-float pairs. */
void draw_rect_2d_tex_init(_DRAW_RECT_2D_TEX* rect, const s16* pos, u16 width, u16 height, u32 color, const s16* uv0,
                           const s16* uv1); /* 0x8005265C */
void draw_rect_2d_tex_by_id(const _DRAW_RECT_2D_TEX* rect, u16 tex_no); /* 0x80053770 */
void drawshape_set_vertex_array_f32(const f32* verts);                     /* 0x800538CC */
void drawshape_set_color_array(const u32* colors);                         /* 0x80053994 */
void drawshape_copy_vec2(f32* dst, const f32* src);                        /* 0x80053CF8 */
void drawshape_set_texture_array_f32(u16 tex_no, const f32* uvs);          /* 0x80053D0C */
void drawshape_set_tex_scale_uniform(const f32* offset, f32 scale, u16 angle); /* 0x80053FC0 */
void drawshape_set_scale_ivec2(const s16* offset, const f32* scale);       /* 0x80053FF4 */
void drawshape_set_offset_uniform(f32 scale, const f32* offset);           /* 0x800541DC */
void drawshape_set_offset_f32(const f32* scale, const f32* offset);        /* 0x8005420C */
void drawshape_set_tex_offset_uniform(f32 scale, const f32* offset);       /* 0x8005442C */
void drawshape_set_tex_offset_f32(const f32* scale, u16 tex_no, const f32* offset); /* 0x8005445C */
/* Added by `enemy/em022_prog.cpp` (rule 2: the declaration belongs with the owner TU, which
 * had not declared it yet). */
s32 calcVecAngX2(void* a, void* b);
#ifdef __cplusplus
void capsule_box_from_points(VEC3* start, VEC3* end, f32 radius, nw4r::math::CAPSULE* out);
#endif
/* 0x8004EAF4 - the 16-byte struct copy MWCC emits for a four-word assignment (`dst[0..3] = src[0..3]`)
 * as four separate word moves.  Added with `menu/menu_row.cpp`, its consumer (rule 2). */
void place_rec_copy(void* dst, const void* src);
/* 0x8004EA58 - the 8-row item table's insert: it fills the first empty row with the caller's 16-byte
 * record, and when every row is full shifts the table down one row and writes the record into the
 * last.  Added with `menu/menu_row.cpp`, its consumer (rule 2). */
void userdata_item_row_push(const void* entry);

/* 0x8004F3B4 - stores the byte sum of VS user block `index`'s first 0xFC bytes in its `checksum_0xFC` (GUESS name). */
void vs_user_checksum_set(u8 index);
/* 0x8004FC80 - packs item-box page `page` (a 0x2DC-byte record) out of the lobby world block (GUESS name: its caller
 * is the network box-page check request). */
void exportItemBoxPage(u8* record, s32 page);
/* 0x8004FD6C - packs the equipment set (a 0xF0-byte record) out of the lobby world block (GUESS name). */
void exportEquipRecord(u8* record);

/* 0x800526F8 - copies the 4-byte coordinate pair at the head of `src` into `dst`. */
/* untyped: a byte range, the coordinate pair at the head of either a position or a sprite record */
void uv_pair_copy(void* dst, const void* src);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
/* 0x80050F48 - the squared xz distance between two vectors, added with the same consumer.
 * C++ linkage at global scope (outside the `extern "C"` block above): the map name is the mangling
 * (`calcDistanceSqXZ__FPQ34nw4r4math4VEC3PQ34nw4r4math4VEC3`). */
f32 calcDistanceSqXZ(VEC3* a, VEC3* b);

/* 0x800514AC - the `out = mtx * v + trans` helper (map name
 * `mulVecMatAddTrans__FPQ34nw4r4math4VEC3PQ34nw4r4math5MTX34`, so C++ linkage at global scope).
 * Added with `enemy/fn_8019ED34.cpp`, its consumer (rule 2/9). */
void mulVecMatAddTrans(VEC3* v, MTX34* m);

/* 0x800500CC / 0x80050364 - build the rotation about X / Z by the angle word `angle` into `m` (map
 * manglings `rotMatrixX__FUlPQ34nw4r4math5MTX34` / `rotMatrixZ__...`). */
void rotMatrixX(u32 angle, MTX34* m);
void rotMatrixZ(u32 angle, MTX34* m);
/* 0x8005027C - the same about Y (`rotMatrixY__FUlPQ34nw4r4math5MTX34`). */
void rotMatrixY(u32 angle, MTX34* m);

/* 0x80050990 - build an MTX34 from the Z-X-Y Euler triple `_CP_VECTOR`.  The address sits between the
 * registered `equip_record_wear.cpp` and `draw_shape.cpp` units, so no unit owns it yet; the callers are
 * `ef/eft053.cpp` and `Pl/pl_act.cpp` (which declared its own copy before this header carried it). */
struct _CP_VECTOR;
void cpSetRotMatrixZXY(_CP_VECTOR* rot, MTX34* mtx);
/* 0x800508B0 - builds an MTX34 from the rotation triple `rot` (`cpSetRotMatrix__FP10_CP_VECTORPQ34nw4r4math5MTX34`). */
void cpSetRotMatrix(_CP_VECTOR* rot, MTX34* mtx);
/* 0x80050928 - the same from the Y-X-Z Euler triple (C linkage: the map row is the plain name).  Added with
 * `ef/eft050.cpp`. */
extern "C" void cpSetRotMatrixYXZ(_CP_VECTOR* ang, MTX34* mtx);

/* 0x80050F80 - the squared distance between two 3-float vectors (`userdata_util.cpp`'s range).  The
 * same signature `ai/fn_802D0F34.h` carries, so a TU including both sees one declaration.  Added
 * with `ef/eft053.cpp`. */
f32 calcVecDistXZ(const void* a, const void* b);

/* 0x80050E70 - copy the engine's `Vec` into an nw4r `VEC3` (map mangling
 * `vec_to_mh_vec3__FPQ34nw4r4math4VEC3P3Vec`).  Added with `ef/eft053.cpp`, whose state machines
 * convert the family's placement-table entries. */
struct Vec;
void vec_to_mh_vec3(VEC3* dst, struct Vec* src);
/* 0x800508A8 - returns the nw4r `VEC3` as the SDK's `Vec` (the same three floats). */
extern "C" struct Vec* vec3_to_vec(nw4r::math::VEC3* pSelf);

/* 0x80052300 / 0x80052408 - the animation key-frame readers (map manglings `getKeyData__FPff` /
 * `getKeyData3__FPffPfPfPf`), so C++ linkage at global scope, outside the `extern "C"` block.
 * Added with `lobby/lb_equip_page.cpp`. */
f32 getKeyData(f32* keys, f32 frame);
void getKeyData3(f32* keys, f32 frame, f32* out0, f32* out1, f32* out2);
#endif

#ifdef __cplusplus
/* 0x8004D17C/0x8004D190 - clear the Fq result work / the quest result work.  C++ free functions, the map's
 * `clear_FqResult_work__Fv` and `clear_qResult_work__Fv`.  Added with `quest/arenatask.cpp` (rule 2). */
void clear_FqResult_work(void);
void clear_qResult_work(void);
#endif

#ifdef __cplusplus
/* The save block's quest-stat record (16 bytes), copied whole by `quest_stat_copy`; `quest/quest_entry.h`
 * names its fields. */
struct Q_QuestStat;
extern "C" {
/* 0x8004E434 / 0x8004E484 - add 41 halfword counts into the save block's record set a (+0x39C0) / b
 * (+0x3AC0), each clamped to 9999.  Names are GUESSes from the destination sets. */
void userdata_record_a_count_add(const u16* counts);
void userdata_record_b_count_add(const u16* counts);
/* 0x8004E700 - stores a quest stat into the save block's own record (+0x3F28). */
void userdata_quest_stat_set(const Q_QuestStat* src);
/* 0x8004E710 - copies one 16-byte quest stat. */
void quest_stat_copy(Q_QuestStat* dst, const Q_QuestStat* src);
/* 0x8004FFA4 - a bare `b strstr`: the first occurrence of `needle` in `haystack`, or NULL (GUESS name; the
 * network message layout tests it against its tag names). */
char* findSubstring(const char* haystack, const char* needle);
}
#endif

/* Declarations `enemy/em020_prog.cpp` calls (its lobby/quest bands). */
#ifdef __cplusplus
struct LobbyFriendList;
struct LobbyTimerRow;
extern "C" {
void lobby_friend_list_sort(struct LobbyFriendList* list);
void lobby_friend_row_copy(struct LobbyTimerRow* dst, const struct LobbyTimerRow* src);
}
#endif


#endif /* MHTRI_USERDATA_UTIL_H */
