/*
 * sound/fn_800E3CBC.cpp - the 0x800E3CBC..0x800E46E8 band: the primitive-record pools and their GX state
 * helpers.  Registered (12 functions, 2604 B).
 *
 * Naming note: the symbol map has only fn_XXXXXXXX for this range (checked with
 * `python tools/symbols/dumpmap.py lookup <addr>`: nine of the twelve addresses carry a `zz_` placeholder,
 * only prim_init_all__Fv, set_blendmode__FUcUcUc and set_zmode__FbUcb have a real dump name, and none of
 * the three is the translation unit's name).
 *
 * Module evidence.  The range has **no** `__FILE__` string: scanning every bare source-name string in
 * `orig/RMHE08/sys/main.dol` finds none in or around it, and the only Panic-carrying function in
 * 0x800E0xxx..0x800E4xxx is at 0x800E1C34.  The module therefore comes from the **placed link-neighbour**,
 * `sound/fn_800E46E8.cpp`, which starts exactly at this range's end (0x800E46E8) - the route
 * `.pi/notes/undecided-modules.report.md` used for the other `module: ?` units.  The content, however, is
 * a primitive/GX utility subsystem, not sound: the dump names `prim_init_all` / `set_blendmode` /
 * `set_zmode` suggest a `prim` subsystem whose real module may not be `sound`.  The trigger to revisit is
 * the dump showing a wider `prim_*` family elsewhere.
 *
 * What the range is, read off the disassembly:
 *   * `fn_800E3CBC` / `prim_init_all` / `fn_800E3D7C` / `sound_free_lists_reset` reset and rebuild the two record
 *     pools (`.sbss` bases `prim_rec_pool`, counts `prim_rec_count`, capacities `prim_rec_capacity`, all three
 *     GUESS names) and the six pointer free-lists (`.data` bases `lbl_80597D20`, counts `lbl_80597D38`).
 *   * `prim_list_exec` walks both record lists and drives per-record visibility, callbacks and state.
 *   * `fn_800E4148` / `fn_800E4284` / `fn_800E4390` / `fn_800E440C` / `prim_queue_draw` are the draw queue:
 *     a depth metric, a sorted insertion and the per-bucket draw dispatch.
 *   * `set_blendmode` / `set_zmode` are thin GX state wrappers (GXSetBlendMode / GXSetZMode).
 *
 * `#pragma peephole off` is load-bearing, as on the sibling `sound/` units: with the peephole pass on,
 * `prim_queue_draw`'s `rlwinm`+`cmpwi` zero test fuses into `rlwinm.`+`bne` and the whole unit loses ~5
 * points (prim_queue_draw 74.5 -> 85.3, fn_800E4148 85.8 -> 89.7, fn_800E4284 89.9 -> 94.3).
 *
 * Residuals: `prim_list_exec` (-4 B) keeps no `clrlwi` after `system_lobby_flag_get` (declared `u8` or `s32`, local or cast: all
 *   measured the same) and colours the handle and the two loop counters r23/r21/r22 where retail has r21/r22/r23 (no order of the five block locals moves it); `fn_800E4390` is
 * size-exact and differs only in register colouring (`fn_800E4390`: regsim search's best plan,
 * `cur`/`raw` block locals ahead of `f`, reaches 4/5 volatile targets and measures worse - the unnamed `@` temporary
 * stays r0 where retail has r5).  `fn_800E3D7C` reads 100 % with `p`, `i`, `base` declared in that order and
 * `i = 0, p = base` in the for-init.
 * FLAGS. `#pragma fp_contract off` for the file: retail keeps `fmuls`+`fadds` in `fn_800E4284` where one `fmadds` is
 * fused (no other row moves).
 *   Relocation names that differ from retail (pool constants, save helpers, statics): `_savegpr_20`,
 *     `_savegpr_19`, `_restgpr_20`, `_restgpr_19`, `vec3_dot`.
 *   flipcheck: `.bss` claimed, not emitted.
 *   flipcheck: `.sdata2` size gap.
 * NAMES. GUESS (from each body and its callers): `sound_free_lists_reset`.
 * RESIDUALS. `prim_list_exec`, `fn_800E4390`: see the paragraph above.
 * SHAPES. `prim_list_exec` tests `mode` with a one-case `switch` (retail's `cmpwi`; `mode == 1` gives `cmplwi`).
 * SHAPES. `set_zmode` masks the depth-write flag (`write & 0xFF`) where it passes it to `GXSetZMode`: retail narrows it with a `clrlwi`.
 * SHAPES. `prim_queue_draw` and `fn_800E4148` sit in `#pragma optimization_level 4` (only level 4 lowers the 0..1 case group as
 *            `cmplwi 1; ble` with the other cases signed); `prim_queue_draw` switches on `mode` and on the record kind; its kind-2
 *            handle is a class (`PrimKind2Obj`, a 0x1C-byte base then five placeholder virtuals) so the call is the canonical
 *            `lwz r12,0x1c(r3)` / `lwz r12,0x1c(r12)`; no table is emitted (nothing constructs it).
 * SHAPES. Local declaration order, reordered to the registers regsim's plan gives: fn_800E4390: hoisted `cur`, `raw`
 *   | prim_list_exec: hoisted `p`, `h`.
 */

