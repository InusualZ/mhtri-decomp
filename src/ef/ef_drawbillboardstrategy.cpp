/*
 * ef/ef_drawbillboardstrategy.cpp - nw4r::ef DrawBillboardStrategy: its constructor and inline destructor, the
 *   draw dispatch, the normal, Y and directional billboard walkers and their quad writers, the out-of-line GX FIFO
 *   writers and four-vertex writer, the GX setup and the ahead-vector builder with its two walkers.
 * RANGE. .text 0x800B9A44-0x800BBDEC (20 functions); extab 0x8000A23C-0x8000A2AC, extabindex 0x80023700-0x800237A8,
 *   .data 0x80593E88-0x80594070 (the `__FILE__` string "ef_drawbillboardstrategy.cpp" first, the class's table, then
 *   the quad writers' weak strings), .sdata 0x80791300-0x80791320, .sdata2 0x80796150-0x80796170.  Left edge: the
 *   "ef_drawstripestrategy.cpp" strings belong to the code before 0x800B9A44.  Right edge: the
 *   "ef_drawdirectionalstrategy.cpp" TU (`ef/ef_drawdirectionalstrategy.cpp`) starts with its class's constructor at
 *   0x800BBDEC (every strategy TU runs [constructor, ..., inline destructor], playbook 80).
 * FLAGS. `cflags_main`; `#pragma peephole off` before the includes (the GX FIFO writers keep the unfused `clrlwi`/
 *   `extsh`/`extsb` in front of every narrowing store); `#pragma dont_inline on` at the end (the inline destructors
 *   call their base out of line).
 * NAMES. The classes' virtuals carry their manglings; the helpers are `extern "C"`.  GUESS names, from the dispatch
 *   on the draw setting (type option 0/3 normal, 1 Y, 2 directional; the directional draw mode at +0xB2) and the
 *   bodies: `ef_billboard_draw_normal`/`_normal_quad`/`_draw_y`/`_y_quad`/`_draw_directional`/`_directional_quad`,
 *   `ef_billboard_quad_corners` (the inline paired-single corner writer), `ef_billboard_setup_gx`, `_write_quad`,
 *   `_gx_end`/`_gx_u8`/`_gx_position`/`_tex_flag`, `_vec2_set`, `_ahead_younger`/`_ahead_neighbours`;
 *   `ef_directional_draw_world`/`_draw_view`/`_local_mtx`/`_rotate_mtx`/`_setup_gx`/`_write_quad`/
 *   `_write_quad_center`/`_draw_mode`/`_gx_*`/`_tex_flag`; the strings `ef_billboard_*_str`/`ef_directional_*_str`,
 *   the constants `ef_billboard_percent`/`_zero`/`_one`, the tables `ef_billboard_texcoords`/
 *   `ef_directional_texcoords`/`ef_directional_quad_vtx`/`ef_directional_cross_vtx` by their contents.
 *   GUESS (from the body and its callers): `ef_billboard_draw_normal`, `ef_billboard_normal_quad`,
 *   GUESS: `ef_billboard_draw_y`, `ef_billboard_y_quad`, `ef_billboard_draw_directional`,
 *   GUESS: `ef_billboard_directional_quad`, `ef_billboard_gx_end`, `ef_billboard_gx_u8`, `ef_billboard_tex_flag`,
 *   GUESS: `ef_billboard_gx_position`, `ef_billboard_vec2_set`, `ef_directional_gx_end`, `ef_directional_gx_u8`,
 *   GUESS: `ef_directional_tex_flag`, `ef_directional_gx_position`, `ef_billboard_write_quad`,
 *   GUESS: `ef_directional_write_quad_center`, `ef_billboard_ahead_younger`, `ef_billboard_ahead_neighbours`,
 *   GUESS: `ef_billboard_gx_position3f` and `ef_directional_gx_position3f` (the 0x14 FIFO writers at +0x10 of the
 *   GUESS: two `_gx_position` rows, reached by a tail call), `ef_billboard_setup_gx`, `ef_directional_setup_gx`, `ef_directional_draw_world`,
 *   GUESS: `ef_directional_local_mtx`, `ef_directional_rotate_mtx`, `ef_directional_draw_view`,
 *   GUESS: `ef_directional_write_quad`, `ef_directional_draw_mode`.
 * SHAPES. The quad writers take the floats first and the pivot and flags last (the caller then sets r6/r7 after the
 *   float moves), and `ef_directional_local_mtx` takes the rotation last for the same reason; the loops' 0.0f, 0.5f
 *   and epsilon are literals so MWCC hoists them, the billboard 1.0f is the pool symbol; the texcoord tables are
 *   `__declspec(section ".sdata")` (retail reaches them `@sda21`); the first-ahead loops use their own iterator;
 *   `ef_billboard_normal_quad` uses register locals for the paired-single scratch operands shared with the scalar
 *   branch by the allocator. This reproduces the paired-single block and the 0x150 frame. Inlined position and
 *   diagonal helpers put the y offset in f31. Declaring the first product last, at its assignment inside
 *   the diagonal helper, restores f22/f23 for the first pair of products. The GX setups use the NW4R
 *   expression form `(void)(ok || (Panic(...), 0))`, whose value leaves retail's dead `li r0,0; cmpwi r0,0`
 *   (playbook 103).
 * RESIDUALS. Every row is written.  The source order differs from retail's, so `.text` and the extab and extabindex
 *   records run in another order. All function rows now match.
 *   Data: `.sdata` is emitted and matches; `.sdata2` is our own pool (the literals); `.data` holds only the vtable -
 *   the strings stay `extern` (the three quad writers' strings, one "ef_drawbillboardstrategy.cpp" copy each, are the
 *   weak tail after the vtable).
 *   Relocation names that differ from retail (pool constants, save helpers, statics): `ef_billboard_zero`.
 *   `DrawBillboardStrategy` (constructor): the empty body is the whole source - the compiler
 *     emits the base call and the vtable store.
 * */

