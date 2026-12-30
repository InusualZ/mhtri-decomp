/* The declarations `src/draw_shape.cpp` owns (docs/plan.md 6.5 rule 2): the draw-shape state block's
 * setters.  Created when `enemy/fn_80147CE0.cpp` registered as a consumer - the owner had no header.
 * `draw_shape_arm` and `draw_shape_arm_pos` are declared by their owner `draw_shape_arm.h`.
 */
#ifndef MHTRI_DRAW_SHAPE_H
#define MHTRI_DRAW_SHAPE_H

#include "types.h"
#include "nw4r/math.h"
#include "draw_shape_arm.h" /* draw_shape_arm, draw_shape_arm_pos (their owner) */
#include "g3d/g3d_resfile.h" /* nw4r::g3d::ResFile, whose constructor this unit defines */

/* One end of `draw_line_2d`'s line (`_DRAW_POINT_2D` in its mangling): the s16 position and the colour.  size: 0x8 */
typedef struct _DRAW_POINT_2D {
    /* +0x00 */ s16 x;
    /* +0x02 */ s16 y;
    /* +0x04 */ u32 color;
} _DRAW_POINT_2D;

/* One entry of the resource-file descriptor arrays the effect loaders walk: a byte size and the file name. */
typedef struct EftResFile {
    /* +0x00 */ u32 size_0x00;
    /* +0x04 */ char* name_0x04;
} EftResFile; /* size: 0x08 */