#include "types.h"
#include "nw4r/math.h"
#include "sound/fn_800E3CBC.h" /* PrimRec, prim_rec_pool / prim_rec_count (rule 1, rule 2) */
#include "sound/sound_job.h" /* prim_rec_init (rule 2) */
#include "unsplit/sound.h" /* prim_rec_capacity (rule 2: the band) */
#include "sound/fn_800E46E8.h"
#include "mh3_pad.h"
#include "fn_8004CAD8/mtx.h" /* the matrix helpers */
#include "ef/nw_res_manager.h"
#include "g3d/g3d_state.h" /* g3d_state_invalidate (rule 2) */
#include "g3d/g3d_camera_types.h" /* nw4r::g3d::Camera (rule 2) */
#include "g3d/g3d_scnobj.h"       /* nw4r::g3d::ScnObj::GetMtx / GetMtxPtr (rule 2) */
#include "g3d/g3d_scnmdlsmpl.h"   /* nw4r::g3d::ScnMdlSimple::CalcSkinning (rule 2) */

#pragma peephole off
#pragma fp_contract off

/* ------------------------------------------------------------------ types */

/* The camera matrix viewed as a record; fn_800E4148 reads +0x20..+0x2C, prim_list_exec reads +0x1C.
 * Only the read fields are named; the rest is untouched padding.  size: 0x30 (approximate) */
typedef struct WorkBuf {
    /* 0x00 */ u8 pad_0x00[0x1C];
    /* 0x1C */ f32 f_0x1C;                     /* ScnObj::GetMtx writes it; read back as f1 */
    /* 0x20 */ VEC3 v_0x20;                    /* the projected point vec3_dot reads */
    /* 0x2C */ f32 f_0x2C;
};

/* The object `word_read` returns.  Only +0xB4 / +0xB8 are read.  size: 0xBC (approximate) */
typedef struct DrawCtx {
    /* 0x00 */ u8 pad_0x00[0xB4];
    /* 0xB4 */ f32 f_0xB4;
    /* 0xB8 */ f32 f_0xB8;
    /* 0xBC */ u8 pad_0xBC[0x00];
};

/* The leading vtable of a draw handle (`prim_list_exec` calls slot 3 = +0xC).  size: 0x10 */
typedef struct Obj Obj;
typedef struct ObjVtbl {
    /* 0x00 */ void (*slot0)();
    /* 0x04 */ void (*slot1)();
    /* 0x08 */ void (*slot2)();
    /* 0x0C */ void (*slot3)(Obj* self, u32 a, u32 b, WorkBuf* c);
} ObjVtbl;

/* The secondary interface `prim_queue_draw` reaches through +0x1C and whose slot at +0x1C it calls.
 * size: 0x20 (approximate) */
typedef struct ObjSub {
    /* 0x00 */ u8 pad_0x00[0x1C];
    /* 0x1C */ void (*slot7)(Obj* self, void* m);
} ObjSub;

/* The non-polymorphic head of a kind-2 draw handle: the vtable pointer sits behind it, at +0x1C.  size: 0x1C */
struct PrimKind2Base {
    /* 0x00 */ u8 pad_0x00[0x1C];
};

/* A kind-2 draw handle: `prim_queue_draw` calls its sixth virtual (vtable +0x1C, `lwz r12,0x1c(r12)`); the five
 * slots before `draw` only fix its position.  Nothing constructs it, so no table is emitted.  size: 0x20 (approximate) */
struct PrimKind2Obj : PrimKind2Base {
    virtual void slot0();
    virtual void slot1();
    virtual void slot2();
    virtual void slot3();
    virtual void slot4();
    /* untyped: the manager's +0x29084 word, passed through */
    virtual void draw(void* m);
};