#pragma peephole off

#include "ef.h"
#include "ef/ef_pointer_assert.h" /* EF_VALID_PTR_ASSERT */
#include "gx.h"
#include "RVLGX/GXTransform.h"
#include "sys_mem.h"
#include "mh3_pad.h" /* VEC3::VEC3() / VEC3::operator= / VEC3(x, y, z) (rule 2) */
#include "ef/fn_800AEE48.h" /* ef_vec3_normalize / ef_pm_next_alive / ef_pm_prev_alive, owned by ef_drawstripestrategy.cpp's range (rule 2) */
#include "ef/ef_drawstripestrategy.h" /* the walker family ef_ahead_manager_axis_y..ef_ahead_move_dir (rule 2) */
#include "ef/ef_drawbillboardstrategy.h"
#include "ef/ef_util.h"               /* ef_mtx34_column_length (rule 2) */
#include "ef/ef_particle.h"           /* ef_particle_get_scale / ef_particle_get_scale_y (rule 2) */
#include "ef/ef_particlemanager.h"    /* ef_pm_get_mtx (rule 2) */
#include "g3d/g3d_scnroot.h"          /* __ct__Q34nw4r4math4VEC2Fv (rule 2) */
#include "g3d/g3d_calcview.h"         /* mtx34_concat (rule 2) */
#include "g3d/g3d_anmchr.h"           /* math_reciprocal (rule 2) */
#include "userdata_util.h"              /* sqrt_f32 / PSVECSubtract (rule 2) */
#include "RVLGX/GXAttr.h"
#include "RVLGX/GXGeometry.h"
#include "ef/ef_get_life_status.h"     /* ef_get_life_status (rule 2) */
#include "ef/ef_particle_get_move_dir.h" /* ef_particle_get_move_dir (rule 2) */
#include "nw4r/fn_805012C4.h"         /* mtx34_rotate_vec3 (rule 2) */
#include "ef/ef_emitter_tex_flags.h"   /* ef_emitter_get_mtx (rule 2) */
#include "g3d/g3d_draw.h" /* mtx34_set (rule 2) */

/* `nw4r::db::Panic`, declared in its namespace so the front-end emits the map's mangling
 * (`Panic__Q24nw4r2dbFPCciPCce`). */
#ifdef __cplusplus
namespace nw4r {
namespace db {
void Panic(const char* file, int line, const char* fmt, ...);
}  // namespace db
}  // namespace nw4r
#endif

#ifdef __cplusplus
extern "C" {
#endif


/* --------------------------------------------------------------------------------------------------
 * Declarations: a neighbouring unit's base constructor and this unit's unwritten walkers.
 * -------------------------------------------------------------------------------------------------- */

/* The walker family this unit's dispatch selects. */
void ef_billboard_draw_normal(nw4r::ef::DrawBillboardStrategy* self, const EfDrawInfo* info, EfDrawParticleManager* pm);
void ef_billboard_normal_quad(nw4r::ef::DrawBillboardStrategy* self, EfDrawParticle* p, const MTX34* mtx,
                              f32 axis_x, f32 axis_y, f32 unused, f32 cos_roll, f32 sin_roll, f32 scale_x,
                              f32 scale_y, const EfVec2* pivot, u32 flags);
void ef_billboard_gx_end(void);
void ef_billboard_gx_u8(u8 value);
int ef_billboard_tex_flag(u32 value);
void ef_billboard_gx_position(Vec* v);
void ef_billboard_write_quad(void* unused, void* mtx, Vec* a, Vec* b, u32 flags);
void ef_billboard_setup_gx(nw4r::ef::DrawStrategyImpl* self, const EfDrawInfo* em, EfDrawParticleManager* args);
void ef_billboard_draw_y(nw4r::ef::DrawBillboardStrategy* self, const EfDrawInfo* info, EfDrawParticleManager* pm);
void ef_billboard_y_quad(nw4r::ef::DrawBillboardStrategy* self, EfDrawParticle* p, const MTX34* mtx, f32 axis_x,
                         f32 axis_y, f32 unused, f32 view_y, f32 view_z, f32 scale_x, f32 scale_y,
                         const EfVec2* pivot, u32 flags);
void ef_billboard_vec2_set(f32* dst, f32 x, f32 y);
void ef_billboard_draw_directional(nw4r::ef::DrawBillboardStrategy* self, const EfDrawInfo* info,
                                   EfDrawParticleManager* pm);
void ef_billboard_directional_quad(nw4r::ef::DrawBillboardStrategy* self, EfDrawParticle* p, const MTX34* mtx,
                                   f32 axis_x, f32 axis_y, f32 unused, f32 cos_dir, f32 sin_dir, f32 scale_x,
                                   f32 scale_y, f32 stretch, const EfVec2* pivot, u32 flags);




/* SDK GX state setters and the matrix helpers, declared locally. */
/* The quads' texture coordinates, (s, t) byte pairs the GX_VA_TEX0 array reads (`.sdata`, 32-byte aligned). */
__declspec(section ".sdata") static u8 ef_billboard_texcoords[32] __attribute__((aligned(32))) = {
    0, 1, 0, 0, 1, 0, 1, 1};

/* The ahead-context walkers: the particle/emitter lookup helpers and the small vector helpers they
 * use (all still `fn_*`/SDK, defined outside this range). */
extern f32 ef_billboard_percent; /* 100.0f, the per-100 scale divisor   .sdata2 0x80796150 */
extern f32 ef_billboard_zero;    /* 0.0f                                .sdata2 0x80796154 */
extern f32 ef_billboard_one;     /* 1.0f                                .sdata2 0x80796158 */

/* This unit's `__FILE__`/assert strings and the tables the constructors write (its claimed `.data`),
 * declared, never defined. */
extern char ef_billboard_file_str[]; /* "ef_drawbillboardstrategy.cpp"                                 .data 0x80593E88 */
extern char ef_billboard_pm_assert_str[]; /* "NW4R:Pointer Error\npm(=%p) is not valid pointer."           .data 0x80593EA8 */
extern char ef_billboard_resource_assert_str[]; /* "NW4R:Pointer Error\npm->mResource(=%p) is not valid..."     .data 0x80593EDC */
extern char ef_billboard_ed_assert_str[]; /* "NW4R:Pointer Error\n&ed(=%p) is not valid pointer."         .data 0x80593F18 */
extern char ef_billboard_dir_quad_particle_str[]; /* "NW4R:Pointer Error
particle(=%p) ..." .data 0x80593F68 */
extern char ef_billboard_dir_quad_file_str[];     /* "ef_drawbillboardstrategy.cpp"          .data 0x80593FA0 */
extern char ef_billboard_y_quad_particle_str[];   /* "NW4R:Pointer Error
particle(=%p) ..." .data 0x80593FC0 */
extern char ef_billboard_y_quad_file_str[];       /* "ef_drawbillboardstrategy.cpp"          .data 0x80593FF8 */
extern char ef_billboard_quad_particle_str[];     /* "NW4R:Pointer Error
particle(=%p) ..." .data 0x80594018 */
extern char ef_billboard_quad_file_str[];         /* "ef_drawbillboardstrategy.cpp"          .data 0x80594050 */

/* --------------------------------------------------------------------------------------------------
 * The constructors and deleting destructors of this range.
 * -------------------------------------------------------------------------------------------------- */


#ifdef __cplusplus
}
#endif