#ifdef __cplusplus
extern "C" {
#endif

/* 0x80582F10 / 0x80582F40 / 0x80588EE0 / 0x80589988 - the common resource-file descriptors (one `EftResFile` and a
 * zero terminator each): the quest and lobby common `efm` files and the lobby and quest common `eft` files;
 * `eft_common_load` hands them to the loader. */
extern EftResFile q_comn_efm_file[2];
extern EftResFile lobby_eft_mdl_file[2];
extern EftResFile lb_comn_eft_file[2];
extern EftResFile q_comn_eft_file[2];

/* 0x80582D38 / 0x80582E58 / 0x80582EE0 - the face files `face_tex.cpp`'s loaders read: the nine male and the
 * nine female `08/skin/*_faceNNN.tpl` records, and the skin files (`m_skin`, `f_skin`, `facemake`). */
extern EftResFile m_face_file_tbl[9];
extern EftResFile f_face_file_tbl[9];
extern EftResFile skin_file_tbl[3];

/* 0x80055E30 - selects the resource arena index the loaders draw from (and clears the switch byte);
 * `arena_resource_load` picks index 1 for the arena texture pack.  `res_file_assign` (0x80054FAC) copies one
 * `ResFile` handle over another and returns the destination; this unit also defines the handle's constructor
 * (0x80054FE8, declared in `g3d/g3d_resfile.h`).  Added with `quest/arenatask.cpp` (rule 2: this unit owns the
 * addresses). */
void set_arena_idx(u8 index);
#ifdef __cplusplus
nw4r::g3d::ResFile* res_file_assign(nw4r::g3d::ResFile* dst, const nw4r::g3d::ResFile& src);
#endif

/* 0x800553B4 - loads the stage's shape textures (GUESS name). */
void draw_shape_stage_load(u8 stage);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
/* 0x80054E04 / 0x80055054 / 0x80055204 - load the item-icon, frame and menu texture packs (C++ scope: the map rows
 * are `itemicon_tex_load__Fv`, `gpframe_tex_load__Fv`, `menu_tex_load__Fv`). */
void itemicon_tex_load(void);
void gpframe_tex_load(void);
void menu_tex_load(void);
#endif

#ifdef __cplusplus
extern "C" {
#endif
/* 0x80055E48 - the resource arena index `set_arena_idx` selected (0 the common packs).  GUESS name. */
u8 arena_idx_get(void);
/* 0x80052760 - resets the shape draw queue (the system core's full reset). */
void draw_shape_reset(void);
/* 0x80053994 / 0x80053FF4 - the shape's per-vertex colour array, and the offset and scale its vertices are drawn
 * with (added with `menu/menu_infomation.cpp`'s sharpness bar). */
void drawshape_set_color_array(const u32* colors);
void drawshape_set_scale_ivec2(const s16* offset, const f32* scale);
/* 0x80054C74 - initialises the GX texture (and TLUT) object of slot `id` and returns both (added with the
 * `ef/system_core.cpp` loading display's draw). */
void drawshape_tex_obj_get(u16 id, struct _GXTexObj** out_tex, struct _GXTlutObj** out_tlut);

/* One map kind's population files: the place file and the free-hunt file.  size: 0x10 */
typedef struct EmPopResFiles {
    /* +0x00 */ u32 size_0x00;
    /* +0x04 */ char* name_0x04;
    /* +0x08 */ u32 size_0x08;
    /* +0x0C */ char* name_0x0C;
} EmPopResFiles;
/* 0x8058AC20 (.data) - per map kind, the population files `enemy/em_model.cpp` loads and releases (GUESS name). */
extern EmPopResFiles* stage_pop_res_tbl[12];
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
struct _mh_ivec2_;
struct _mh_tex_uv_;
/* 0x80053860 / 0x80053ACC - the shape's vertex array and its texture with one uv per vertex (C++ scope: the map
 * rows are `drawshape_set_vertex_array__FPC10_mh_ivec2_` and `drawshape_set_texture_array__FUsPC11_mh_tex_uv_`). */
void drawshape_set_vertex_array(const _mh_ivec2_* verts);
void drawshape_set_texture_array(u16 tex_id, const _mh_tex_uv_* uvs);
#endif


/* The rest of the unit's functions, spelled as their definitions (rule 2). */
struct _mh_ivec2_;
struct _mh_tex_uv_;
struct _MH_VEC2;
struct DrawRect;
struct _DRAW_RECT_2D_TEX;
#ifdef __cplusplus
extern "C" {
#endif
void drawshape_ortho_proj_set(void); /* 0x8005270C */
void draw_shape_tex_slot_set(const u32* tex, const u32* pltt, u16 index, s8 mode); /* 0x80052844 */
void draw_shape_tex_slots_clear(u32 first, u32 last); /* 0x800529A0 */
void res_tex_word_copy(u32* dst, const u32* src); /* 0x80052BB4 */
/* untyped: opaque handle - the handle word the caller owns */
void* res_tex_ctor(void* out, u32 data); /* 0x80052BC0 */
void res_tex_word_set(u32* dst, u32 value); /* 0x80052C24 */
void drawshape_tex_load(u32* tex, u32* pltt, u32 id, u32 wrap_s, u32 wrap_t, u32 flags); /* 0x80052C2C */
void drawshape_tev_color_only(void); /* 0x80052F04 */
void drawshape_tev_texture(u32* tex, u32* pltt); /* 0x80052F50 */
void drawshape_gx_texcoord_gen(s32 dst, s32 func, s32 src, u32 mtx); /* 0x80052FC4 */
void drawshape_tev_stages_set(u8 count); /* 0x80052FD0 */
void drawshape_vtx_fmt_set(u32 flags); /* 0x8005306C */
void drawshape_gx_setup(u8 mode, u32* tex, u32* pltt); /* 0x80053160 */
void mtx34_struct_copy(MTX34* dst, const MTX34* src); /* 0x8005330C */
void drawshape_gx_restore(void); /* 0x80053370 */
void drawshape_gx_end(void); /* 0x800533A0 */
void drawshape_gx_color1u32(u32 color); /* 0x800533A4 */
void drawshape_gx_position2s16(s16 x, s16 y); /* 0x800533B0 */
void drawshape_gx_texcoord2f32(f32 u, f32 v); /* 0x80053458 */
/* untyped: opaque handle - the handle word the caller owns */
void* res_pltt_ctor(void* out, u32 data); /* 0x800534B0 */
void res_pltt_word_set(u32* dst, u32 value); /* 0x80053514 */
void draw_rect_fill(struct DrawRect* rect); /* 0x8005351C */
void draw_rect_2d_tex_by_id(const struct _DRAW_RECT_2D_TEX* rect, u16 id); /* 0x80053770 */
void drawshape_gx_position3f32(f32 x, f32 y, f32 z); /* 0x800537F8 */
void drawshape_set_vertex_array_f32(const f32* verts); /* 0x800538CC */
void drawshape_set_corner_colors(u32 c0, s32 c1, s32 c2, u32 c3); /* 0x80053960 */
void drawshape_tex_wrap_select(u16 id); /* 0x800539B4 */
void res_pltt_word_copy(u32* dst, const u32* src); /* 0x80053AC0 */
void drawshape_copy_vec2(f32* dst, const f32* src); /* 0x80053CF8 */
void drawshape_set_texture_array_f32(u16 id, const f32* uvs); /* 0x80053D0C */
void drawshape_set_rot_scale(const f32* pos, const f32* scale, u16 angle); /* 0x80053E78 */
void drawshape_set_tex_scale_uniform(const f32* pos, f32 scale, u16 angle); /* 0x80053FC0 */
void drawshape_set_rot_scale_ivec2(const s16* pos, f32 scale, u16 angle); /* 0x80054058 */
void drawshape_set_translate(const f32* pos); /* 0x800540D0 */
void drawshape_set_offset_ivec2(s16* pos); /* 0x80054178 */
void drawshape_set_offset_uniform(f32 scale, const f32* offset); /* 0x800541DC */
void drawshape_set_offset_f32(const f32* scale, const f32* offset); /* 0x8005420C */
void drawshape_set_tex_translate(const f32* pos); /* 0x800542C8 */
void drawshape_set_tex_scale(const f32* scale, const f32* offset); /* 0x80054370 */
void drawshape_set_tex_offset_uniform(f32 scale, const f32* offset); /* 0x8005442C */
void drawshape_set_tex_offset_f32(const f32* scale, u16 angle, const f32* offset); /* 0x8005445C */
void drawshape_gx_begin_setup(void); /* 0x80054580 */
void drawshape_gx_position2f32(f32 x, f32 y); /* 0x80054C64 */
/* untyped: caller-owned payload - the loaded file the loader hands back */
void cockpit_tex_load_cb(char* name, void* data); /* 0x80055534 */
/* untyped: caller-owned payload - the loaded file the loader hands back */
void map_tex_load_cb(char* name, void* data); /* 0x80055674 */
void quest_fin_tex_load(u8 kind); /* 0x80055770 */
/* untyped: caller-owned payload - the loaded file the loader hands back */
void quest_fin_tex_load_cb(char* name, void* data); /* 0x80055838 */
void reward_tex_load(void); /* 0x80055AC4 */
void atlas_digit_uv_get(struct _mh_tex_uv_* uv0, struct _mh_tex_uv_* uv1, u8 value); /* 0x80055C5C */
void atlas_cell28_uv_get(struct _mh_tex_uv_* uv0, struct _mh_tex_uv_* uv1, u8 value); /* 0x80055CC4 */
void atlas_cell20_uv_get(struct _mh_tex_uv_* uv0, struct _mh_tex_uv_* uv1, u8 value); /* 0x80055D20 */
void atlas_icon_uv_get(struct _mh_tex_uv_* uv0, struct _mh_tex_uv_* uv1, u8 value); /* 0x80055D8C */
void atlas_cell64_uv_get(struct _mh_tex_uv_* uv0, struct _mh_tex_uv_* uv1, u8 value); /* 0x80055DC8 */
u8 arena_idx_switch_get(void); /* 0x80055E50 */
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" u32* res_tex_assign(u32* dst, const u32& src); /* 0x80052B84 */
extern "C" MTX34* mtx34_copy(MTX34* dst, const MTX34* src); /* 0x800532DC */
void draw_line_2d(struct _DRAW_POINT_2D* a, struct _DRAW_POINT_2D* b); /* 0x800533C8 */
void draw_rect_2d_tex(struct _DRAW_RECT_2D_TEX* rect, nw4r::g3d::ResTex* tex, nw4r::g3d::ResPltt* pltt); /* 0x800535BC */
void drawshape_init(u8 kind, u16 count); /* 0x8005380C */
void drawshape_set_vertex_rect(s16 x, s16 y, s16 w, s16 h); /* 0x8005387C */
void drawshape_set_vertex_rect(f32 x, f32 y, f32 w, f32 h); /* 0x800538EC */
void drawshape_set_flat_color(u32 color); /* 0x80053938 */
extern "C" u32* res_pltt_assign(u32* dst, const u32& src); /* 0x80053A90 */
void drawshape_set_texture_rect(u16 id, const struct _mh_tex_uv_* uv0, const struct _mh_tex_uv_* uv1); /* 0x80053B68 */
void drawshape_set_scale(const struct _MH_VEC2* pos, const struct _MH_VEC2* scale); /* 0x80053D9C */
void drawshape_exec(void); /* 0x800547A8 */
extern "C" void res_file_word_copy(nw4r::g3d::ResFile* dst, const nw4r::g3d::ResFile* src); /* 0x80054FDC */
extern "C" /* untyped: opaque handle - the resource block the handle wraps */
void res_file_word_set(nw4r::g3d::ResFile* dst, void* value); /* 0x8005504C */
void village_tex_load(void); /* 0x80055934 */
void set_arena_idx_switch(u8 index); /* 0x80055E40 */
#endif

#endif /* MHTRI_DRAW_SHAPE_H */