/* A draw handle.  size: 0x20 */
struct Obj {
    /* 0x00 */ ObjVtbl* vtbl;
    /* 0x04 */ u8 pad_0x04[0x18];
    /* 0x1C */ ObjSub* sub;
};

/* The manager `nw_res_manager` points at; only +0x29084 is read (the trailing struct size is therefore
 * approximate - the real record is longer).  size: 0x29088 (approximate) */
typedef struct PrimMgr {
    /* 0x00000 */ u8 pad_0x00000[0x29084];
    /* 0x29084 */ void* field_0x29084;
} PrimMgr;

/* ------------------------------------------------------------------ externs */

/* Not-yet-reconstructed `sound`-band symbols (the bracketing registered units both name `sound`); the
 * declarations belong in `unsplit/sound.h` and are requested there in the outbox. */
extern "C" {
extern void* lbl_80597D20[6];   /* .data free-list bases */
extern u16 lbl_80597D38[6];     /* .data free-list counts */
extern f32 lbl_80796458;
extern f32 lbl_8079645C;
extern f32 lbl_80796460;
extern f32 lbl_80796464;
extern f32 lbl_80796468;
extern f64 lbl_80796470;
void* word_read(void* a);
/* free: retail C linkage, the map carries the unmangled name */
u32 stage_water_enabled_ck(void);
void fn_80074AA8(void* a, u32 b, f32* out, u32 d);
/* free: retail C linkage, the map carries the unmangled name */
u32 stage_water_b_enabled_ck(void);
s32 system_lobby_flag_get(void);
u32 camera_mode1_ck(void);
u32 camera_work_ck(void);
s32 my_player_no(void);
void* ef_effect_root_mtx(void* p);
f32 vec3_dot(const VEC3* a, const VEC3* b);
void scn_mdl_draw(void* p, s32 n);
void GXInvalidateVtxCache(void);
void GXSetBlendMode(u32 a, u32 b, u32 c, u32 d);
void GXSetZMode(u32 a, u32 b, u32 c);
}

/* `sound/fn_800E46E8.cpp` owns fn_800E46E8; its declaration is in sound/fn_800E46E8.h. */

/* Forward declarations for the mutually recursive bodies below. */
extern "C" s32 fn_800E4148(PrimRec* self, const WorkBuf* arg);
extern "C" void fn_800E4284(PrimRec* self, u8 layer, f32 f1, f32 f2);
extern "C" void fn_800E4390(u32* link, PrimRec* node, u32 flag);
extern "C" u32 fn_800E440C(u32* p);

/* ------------------------------------------------------------------ functions */

/* Reset record list `idx`: clear its count and run the per-slot destructor over the whole capacity. */
extern "C" void fn_800E3CBC(u8 idx)
{
    u32 i;
    PrimRec* p = (PrimRec*)prim_rec_pool[idx];

    prim_rec_count[idx] = 0;
    for (i = 0; i < prim_rec_capacity[idx]; i++, p++) {
        prim_rec_init(p);
    }
}

/* Rebuild both record lists. */
void prim_init_all(void)
{
    for (u32 i = 0; i < 2; i++) {
        fn_800E3CBC(i);
    }
}

/* Rebuild free-list `idx`: every slot points at the next one, the last is null. */
extern "C" void fn_800E3D7C(u8 idx)
{
    u32* p;
    u32 i;
    u32* base = (u32*)lbl_80597D20[idx];

    for (i = 0, p = base; i < lbl_80597D38[idx] - 1; i++) {
        *p = (u32)base + (i + 1) * 4;
        p++;
    }
    base[i] = 0;
}

/* Rebuild all six free-lists. */
extern "C" void sound_free_lists_reset(void)
{
    for (u32 i = 0; i < 6; i++) {
        fn_800E3D7C(i);
    }
}

/* The per-frame driver: for both record lists, run each live record's callback, state and draw setup.
 * `mode` selects the state filter (`1` keeps only the flag-0x2 records). */