namespace nw4r {
namespace ef {

/* 0x800B9A44 (0x3C): builds the strategy. */
DrawBillboardStrategy::DrawBillboardStrategy() {}

/* 0x800B9A80 (0x378): hands the draw to the point, stripe or tube path the draw setting's type option selects. */
void DrawBillboardStrategy::Draw(const EfDrawInfo& info, EfDrawParticleManager* pm) {
    EfEmitterShape* shape;

    if (!IsValidPointer((u32)pm)) {
        nw4r::db::Panic(ef_billboard_file_str, 502, ef_billboard_pm_assert_str, pm);
    }
    EF_VALID_PTR_ASSERT(ef_billboard_file_str, 503, ef_billboard_resource_assert_str, pm->resource);
    shape = (EfEmitterShape*)ef_resource_draw_setting(pm->resource);
    if (!IsValidPointer((u32)shape)) {
        nw4r::db::Panic(ef_billboard_file_str, 506, ef_billboard_ed_assert_str, shape);
    }
    switch (shape->shape_0xAD) {
    case 0:
    case 3:
        ef_billboard_draw_normal(this, &info, pm);
        break;
    case 1:
        ef_billboard_draw_y(this, &info, pm);
        break;
    case 2:
        ef_billboard_draw_directional(this, &info, pm);
        break;
    }
}

}  // namespace ef
}  // namespace nw4r

