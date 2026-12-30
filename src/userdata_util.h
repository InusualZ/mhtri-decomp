/*
 * Declarations for the symbols `src/userdata_util.cpp` defines (rule 2), spelled as the definitions are: the
 * save-block (user data) helpers, the VS user and remote-memory blocks and the game math library.  The C++-scope
 * rows are the map's manglings, so their parameter types are the manglings' (`wii_sysmsg_gen__FlPcl`).
 */
#ifndef MHTRI_USERDATA_UTIL_H
#define MHTRI_USERDATA_UTIL_H

#include "types.h"
#include "nw4r/math.h"
#include "draw_rect.h"   /* _DRAW_RECT_2D_TEX, DrawRect */
#include "vs_user_data.h" /* _vs_user_data */

struct Q_UserData;
struct _EQUIP;
struct Q_SizeRecord;
struct Q_QuestStat;
struct Q_ResultWork;
struct Q_ItemRow;
struct Q_ArenaRow;
struct Q_FriendRow;
struct LobbyFriendList;
struct LobbyTimerRow;
struct _PLW;
struct _CP_VECTOR;
struct Vec;
struct FqResultWork;
/* The two network export records (`userdata_util.cpp` defines them). */
struct ItemBoxPageRecord;
struct EquipExportRecord;

#ifdef __cplusplus
extern "C" {
#endif

s32 set_slot_none(struct Q_UserData* user, u8 kind); /* 0x8004CAD8 */
void userdata_worn_unwearable_clear(struct Q_UserData* user); /* 0x8004CB74 */
u8 userdata_equip_mask_get(struct Q_UserData* user); /* 0x8004CC98 */
u32 equip_wearable_ck(struct Q_UserData* user, struct _EQUIP* rec); /* 0x8004CCD0 */
u32 userdata_box_kind_ck(struct Q_UserData* user, u16 index, u8 kind); /* 0x8004CD70 */
void userdata_worn_refresh(struct Q_UserData* user); /* 0x8004CDA4 */
u32 userdata_box_empty_ck(struct Q_UserData* user, u16 index); /* 0x8004D0BC */
void userdata_hunter_equip_set(struct Q_UserData* user, u8 equip); /* 0x8004D0D8 */
void userdata_hunter_hair_set(struct Q_UserData* user, u8 hair); /* 0x8004D0E0 */
void score_add_clamped(s32 delta, s32* value); /* 0x8004D0E8 */
struct FqResultWork* get_FqResult_work(void); /* 0x8004D134 */
void vs_user_work_clear_all(void); /* 0x8004D1A4 */
void vs_user_work_clear(u8 index); /* 0x8004D1F0 */
void userdata_progress_flag_set(s32 id); /* 0x8004D210 */
void userdata_progress_flag_clear(s32 id); /* 0x8004D244 */
u32 userdata_progress_flag_ck(s32 id); /* 0x8004D27C */
void userdata_item_seen_set(struct Q_UserData* user, u16 item); /* 0x8004D2B4 */
u32 item_bit_ck(const u32* bits, u16 item); /* 0x8004D2E8 */
u32 userdata_box_item_ck(struct Q_UserData* user, u16 id); /* 0x8004D328 */
void userdata_zenny_add(s32 amount); /* 0x8004D334 */
void userdata_equip_flag_set(u8 kind, u16 item, u16 bit); /* 0x8004D378 */
void userdata_equip_rec_flag_set(struct _EQUIP* rec, u16 bit); /* 0x8004D3D0 */
void userdata_equip_flag_clear(u8 kind, u16 item, u16 bit); /* 0x8004D3E8 */
void userdata_equip_rec_flag_clear(struct _EQUIP* rec, u16 bit); /* 0x8004D444 */
u32 userdata_equip_flag_ck(u8 kind, u16 item, u16 bit); /* 0x8004D45C */
u32 userdata_equip_rec_flag_ck(struct _EQUIP* rec, u16 bit); /* 0x8004D4BC */
void userdata_item_new_marks_clear(void); /* 0x8004D4D4 */
u16 event_flag_index_get(u16 event); /* 0x8004D5FC */
void userdata_event_flag_set(u16 event); /* 0x8004D640 */
void quest_clear_event_flag_set(void); /* 0x8004D698 */
u32 userdata_flag_ck(u16 event); /* 0x8004D70C */
void userdata_event_bit_set(u16 event); /* 0x8004D774 */
u32 userdata_event_bit_ck(u16 event); /* 0x8004D79C */
void my_set_clear(struct Q_UserData* user, u8 index); /* 0x8004D7C8 */
void my_set_store(struct Q_UserData* user, u8 index); /* 0x8004D80C */
u32 my_set_used_ck(struct Q_UserData* user, u8 index); /* 0x8004D86C */
u32 my_set_any_ck(struct Q_UserData* user); /* 0x8004D89C */
u32 my_set_box_used_ck(struct Q_UserData* user, u16 box, u8 index); /* 0x8004D8FC */
u32 my_set_record_used_ck(struct Q_UserData* user, u16 box); /* 0x8004D9C0 */
void box_index_swap(u16* slot, u16 a, u16 b); /* 0x8004DA30 */
void my_set_equip_id_swap(struct Q_UserData* user, u16 a, u16 b); /* 0x8004DA5C */
void gun_set_clear(struct Q_UserData* user, u8 index); /* 0x8004DB40 */
void gun_set_store(struct Q_UserData* user, u8 index); /* 0x8004DB6C */
u32 gun_set_used_ck(struct Q_UserData* user, u8 index); /* 0x8004DB9C */
u32 gun_set_any_ck(struct Q_UserData* user); /* 0x8004DBCC */
u32 gun_set_box_used_ck(struct Q_UserData* user, u16 box, u8 index); /* 0x8004DC2C */
u32 gun_set_record_used_ck(struct Q_UserData* user, u16 box); /* 0x8004DC80 */
void my_set_gun_id_swap(struct Q_UserData* user, u16 a, u16 b); /* 0x8004DCF0 */
u8 userdata_rank_band_get(void); /* 0x8004DD74 */
u32 userdata_online_first_set(void); /* 0x8004DDA4 */
u32 hunter_rank_enabled_ck(void); /* 0x8004DDCC */
u32 hunter_rank_points_get(u16 rank); /* 0x8004DDD4 */
u16 get_hunter_rank_max(struct Q_UserData* user); /* 0x8004DE7C */
void userdata_hunter_rank_info_get(u16* rank, u32* points, u32* next); /* 0x8004DF10 */
void hunter_rank_progress_flags_set(u16 rank); /* 0x8004DFFC */
void userdata_hunter_points_hold(struct Q_UserData* user, u16 rank); /* 0x8004E18C */
s32 userdata_hunter_points_apply(struct Q_UserData* user, s32 points); /* 0x8004E1C4 */
s32 userdata_hunter_points_add(s32 points); /* 0x8004E424 */
s32 userdata_hunter_points_add_to(struct Q_UserData* user, s32 points); /* 0x8004E430 */
void userdata_record_a_count_add(const u16* counts); /* 0x8004E434 */
void userdata_record_b_count_add(const u16* counts); /* 0x8004E484 */
void userdata_size_records_update(const struct Q_SizeRecord* sizes, u8 which); /* 0x8004E4D4 */
void userdata_hunt_count_add(u8 monster, u16 count); /* 0x8004E568 */
void userdata_capture_count_add(u8 monster, u16 count); /* 0x8004E5A4 */
void userdata_size_record_set(u8 monster, u16 size); /* 0x8004E5E0 */
u8 monster_size_crown_get(u8 monster, u16 size); /* 0x8004E634 */
void userdata_quest_stat_set(const struct Q_QuestStat* src); /* 0x8004E700 */
void quest_stat_copy(struct Q_QuestStat* dst, const struct Q_QuestStat* src); /* 0x8004E710 */
void unlock_seen_clear(void); /* 0x8004E744 */
void gallery_close(s32 id); /* 0x8004E7A4 */
void unlock_seen_mark(const u32* bits); /* 0x8004E8BC */
void unlock_bit_raise(u8 event); /* 0x8004E8E8 */
u32 gallery_open_ck(u8 id); /* 0x8004E994 */
struct Q_ItemRow* userdata_item_rows_get(void); /* 0x8004EA24 */
void userdata_item_row_push(const struct Q_ItemRow* row); /* 0x8004EA58 */
void place_rec_copy(struct Q_ItemRow* dst, const struct Q_ItemRow* src); /* 0x8004EAF4 */
u32 item_se_ck(u16 item); /* 0x8004EB18 */
void userdata_arena_rows_export(u8* dst); /* 0x8004EC44 */
void userdata_arena_rows_import(const u8* src); /* 0x8004ECAC */
struct Q_ArenaRow* userdata_arena_row_get(s32 index); /* 0x8004ED14 */
void lobby_friend_list_sort(struct LobbyFriendList* list); /* 0x8004ED4C */
void lobby_friend_row_copy(struct LobbyTimerRow* dst, const struct LobbyTimerRow* src); /* 0x8004EF9C */
void userdata_friend_row_copy(struct Q_FriendRow* dst, const struct Q_FriendRow* src); /* 0x8004EFF8 */
struct _vs_user_data* vs_user_slot_get(u8 index); /* 0x8004F074 */
void vs_user_name_copy(struct _PLW* plw, u8 index); /* 0x8004F2FC */
void vs_user_checksum_set(u8 index); /* 0x8004F3B4 */
u32 userdata_vs_match_ck(struct Q_UserData* user, struct _vs_user_data* vs); /* 0x8004F448 */
void wpad_game_title_set(const u16* title); /* 0x8004F5D0 */
s32 wpad_game_title_get(s32 chan, u16** title); /* 0x8004F5D4 */
void wpad_memory_callback(s32 chan, s32 result); /* 0x8004F608 */
void exportItemBoxPage(struct ItemBoxPageRecord* rec, s32 page); /* 0x8004FC80 */
void exportEquipRecord(struct EquipExportRecord* rec); /* 0x8004FD6C */
char* findSubstring(const char* haystack, const char* needle); /* 0x8004FFA4 */
void vec3_copy(VEC3* dst, const VEC3* src); /* 0x80050028 */
void cp_vector_to_rad(const struct _CP_VECTOR* ang, VEC3* out); /* 0x80050044 */
f32 anim_tick_cos(u16 angle); /* 0x800501B4 */
f32 anim_tick_angle(u16 angle); /* 0x800501E4 */
f32 sin_idx_get(u16 angle); /* 0x8005024C */
MTX34* mtx34_identity(MTX34* mtx); /* 0x800504D4 */
f32 (*mtx34_get_ptr(MTX34* mtx))[4]; /* 0x80050508 */
void rotMatrixXYZ(struct _CP_VECTOR* ang, MTX34* mtx); /* 0x80050620 */
MTX34* mtx34_scale_in_place(MTX34* mtx, const VEC3* scale); /* 0x80050708 */
f32 sqrtf_thunk(f32 x); /* 0x80050714 */
VEC3* vec3_normalize_into(VEC3* dst, const VEC3* src); /* 0x80050850 */
struct Vec* vec3_to_vec(VEC3* v); /* 0x800508A8 */
const struct Vec* vec3_to_const_vec(const VEC3* v); /* 0x800508AC */
MTX34* mtx34_rot_xyz_rad(MTX34* mtx, f32 x, f32 y, f32 z); /* 0x80050914 */
void cpSetRotMatrixYXZ(struct _CP_VECTOR* ang, MTX34* mtx); /* 0x80050928 */
u32 calc_xz_angle(f32 x0, f32 z0, f32 x1, f32 z1); /* 0x80050A40 */
u32 vec3_angle_xy(const VEC3* v); /* 0x80050AF4 */
f32 sqrt_f32(f32 x); /* 0x80050BC0 */
s32 calcVecAngX2(VEC3* from, VEC3* to); /* 0x80050C40 */
void PSVECSubtract(VEC3* out, const VEC3* a, const VEC3* b); /* 0x80050CF4 */
u32 calcMtxAngX(MTX34* mtx); /* 0x80050DE4 */
u32 calcMtxAng3(MTX34* mtx); /* 0x80050E60 */
f32 vec3_dist_sq(const VEC3* a, const VEC3* b); /* 0x80050EAC */
f32 vec3_length_sq(const VEC3* v); /* 0x80050EDC */
f32 vec3_distance(const VEC3* a, const VEC3* b); /* 0x80050EF4 */
f32 vec3_len(const VEC3* v); /* 0x80050F24 */
f32 calcVecDistXZ(VEC3* a, VEC3* b); /* 0x80050F80 */
f32 vec3_clamp_distance(VEC3* center, VEC3* pos, f32 limit); /* 0x800512C0 */
void vec3_add_ps(VEC3* out, const VEC3* a, const VEC3* b); /* 0x800513CC */
VEC3* vec3_scale_in_place(VEC3* v, f32 scale); /* 0x800513F0 */
void vec3_scale_by(VEC3* out, const VEC3* in, f32 scale); /* 0x80051424 */
VEC3* mtx34_mult_vec3(VEC3* out, const MTX34* mtx, const VEC3* v); /* 0x800514FC */
const f32 (*mtx34_const_ptr(const MTX34* mtx))[4]; /* 0x80051570 */
void mtx34_concat_assign(MTX34* dst, const MTX34* src); /* 0x80051574 */
void mtx34_basis_set(MTX34* mtx, const VEC3* x_dir, const VEC3* y_dir); /* 0x80051740 */
VEC3* vec3_cross(VEC3* out, const VEC3* a, const VEC3* b); /* 0x80051820 */
void mtx34_blend(MTX34* out, const MTX34* a, const MTX34* b, f32 wa, f32 wb, u8 keep_unit); /* 0x80051894 */
void vec3_random_offset(VEC3* out, const VEC3* center, f32 radius, u8 mode); /* 0x80051B7C */
void vec3_polar_offset(VEC3* out, const VEC3* center, f32 dist, u16 yaw); /* 0x80051C70 */
void vec3_polar_offset2(VEC3* out, const VEC3* center, f32 dist, u16 pitch, u16 yaw); /* 0x80051D14 */
void vec3_segment_offset(VEC3* out, const VEC3* a, const VEC3* b, f32 dist, f32 t, u16 yaw); /* 0x80051DD8 */
void vec3_segment_offset2(VEC3* out, const VEC3* a, const VEC3* b, f32 dist, f32 t, u16 pitch, u16 yaw); /* 0x80051F34 */
u32 vec3_segment_box_ck(const VEC3* p, const VEC3* a, const VEC3* b, f32 size, f32 half_width); /* 0x80052034 */
f32 abs_f32(f32 value); /* 0x8005220C */
f32 vec3_dot(const VEC3* a, const VEC3* b); /* 0x80052214 */
void vec3_lerp(VEC3* out, const VEC3* a, const VEC3* b, f32 t); /* 0x80052234 */
f32 hermite_interp(f32 t, f32 p0, f32 t0, f32 m0, f32 p1, f32 t1, f32 m1); /* 0x80052288 */
void anim_key_curve_eval(f32* keys, f32 frame, f32* out0, f32* out1); /* 0x80052370 */
void vec3_move_damp(const VEC3* from, const VEC3* to, const VEC3* dir, f32 k, VEC3* out); /* 0x800524C0 */
void ivec2_set(s16* pt, s16 x, s16 y); /* 0x800525E4 */
void draw_rect_set(struct DrawRect* rect, s16 x, s16 y, u16 w, u16 h, u32 color); /* 0x800525F0 */
void draw_rect_2d_tex_init(struct _DRAW_RECT_2D_TEX* rect, const s16* pos, u16 w, u16 h, u32 color, const s16* uv0, const s16* uv1); /* 0x8005265C */
void tex_uv_copy(s16* dst, const s16* src); /* 0x800526E4 */
void uv_pair_copy(s16* dst, const s16* src); /* 0x800526F8 */

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" void capsule_box_from_points(VEC3* start, VEC3* end, f32 radius, nw4r::math::CAPSULE* out); /* 0x8004FFC8 */

struct Q_UserData* get_userdata(void); /* 0x8004D120 */
struct Q_ResultWork* get_qResult_work(void); /* 0x8004D140 */
struct _vs_user_data* get_vsUser_work(s32 index); /* 0x8004D14C */
void clear_FqResult_work(void); /* 0x8004D17C */
void clear_qResult_work(void); /* 0x8004D190 */
void gallery_bit_off(long bit); /* 0x8004E75C */
void gallery_open(u8 id); /* 0x8004E824 */
void gallery_def_set(void); /* 0x8004E8A4 */
void set_mydata2vs(u8 index, u8 new_seed); /* 0x8004F08C */
s32 ck_mydata_vs(struct _vs_user_data* mine, struct _vs_user_data* other); /* 0x8004F508 */
void wpad_memory_access_init(u8 player, u8 chan); /* 0x8004F5D8 */
s32 write_wpad_memory(u8 player, u8 mode); /* 0x8004F620 */
/* free: retail C++ global function (map mangling read_wpad_memory__FP13_vs_user_dataUc), not a member */
s32 read_wpad_memory(struct _vs_user_data* dst, u8 mode); /* 0x8004FA54 */
s32 wii_sysmsg_gen(long id, char* out, long unused); /* 0x8004FE88 */
void setVector3(VEC3* v, f32 x, f32 y, f32 z); /* 0x8004FFA8 */
void vec_to_mh_vec3(VEC3* dst, struct Vec* src); /* 0x8004FFB8 */
void rotMatrixX(u32 angle, MTX34* mtx); /* 0x800500CC */
void rotMatrixY(u32 angle, MTX34* mtx); /* 0x8005027C */
void rotMatrixZ(u32 angle, MTX34* mtx); /* 0x80050364 */
void rotLocalMatX(u32 angle, MTX34* mtx); /* 0x8005044C */
void rotLocalMatY(u32 angle, MTX34* mtx); /* 0x80050510 */
void rotLocalMatZ(u32 angle, MTX34* mtx); /* 0x80050598 */
void scaleMat34W(MTX34* mtx, VEC3* scale); /* 0x80050674 */
void setScaleMat34W(MTX34* mtx, VEC3* scale); /* 0x80050718 */
void cpSetRotMatrix(struct _CP_VECTOR* ang, MTX34* mtx); /* 0x800508B0 */
void cpSetRotMatrixZXY(struct _CP_VECTOR* ang, MTX34* mtx); /* 0x80050990 */
u16 atan2ang(f32 y, f32 x); /* 0x800509F8 */
u32 calcVecAng2(VEC3* from, VEC3* to); /* 0x80050A90 */
u32 calcVecAng3(VEC3* v); /* 0x80050AA4 */
u32 calcVecAngX(VEC3* v); /* 0x80050B48 */
void calcVecAngXY(VEC3* v, u32* ang_x, u32* ang_y); /* 0x80050D18 */
f32 calcDistanceSqXZ(VEC3* a, VEC3* b); /* 0x80050F48 */
void rotVecX(VEC3* v, u32 angle); /* 0x80050FB8 */
void rotVecY(VEC3* v, u32 angle); /* 0x80051064 */
void rotVecZ(VEC3* v, u32 angle); /* 0x80051114 */
void rotVecXYZ(VEC3* v, struct _CP_VECTOR* ang); /* 0x800511C0 */
void rotVecZXY(VEC3* v, struct _CP_VECTOR* ang); /* 0x80051214 */
VEC3 getDirVec(struct _CP_VECTOR* ang); /* 0x80051268 */
void mulVecMat(VEC3* v, MTX34* mtx); /* 0x80051440 */
void mulVecMatAddTrans(VEC3* v, MTX34* mtx); /* 0x800514AC */
void copyMat33(MTX34* dst, MTX34* src); /* 0x800516F4 */
f32 getKeyData(f32* keys, f32 frame); /* 0x80052300 */
void getKeyData3(f32* keys, f32 frame, f32* out0, f32* out1, f32* out2); /* 0x80052408 */
#endif

#endif /* MHTRI_USERDATA_UTIL_H */