#pragma optimization_level 4
extern "C" void prim_list_exec(void* a, u8 mode)
{
    MTX34 b40;
    MTX34 b10;
    f32 scalef;
    f32 f31;

    /* `b40` is the camera matrix the callbacks below read through the `WorkBuf` view. */
    GXInvalidateVtxCache();
    ((nw4r::g3d::Camera*)a)->GetCameraMtx(&b40);
    DrawCtx* ctx;
    u32 sel;
    u32 sub;
    PrimRec* p;
    Obj* h;
    ctx = (DrawCtx*)word_read(a);
    sel = stage_water_enabled_ck();
    if (sel == 1) {
        f31 = lbl_80796458;
        fn_80074AA8(a, 0, &scalef, 0);
    }
    sub = stage_water_b_enabled_ck();
    for (u32 i = 0; i < 2; i++) {
        p = (PrimRec*)prim_rec_pool[i];
        for (u32 j = 0; j < prim_rec_count[i]; j++, p++) {
            if (!(p->flags & 0x200)) {
                if (system_lobby_flag_get()) {
                    continue;
                }
            }
            if (p->flags & 0xC08) {
                if (camera_mode1_ck() == 1) {
                    if ((p->flags & 0x400) && (s8)my_player_no() == 0) {
                        continue;
                    }
                    if ((p->flags & 0x800) && (s8)my_player_no() == 1) {
                        continue;
                    }
                    if (p->flags & 0x8) {
                        continue;
                    }
                }
            }
            if (p->flags & 0x20) {
                if (camera_work_ck() == 1) {
                    continue;
                }
            }
            p->state = 0;
            switch (mode) {
            case 1:
                if (!(p->flags & 0x2)) {
                    continue;
                }
                break;
            }
            if (p->kind <= 1) {
                h = (Obj*)p->handle;
                if (p->started == 0) {
                    if ((p->flags & 0x40) && p->callback != 0) {
                        p->callback(p);
                    }
                    reinterpret_cast<nw4r::g3d::ScnMdlSimple*>(h)->CalcSkinning();
                    p->started = 1;
                }
                h->vtbl->slot3(h, 4, 0, (WorkBuf*)&b40);
            }
            if (!fn_800E4148(p, (WorkBuf*)&b40)) {
                continue;
            }
            switch (p->layer) {
            case 1:
            case 2: {
                f32 f1;
                if (p->flags & 1) {
                    f1 = p->pos.y;
                } else {
                    switch (p->kind) {
                    case 2:
                        f1 = ((f32*)ef_effect_root_mtx(p->handle))[7];
                        break;
                    case 0:
                    case 1:
                        reinterpret_cast<nw4r::g3d::ScnObj*>(h)->GetMtx(
                            nw4r::g3d::ScnObj::MTX_LOCAL, &b10);
                        f1 = b10.m[1][3];
                        break;
                    default:
                        f1 = lbl_80796458;
                        break;
                    }
                }
                if (sel == 1) {
                    if (f31 < scalef) {
                        if (f1 < f31) {
                            p->state = 2;
                        } else {
                            p->state = 1;
                        }
                    } else {
                        if (f1 < f31) {
                            p->state = 1;
                        } else {
                            p->state = 2;
                        }
                    }
                }
                break;
            }
            case 0:
                if (sub == 1) {
                    if (p->flags & 0x4) {
                        p->state = 2;
                    } else {
                        p->state = 1;
                    }
                }
                break;
            default:
                break;
            }
            fn_800E4284(p, p->layer, ctx->f_0xB4, ctx->f_0xB8);
        }
    }
}

/* Project the record against `arg` and decide whether it survives this frame's culling. */
extern "C" s32 fn_800E4148(PrimRec* self, const WorkBuf* arg)
{
    VEC3 v;

    if (self->flags & 0x1) {
        self->key = -(arg->f_0x2C + vec3_dot(&self->pos, &arg->v_0x20));
    } else {
        switch (self->kind) {
        case 0:
        case 1: {
            f32* m = (f32*)reinterpret_cast<nw4r::g3d::ScnObj*>(self->handle)->GetMtxPtr(nw4r::g3d::ScnObj::MTX_VIEW);
            self->key = -m[0xB];
            break;
        }
        case 2: {
            f32* m = (f32*)ef_effect_root_mtx(self->handle);
            setVector3(&v, m[3], m[7], m[11]);
            self->key = -(arg->f_0x2C + vec3_dot(&v, &arg->v_0x20));
            break;
        }
        default:
            return 0;
        }
    }
    if (self->flags & 0x80) {
        if (self->key < -self->limit_lo) {
            return 0;
        }
    }
    if (self->flags & 0x100) {
        if (self->key > self->limit_hi) {
            return 0;
        }
    }
    return 1;
}