#ifdef __cplusplus
extern "C" {
#endif

#pragma fp_contract off

/* 0x800B9DF8 (0x3E8): draws every particle as a camera-facing quad, rolled with the view unless the type option is
 * the no-roll billboard. */
void ef_billboard_draw_normal(nw4r::ef::DrawBillboardStrategy* self, const EfDrawInfo* info, EfDrawParticleManager* pm) {
    EfEmitterDrawSetting* ed;
    u32 use_tex;
    f32 axis_x;
    f32 axis_y;
    f32 unused;
    f32 length;
    f32 cos_roll;
    f32 sin_roll;
    nw4r::ef::DrawStrategyImpl::GetFirstDrawParticleFunc get_first;
    nw4r::ef::DrawStrategyImpl::GetNextDrawParticleFunc get_next;
    bool first;
    EfDrawParticle* p;

    if (!IsValidPointer((u32)pm)) {
        nw4r::db::Panic(ef_billboard_file_str, 528, ef_billboard_pm_assert_str, pm);
    }
    MTX34 view;
    ef_draw_info_view_mtx(info, &view);
    ed = (EfEmitterDrawSetting*)ef_resource_draw_setting(pm->resource);
    ef_billboard_setup_gx(self, info, pm);
    use_tex = self->mNumTexmap != 0;
    nw4r::math::VEC2 pivot;
    pivot.x = ed->scale_a / ef_billboard_percent;
    pivot.y = ed->scale_b / ef_billboard_percent;
    MTX34 mtx;
    ef_pm_get_mtx(pm, &mtx);
    mtx34_concat(&mtx, &view, &mtx);
    axis_x = ef_mtx34_column_length((const f32*)&mtx, 0);
    axis_y = ef_mtx34_column_length((const f32*)&mtx, 1);
    unused = ef_billboard_zero;
    length = sqrt_f32(view.m[0][1] * view.m[0][1] + view.m[1][1] * view.m[1][1]);
    if (ed->type_option == 3 || ef_billboard_zero == length) {
        sin_roll = ef_billboard_zero;
        cos_roll = ef_billboard_one;
    } else {
        f32 inv = math_reciprocal(length);
        sin_roll = -view.m[0][1] * inv;
        cos_roll = view.m[1][1] * inv;
    }
    get_first = self->GetGetFirstDrawParticleFunc(ed->flags & 0x800);
    get_next = self->GetGetNextDrawParticleFunc(ed->flags & 0x800);
    first = true;
    for (p = get_first(pm); p != NULL; p = get_next(pm, p)) {
        f32 scale_x;
        f32 scale_y;

        scale_x = ef_particle_get_scale((EfParticle*)p);
        if (scale_x < ef_float_epsilon()) {
            continue;
        }
        scale_y = ef_particle_get_scale_y((EfParticle*)p);
        if (scale_y < ef_float_epsilon()) {
            continue;
        }
        self->SetupGP(p, *ed, *info, first, false);
        first = false;
        ef_billboard_normal_quad(self, p, &mtx, axis_x, axis_y, unused, cos_roll, sin_roll, scale_x, scale_y,
                                 &pivot, use_tex);
    }
}

/* Writes the four corners of an unrolled quad: the transformed position, offset by the scaled axes. */
inline void ef_billboard_quad_corners(register VEC3* out, register const EfDrawParticle* p, register const MTX34* mtx,
                                      register const EfVec2* pivot, register f32 axis_x, register f32 axis_y,
                                      register f32 cos_roll, register f32 sin_roll, register f32 scale_x,
                                      register f32 scale_y) {
    register f32 center_z;
    register f32 center_xy;
    register f32 scale;
    register f32 rolled_y;
    register f32 rolled_x;
    register f32 scratch;
    register f32 pivot_offset;
    asm {
        psq_l      f0, 0xAC(p), 0, 0
        psq_l      f2, 0x00(mtx), 0, 0
        psq_l      f1, 0xB4(p), 1, 0
        ps_mul     f4, f2, f0
        psq_l      f3, 0x08(mtx), 0, 0
        ps_madd    f5, f3, f1, f4
        psq_l      f8, 0x10(mtx), 0, 0
        ps_sum0    f6, f5, f6, f5
        psq_l      f9, 0x18(mtx), 0, 0
        ps_mul     f10, f8, f0
        ps_madd    f11, f9, f1, f10
        psq_l      f2, 0x20(mtx), 0, 0
        ps_sum0    f12, f11, f12, f11
        psq_l      f3, 0x28(mtx), 0, 0
        ps_mul     f4, f2, f0
        ps_merge00 center_xy, f6, f12
        ps_madd    f5, f3, f1, f4
        ps_sum0    center_z, f5, f6, f5
        psq_l      pivot_offset, 0(pivot), 0, 0
        ps_merge00 scratch, sin_roll, cos_roll
        ps_merge00 scale, scale_x, scale_y
        ps_muls0   rolled_x, scratch, axis_x
        ps_merge10 rolled_x, rolled_x, rolled_x
        ps_muls0   rolled_y, scratch, axis_y
        ps_neg     scratch, rolled_y
        ps_merge01 rolled_y, rolled_y, scratch
        ps_nmsub   pivot_offset, scale, pivot_offset, pivot_offset
        ps_madds0  scratch, rolled_x, pivot_offset, center_xy
        ps_madds1  center_xy, rolled_y, pivot_offset, scratch
        psq_st     center_z, 0x08(out), 1, 0
        psq_st     center_z, 0x14(out), 1, 0
        psq_st     center_z, 0x20(out), 1, 0
        psq_st     center_z, 0x2C(out), 1, 0
        ps_muls0   pivot_offset, rolled_x, scale
        ps_muls1   scratch, rolled_y, scale
        ps_add     rolled_x, pivot_offset, scratch
        ps_neg     scratch, scratch
        ps_add     pivot_offset, pivot_offset, scratch
        ps_sub     scratch, center_xy, pivot_offset
        psq_st     scratch, 0x00(out), 0, 0
        ps_sub     scratch, center_xy, rolled_x
        psq_st     scratch, 0x0C(out), 0, 0
        ps_add     scratch, center_xy, pivot_offset
        psq_st     scratch, 0x18(out), 0, 0
        ps_add     scratch, center_xy, rolled_x
        psq_st     scratch, 0x24(out), 0, 0
    }
}

/* Computes the rolled particle position from its scaled basis and pivot. */
static inline void ef_billboard_roll_position(f32 px, f32 py, f32 xc, f32 xs, f32 yc, f32 ys, f32 csx,
                                               f32 ssx, f32 csy, f32 ssy, const VEC3& center, VEC3& pos) {
    f32 oy;

    f32 ox = px - csx * px - ssy * py;
    oy = py + ssx * px - csy * py;
    pos.x = center.x + (xc * ox + ys * oy);
    pos.y = center.y + (xs * ox - yc * oy);
    pos.z = center.z;
}

/* Computes the diagonals of the rolled billboard. */
static inline void ef_billboard_roll_edges(f32 xc, f32 xs, f32 yc, f32 ys, f32 csx, f32 ssx,
                                            f32 csy, f32 ssy, VEC3& edge_a, VEC3& edge_b) {
    f32 h;
    f32 g;
    f32 f;
    f32 e;
    f32 d;
    f32 c;
    f32 b;

    f32 a = xc * csx;
    b = xc * ssy;
    c = ys * ssx;
    d = ys * csy;
    e = xs * csx;
    f = xs * ssy;
    g = yc * ssx;
    h = yc * csy;
    edge_a.x = a - b - c - d;
    edge_a.y = h + (g + (e - f));
    edge_a.z = ef_billboard_zero;
    edge_b.x = d + (a + b - c);
    edge_b.y = (g + (e + f)) - h;
    edge_b.z = ef_billboard_zero;
}

/* 0x800BA1E0 (0x508): writes one particle's quad around its transformed position, turned by the particle's own
 * roll when it has one. */
void ef_billboard_normal_quad(nw4r::ef::DrawBillboardStrategy* self, EfDrawParticle* p, const MTX34* mtx,
                              f32 axis_x, f32 axis_y, f32 unused, f32 cos_roll, f32 sin_roll, f32 scale_x,
                              f32 scale_y, const EfVec2* pivot, u32 flags) {

    if (!IsValidPointer((u32)p)) {
        nw4r::db::Panic(ef_billboard_quad_file_str, 136, ef_billboard_quad_particle_str, p);
    }
    VEC3 rotate;
    ef_particle_get_rotate(p, (Vec3*)&rotate);
    if (ef_billboard_zero != rotate.z) {
        VEC3 center;
        VEC3 pos;
        VEC3 edge_a;
        VEC3 edge_b;
        f32 cos_z;
        f32 sin_z;
        f32 px;
        f32 py;
        f32 xc;
        f32 xs;
        f32 yc;
        f32 ys;
        f32 csx;
        f32 ssx;
        f32 csy;
        f32 ssy;

        mtx34_mult_vec3(&center, mtx, (const VEC3*)&p->world_pos);
        px = pivot->x;
        py = pivot->y;
        xc = axis_x * cos_roll;
        xs = axis_x * sin_roll;
        yc = axis_y * cos_roll;
        ys = axis_y * sin_roll;
        ef_sin_cos(&sin_z, &cos_z, -rotate.z);
        csx = cos_z * scale_x;
        ssx = sin_z * scale_x;
        csy = cos_z * scale_y;
        ssy = sin_z * scale_y;
        ef_billboard_roll_position(px, py, xc, xs, yc, ys, csx, ssx, csy, ssy, center, pos);
        ef_billboard_roll_edges(xc, xs, yc, ys, csx, ssx, csy, ssy, edge_a, edge_b);
        ef_billboard_write_quad(self, &pos, (Vec*)&edge_a, (Vec*)&edge_b, flags);
    } else {
        VEC3* out;

        VEC3 corner[4];
        out = corner;
        ef_billboard_quad_corners(out, p, mtx, pivot, axis_x, axis_y, cos_roll, sin_roll, scale_x, scale_y);
        GXBegin(0x80, 0, 4);
        ef_billboard_gx_position((Vec*)out);
        if (ef_billboard_tex_flag(flags) != 0) {
            ef_billboard_gx_u8(0);
        }
        ef_billboard_gx_position((Vec*)&corner[1]);
        if (ef_billboard_tex_flag(flags) != 0) {
            ef_billboard_gx_u8(1);
        }
        ef_billboard_gx_position((Vec*)&corner[2]);
        if (ef_billboard_tex_flag(flags) != 0) {
            ef_billboard_gx_u8(2);
        }
        ef_billboard_gx_position((Vec*)&corner[3]);
        if (ef_billboard_tex_flag(flags) != 0) {
            ef_billboard_gx_u8(3);
        }
        ef_billboard_gx_end();
    }
}

/* 0x800BA854 (0x3DC): draws every live particle as a quad that turns about its Y axis toward the view. */
void ef_billboard_draw_y(nw4r::ef::DrawBillboardStrategy* self, const EfDrawInfo* info, EfDrawParticleManager* pm) {
    nw4r::math::_VEC2 pivot;
    EfEmitterDrawSetting* ed;
    u32 use_tex;
    f32 axis_x;
    f32 axis_y;
    f32 unused;
    f32 length;
    f32 view_y;
    f32 view_z;
    nw4r::ef::DrawStrategyImpl::GetFirstDrawParticleFunc get_first;
    nw4r::ef::DrawStrategyImpl::GetNextDrawParticleFunc get_next;
    bool first;
    EfDrawParticle* p;

    if (!IsValidPointer((u32)pm)) {
        nw4r::db::Panic(ef_billboard_file_str, 593, ef_billboard_pm_assert_str, pm);
    }
    MTX34 view;
    ef_draw_info_view_mtx(info, &view);
    ed = (EfEmitterDrawSetting*)ef_resource_draw_setting(pm->resource);
    ef_billboard_setup_gx(self, info, pm);
    use_tex = self->mNumTexmap != 0;
    ef_billboard_vec2_set((f32*)&pivot, ed->scale_a / ef_billboard_percent, ed->scale_b / ef_billboard_percent);
    MTX34 mtx;
    ef_pm_get_mtx(pm, &mtx);
    mtx34_concat(&mtx, &view, &mtx);
    axis_x = ef_mtx34_column_length((const f32*)&mtx, 0);
    axis_y = ef_mtx34_column_length((const f32*)&mtx, 1);
    unused = ef_billboard_zero;
    length = sqrt_f32(view.m[1][1] * view.m[1][1] + view.m[2][1] * view.m[2][1]);
    if (ef_billboard_zero == length) {
        view_y = ef_billboard_zero;
        view_z = ef_billboard_one;
    } else {
        f32 inv = math_reciprocal(length);
        view_z = view.m[2][1] * inv;
        view_y = view.m[1][1] * inv;
    }
    get_first = self->GetGetFirstDrawParticleFunc(ed->flags & 0x800);
    get_next = self->GetGetNextDrawParticleFunc(ed->flags & 0x800);
    first = true;
    for (p = get_first(pm); p != NULL; p = get_next(pm, p)) {
        f32 scale_x;
        f32 scale_y;

        if (ef_get_life_status(p) != 1) {
            continue;
        }
        scale_x = ef_particle_get_scale((EfParticle*)p);
        if (scale_x < ef_float_epsilon()) {
            continue;
        }
        scale_y = ef_particle_get_scale_y((EfParticle*)p);
        if (scale_y < ef_float_epsilon()) {
            continue;
        }
        self->SetupGP(p, *ed, *info, first, false);
        first = false;
        ef_billboard_y_quad(self, p, &mtx, axis_x, axis_y, unused, view_y, view_z, scale_x, scale_y, (EfVec2*)&pivot, use_tex);
    }
}

/* 0x800BAC30 (0x380): writes one particle's Y-billboard quad around its transformed position, turned by the
 * particle's own roll when it has one. */
void ef_billboard_y_quad(nw4r::ef::DrawBillboardStrategy* self, EfDrawParticle* p, const MTX34* mtx, f32 axis_x,
                         f32 axis_y, f32 unused, f32 view_y, f32 view_z, f32 scale_x, f32 scale_y,
                         const EfVec2* pivot, u32 flags) {
    f32 yy;
    f32 yz;
    f32 px;
    f32 py;

    if (!IsValidPointer((u32)p)) {
        nw4r::db::Panic(ef_billboard_y_quad_file_str, 380, ef_billboard_y_quad_particle_str, p);
    }
    VEC3 rotate;
    ef_particle_get_rotate(p, (Vec3*)&rotate);
    VEC3 center;
    mtx34_mult_vec3(&center, mtx, (const VEC3*)&p->world_pos);
    yy = axis_y * view_y;
    yz = axis_y * view_z;
    px = pivot->x;
    py = pivot->y;
    VEC3 pos;
    VEC3 edge_a;
    VEC3 edge_b;
    if (ef_billboard_zero != rotate.z) {
        f32 sin_z;
        f32 cos_z;
        f32 csx;
        f32 ssx;
        f32 csy;
        f32 ssy;
        f32 ox;
        f32 oy;

        ef_sin_cos(&sin_z, &cos_z, -rotate.z);
        csx = cos_z * scale_x;
        ssx = sin_z * scale_x;
        csy = cos_z * scale_y;
        ssy = sin_z * scale_y;
        oy = -py - ssx * px + csy * py;
        ox = px - csx * px - ssy * py;
        pos.x = center.x + axis_x * ox;
        pos.y = center.y + yy * oy;
        pos.z = center.z + yz * oy;
        edge_a.x = axis_x * (csx - ssy);
        edge_a.y = yy * (ssx + csy);
        edge_a.z = yz * (ssx + csy);
        edge_b.x = axis_x * (csx + ssy);
        edge_b.y = yy * (ssx - csy);
        edge_b.z = yz * (ssx - csy);
    } else {
        f32 oy;
        f32 ex;

        pos.x = center.x + axis_x * (px - px * scale_x);
        oy = py * scale_y - py;
        pos.y = center.y + yy * oy;
        pos.z = center.z + yz * oy;
        ex = axis_x * scale_x;
        edge_a.x = ex;
        edge_a.y = yy * scale_y;
        edge_a.z = yz * scale_y;
        edge_b.x = ex;
        edge_b.y = -yy * scale_y;
        edge_b.z = -yz * scale_y;
    }
    ef_billboard_write_quad(self, &pos, (Vec*)&edge_a, (Vec*)&edge_b, flags);
}

/* 0x800BAFBC (0x4CC): draws every live particle as a quad laid along its ahead vector, stretched by its speed when
 * the draw setting asks for it. */
void ef_billboard_draw_directional(nw4r::ef::DrawBillboardStrategy* self, const EfDrawInfo* info,
                                   EfDrawParticleManager* pm) {
    EfEmitterDrawSetting* ed;
    u32 use_tex;
    f32 axis_x;
    f32 axis_y;
    f32 unused;
    nw4r::ef::DrawStrategyImpl::CalcAheadFunc calc_ahead;
    nw4r::ef::DrawStrategyImpl::GetFirstDrawParticleFunc get_first;
    nw4r::ef::DrawStrategyImpl::GetNextDrawParticleFunc get_next;
    bool first;
    EfDrawParticle* p;

    if (!IsValidPointer((u32)pm)) {
        nw4r::db::Panic(ef_billboard_file_str, 662, ef_billboard_pm_assert_str, pm);
    }
    MTX34 view;
    ef_draw_info_view_mtx(info, &view);
    ed = (EfEmitterDrawSetting*)ef_resource_draw_setting(pm->resource);
    ef_billboard_setup_gx(self, info, pm);
    use_tex = self->mNumTexmap != 0;
    nw4r::math::VEC2 pivot;
    pivot.x = ed->scale_a / ef_billboard_percent;
    pivot.y = ed->scale_b / ef_billboard_percent;
    MTX34 mtx;
    ef_pm_get_mtx(pm, &mtx);
    mtx34_concat(&mtx, &view, &mtx);
    axis_x = ef_mtx34_column_length((const f32*)&mtx, 0);
    axis_y = ef_mtx34_column_length((const f32*)&mtx, 1);
    unused = ef_billboard_zero;
    nw4r::ef::DrawStrategyImpl::AheadContext ctx(&view, pm);
    calc_ahead = self->GetCalcAheadFunc(pm);
    get_first = self->GetGetFirstDrawParticleFunc(ed->flags & 0x800);
    get_next = self->GetGetNextDrawParticleFunc(ed->flags & 0x800);
    first = true;
    for (p = get_first(pm); p != NULL; p = get_next(pm, p)) {
        f32 scale_x;
        f32 scale_y;
        f32 length;
        f32 cos_dir;
        f32 sin_dir;
        f32 stretch;

        if (ef_get_life_status(p) != 1) {
            continue;
        }
        scale_x = ef_particle_get_scale((EfParticle*)p);
        if (scale_x < ef_float_epsilon()) {
            continue;
        }
        scale_y = ef_particle_get_scale_y((EfParticle*)p);
        if (scale_y < ef_float_epsilon()) {
            continue;
        }
        self->SetupGP(p, *ed, *info, first, false);
        first = false;
        VEC3 ahead;
        calc_ahead(&ahead, &ctx, p);
        mtx34_rotate_vec3(&ahead, &mtx, &ahead);
        length = sqrt_f32(ahead.x * ahead.x + ahead.y * ahead.y);
        if (0.0f == length) {
            sin_dir = 0.0f;
            cos_dir = ef_billboard_one;
        } else {
            f32 inv = math_reciprocal(length);
            sin_dir = -ahead.x * inv;
            cos_dir = ahead.y * inv;
        }
        stretch = ef_billboard_one;
        if (ed->type_option2 != 0) {
            VEC3 move;

            ef_particle_get_move_dir(p, &move);
            stretch += 0.5f * sqrt_f32(vec3_dot(&move, &move)) / scale_y;
        }
        ef_billboard_directional_quad(self, p, &mtx, axis_x, axis_y, unused, cos_dir, sin_dir, scale_x, scale_y,
                                      stretch, &pivot, use_tex);
    }
}

/* 0x800BB488 (0x2C0): writes one particle's directional quad around its transformed position, its height
 * stretched by `stretch`. */
void ef_billboard_directional_quad(nw4r::ef::DrawBillboardStrategy* self, EfDrawParticle* p, const MTX34* mtx,
                                   f32 axis_x, f32 axis_y, f32 unused, f32 cos_dir, f32 sin_dir, f32 scale_x,
                                   f32 scale_y, f32 stretch, const EfVec2* pivot, u32 flags) {
    f32 px;
    f32 py;
    f32 xc;
    f32 xs;
    f32 yc;
    f32 ys;
    f32 ox;
    f32 oy;
    f32 a;
    f32 b;
    f32 c;
    f32 d;

    if (!IsValidPointer((u32)p)) {
        nw4r::db::Panic(ef_billboard_dir_quad_file_str, 458, ef_billboard_dir_quad_particle_str, p);
    }
    VEC3 center;
    mtx34_mult_vec3(&center, mtx, (const VEC3*)&p->world_pos);
    px = pivot->x;
    py = pivot->y;
    xc = axis_x * cos_dir;
    xs = axis_x * sin_dir;
    yc = axis_y * cos_dir;
    ys = axis_y * sin_dir;
    ox = px - scale_x * px;
    oy = scale_y * ((stretch + py) - ef_billboard_one) - py;
    VEC3 pos(center.x + (xc * ox + ys * oy), center.y + (xs * ox - yc * oy), center.z);
    a = xc * scale_x;
    b = xs * scale_x;
    c = stretch * (ys * scale_y);
    d = stretch * (yc * scale_y);
    VEC3 edge_a(a - c, b + d, ef_billboard_zero);
    VEC3 edge_b(a + c, b - d, ef_billboard_zero);
    ef_billboard_write_quad(self, &pos, (Vec*)&edge_a, (Vec*)&edge_b, flags);
}

#pragma fp_contract reset

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif


/* --------------------------------------------------------------------------------------------------
 * The out-of-line GX FIFO writers, in address order.
 * -------------------------------------------------------------------------------------------------- */

/* Ends the current FIFO command (the SDK's `GXEnd`, which writes nothing). */
void ef_billboard_gx_end(void) {}

/* Writes one u8 to the pipe. */
void ef_billboard_gx_u8(u8 value) {
    GXWGFifo.u8 = value;
}

/* Tests the low bit of a status word. */
int ef_billboard_tex_flag(u32 value) {
    return (value & 1) != 0;
}

static void ef_billboard_gx_position3f(f32 x, f32 y, f32 z);

/* Writes a vector to the pipe through the FIFO writer that follows it. */
void ef_billboard_gx_position(Vec* v) {
    f32 x = v->x;
    f32 y = v->y;
    f32 z = v->z;
    ef_billboard_gx_position3f(x, y, z);
}

/* Writes three f32 to the pipe. */
static void ef_billboard_gx_position3f(f32 x, f32 y, f32 z) {
    GXWGFifo.f32 = x;
    GXWGFifo.f32 = y;
    GXWGFifo.f32 = z;
}

/* Writes a pair of f32 to the pipe. */
void ef_billboard_vec2_set(f32* dst, f32 x, f32 y) {
    dst[0] = x;
    dst[1] = y;
}

/* --------------------------------------------------------------------------------------------------
 * The indexed four-vertex stripe writers.  They expand a (matrix, two positions) pair into four
 * vertices through `__mi__Q34nw4r4math4VEC3CFRCQ34nw4r4math4VEC3`/`__pl__Q34nw4r4math4VEC3CFRCQ34nw4r4math4VEC3` and emit them to the pipe, tagging every other vertex
 * with its index when the draw record asks for it.
 * -------------------------------------------------------------------------------------------------- */

/* SDK GX entry points, declared locally. */

/* The stripe writer (first copy): four vertices from the matrix and two positions. */
void ef_billboard_write_quad(void* unused, void* mtx, Vec* a, Vec* b, u32 flags) {
    GXBegin(0x80, 0, 4);
    VEC3 v0 = *(const VEC3*)mtx - *(const VEC3*)a;
    ef_billboard_gx_position((Vec*)&v0);
    if (ef_billboard_tex_flag(flags) != 0) {
        ef_billboard_gx_u8(0);
    }
    VEC3 v1 = *(const VEC3*)mtx - *(const VEC3*)b;
    ef_billboard_gx_position((Vec*)&v1);
    if (ef_billboard_tex_flag(flags) != 0) {
        ef_billboard_gx_u8(1);
    }
    VEC3 v2 = *(const VEC3*)mtx + *(const VEC3*)a;
    ef_billboard_gx_position((Vec*)&v2);
    if (ef_billboard_tex_flag(flags) != 0) {
        ef_billboard_gx_u8(2);
    }
    VEC3 v3 = *(const VEC3*)mtx + *(const VEC3*)b;
    ef_billboard_gx_position((Vec*)&v3);
    if (ef_billboard_tex_flag(flags) != 0) {
        ef_billboard_gx_u8(3);
    }
    ef_billboard_gx_end();
}

#ifdef __cplusplus
}
#endif