#pragma optimization_level reset
/* Insert `self` into free-list `layer`'s sorted chain at the position the depth metric picks. */
extern "C" void fn_800E4284(PrimRec* self, u8 layer, f32 f1, f32 f2)
{
    u32* base = (u32*)lbl_80597D20[layer];
    u32 n = lbl_80597D38[layer];
    f32 t = (self->key - f1) / f2;

    if (t < lbl_80796460) {
        t = lbl_8079645C * t / lbl_80796460;
    } else {
        t = lbl_8079645C + lbl_80796464 * (lbl_80796468 - t);
    }
    if (t < lbl_80796458) {
        t = lbl_80796458;
    } else if (t > lbl_80796468) {
        t = lbl_80796468;
    }
    u32 k = (u32)((f32)(n - 1) * t);
    fn_800E4390(&base[n - k - 1], self, layer);
}

/* Sorted-list insert.  `link` is the slot the chain hangs off; the low bit of a stored link marks the
 * chain's tail, so it is masked off when a node is walked.  `flag == 0` inserts at the head. */
extern "C" void fn_800E4390(u32* link, PrimRec* node, u32 flag)
{
    PrimRec* cur;
    u32 raw;
    u32 f;
    f = flag & 0xFF;

    for (;;) {
        raw = *link;
        if (raw == 0 || (raw & 1) == 0) {
            *link = (u32)node | 1;
            node->next = raw;
            return;
        }
        cur = (PrimRec*)(raw & ~1u);
        u32 cond;
        if (f == 0) {
            cond = 1;
        } else {
            cond = (u32)(cur->key <= node->key);
        }
        if (cond) {
            *link = (u32)node | 1;
            node->next = raw;
            return;
        }
        link = &cur->next;
    }
}

/* Advance the chain head past the tag and return the node now at the head (the caller draws it). */
extern "C" u32 fn_800E440C(u32* p)
{
    u32 v = *p;

    if (v == 0) {
        return 0;
    }
    u32 n = *(u32*)v;
    if (n & 1) {
        u32 r = n & ~1u;
        *p = r;
        return r;
    }
    *p = n;
    return fn_800E440C(p);
}

#pragma optimization_level 4
/* Draw one free-list bucket.  `mode` filters on the record state. */
extern "C" void prim_queue_draw(u8 idx, u8 mode)
{
    u32 local = (u32)lbl_80597D20[idx];
    PrimRec* rec;

    for (;;) {
        rec = (PrimRec*)fn_800E440C(&local);
        local = (u32)rec;
        if (rec == 0) {
            return;
        }
        switch (mode) {
        case 2:
            if (rec->state != 2) {
                continue;
            }
            break;
        case 3:
            if (rec->state == 2) {
                continue;
            }
            break;
        }
        if ((rec->flags & 0x40) == 0 && rec->callback != 0) {
            rec->callback(rec);
        }
        rec = (PrimRec*)local;
        switch (rec->kind) {
        case 0:
        case 1:
            if (mode == 1) {
                scn_mdl_draw(rec->handle, 4);
            } else {
                scn_mdl_draw(rec->handle, -1);
            }
            continue;
        case 2: {
            PrimKind2Obj* h = (PrimKind2Obj*)rec->handle;
            void* m = ((PrimMgr*)nw_res_manager)->field_0x29084;
            h->draw(m);
            g3d_state_invalidate(0x7FF);
            continue;
        }
        }
    }
}

#pragma optimization_level reset
/* Map the three arguments through their GX enums and tail-call GXSetBlendMode. */
void set_blendmode(u8 mode, u8 src, u8 dst)
{
    u32 m;
    u32 s;

    switch (mode) {
    case 0: m = 0; break;
    case 1: m = 1; break;
    case 2: m = 2; break;
    case 3: m = 3; break;
    case 4: m = 4; break;
    case 5: m = 5; break;
    case 6: m = 6; break;
    case 7: m = 7; break;
    default: m = 4; break;
    }
    switch (src) {
    case 0: s = 0; break;
    case 1: s = 1; break;
    case 2: s = 2; break;
    case 3: s = 3; break;
    case 4: s = 4; break;
    case 5: s = 5; break;
    case 6: s = 6; break;
    case 7: s = 7; break;
    }
    u32 d;
    switch (dst) {
    case 0: d = 0; break;
    case 1: d = 1; break;
    case 3: d = 3; break;
    default: d = 1; break;
    }
    GXSetBlendMode(d, m, s, 0);
}

/* Map the depth test through the GX compare table and tail-call GXSetZMode. */
void set_zmode(bool enable, u8 func, bool write)
{
    u32 zf;
    u32 on;

    if (enable) {
        on = 1;
        zf = fn_800E46E8(func);
    } else {
        on = 0;
        zf = 3;
    }
    GXSetZMode(on, zf, write & 0xFF);
}