namespace nw4r {
namespace ef {

/* 0x800BB93C (0x280): the ahead-vector builder the draw setting's direction type selects. */
DrawStrategyImpl::CalcAheadFunc DrawBillboardStrategy::GetCalcAheadFunc(EfDrawParticleManager* pm) {
    EfEmitterShape* shape;

    EF_VALID_PTR_ASSERT(ef_billboard_file_str, 784, ef_billboard_resource_assert_str, pm->resource);
    shape = (EfEmitterShape*)ef_resource_draw_setting(pm->resource);
    if (!IsValidPointer((u32)shape)) {
        nw4r::db::Panic(ef_billboard_file_str, 786, ef_billboard_ed_assert_str, shape);
    }
    switch (shape->shape_0xAE) {
    case 0:
        return (CalcAheadFunc)ef_ahead_move_dir;
    case 1:
        return (CalcAheadFunc)ef_ahead_from_emitter;
    case 2:
        return (CalcAheadFunc)ef_ahead_emitter_axis_y;
    case 3:
        return (CalcAheadFunc)ef_billboard_ahead_younger;
    case 4:
        return (CalcAheadFunc)ef_billboard_ahead_neighbours;
    default:
        return (CalcAheadFunc)ef_ahead_move_dir;
    }
}

}  // namespace ef
}  // namespace nw4r

#ifdef __cplusplus
extern "C" {
#endif


/* Resolves the ahead-context position of one particle against its emitter and neighbour. */
void ef_billboard_ahead_younger(Vec* out, EfAheadArgs* args, EfWalkerObj* em) {
    EfWalkerObj* particle = (EfWalkerObj*)ef_pm_next_alive(args->particle, em);

    if (particle != 0) {
        PSVECSubtract((VEC3*)out, (VEC3*)&particle->world_pos, (VEC3*)&em->world_pos);
    } else {
        PSVECSubtract((VEC3*)out, (VEC3*)&em->world_pos, (VEC3*)&args->pos);
    }
    if (ef_vec3_normalize(out) == 0) {
        *(nw4r::math::VEC3*)out = args->prev_pos;
    }
}

/* Resolves the ahead-context position of one particle from its two neighbour particles. */
void ef_billboard_ahead_neighbours(Vec* out, EfAheadArgs* args, EfWalkerObj* em) {
    EfWalkerObj* first = (EfWalkerObj*)ef_pm_next_alive(args->particle, em);
    EfWalkerObj* second = (EfWalkerObj*)ef_pm_prev_alive(args->particle, em);

    VEC3 a(ef_billboard_zero, ef_billboard_zero, ef_billboard_zero);
    if (first != 0) {
        PSVECSubtract(&a, (VEC3*)&first->world_pos, (VEC3*)&em->world_pos);
        if (ef_vec3_normalize((Vec*)&a) == 0) {
            a = VEC3(ef_billboard_zero, ef_billboard_zero, ef_billboard_zero);
        }
    }
    VEC3 b(ef_billboard_zero, ef_billboard_zero, ef_billboard_zero);
    if (second != 0) {
        PSVECSubtract(&b, (VEC3*)&second->world_pos, (VEC3*)&em->world_pos);
        if (ef_vec3_normalize((Vec*)&b) == 0) {
            b = VEC3(ef_billboard_zero, ef_billboard_zero, ef_billboard_zero);
        }
    }
    PSVECSubtract((VEC3*)out, &a, &b);
    if (ef_vec3_normalize(out) == 0) {
        *(nw4r::math::VEC3*)out = args->prev_pos;
    }
}

/* Sets the stripe GX state (texcoord array, vertex format and position matrix). */
void ef_billboard_setup_gx(nw4r::ef::DrawStrategyImpl* self, const EfDrawInfo* em, EfDrawParticleManager* args) {
    (void)(IsValidPointer((u32)args) ||
           (nw4r::db::Panic(ef_billboard_file_str, 746, ef_billboard_pm_assert_str, args), 0));
    self->InitGraphics(args, *(EfEmitterDrawSetting*)ef_resource_draw_setting(args->resource), *em);
    GXEnableTexOffsets(0, 1, 1);
    GXSetArray(0xD, ef_billboard_texcoords, 2);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    if (self->mNumTexmap != 0) {
        GXSetVtxDesc(0xD, 2);
    }
    GXSetVtxAttrFmt(0, 9, 1, 4, 0);
    GXSetVtxAttrFmt(0, 0xD, 1, 0, 0);
    Mtx34 mtx;
    mtx34_identity(&mtx);
    GXLoadPosMtxImm((const f32(*)[4])mtx34_get_ptr(&mtx), 0);
    GXSetCurrentMtx(0);
}

#ifdef __cplusplus
}
#endif

/* The destructors are the classes' inline ones, emitted at the end of this TU; retail calls each base destructor
 * out of line from them (`bl` + `extsh` of the delete flag), which a deferred inline body only gets with inlining
 * off at its point of emission. */
#pragma dont_inline on
