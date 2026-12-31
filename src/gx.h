/* The write-gather-pipe window, the small pipe writers and the SDK colour record.
 *
 * The window at 0xCC008000 is the Wii's GX FIFO; one union member per store width is exactly what the
 * SDK's `GXWGFifo` is, so a writer body reads as `GXWGFifo.u16 = value;`. The union is defined once
 * because more than one unit of the `auto` library owns a copy of the writer family (CLAUDE.md ->
 * Conventions, rule 1: a shared type lives in one header).
 *
 * The colour is the SDK's `_GXColor` (`typedef struct _GXColor { ... } GXColor;`).  The tag is
 * `_GXColor` because that is the type the mangled setters encode (`...8_GXColor`); the typedef `GXColor`
 * is the SDK's C spelling and what the draw units use.  Both are the same four bytes.  Consumers:
 * `ef/eft002.cpp`, `ef/eft007.cpp`, `ef/eft009.cpp` and `ef/fn_80114E34.cpp` carry private `_GXColor`
 * copies that move here as their units are converted; `ef/ef_drawsmoothstripestrategy.cpp` and `main.cpp` use `GXColor`.
 */
#ifndef MHTRI_GX_H
#define MHTRI_GX_H

#include "types.h"

/* size: 0x8 (the f64 member sets the alignment). */
typedef union GXWGFifo_t {
    u8 u8;   /* +0x0 */
    u16 u16; /* +0x0 */
    u32 u32; /* +0x0 */
    s8 s8;   /* +0x0 */
    s16 s16; /* +0x0 */
    s32 s32; /* +0x0 */
    f32 f32; /* +0x0 */
    f64 f64; /* +0x0 */
} GXWGFifo_t;

#define GXWGFifo (*(volatile GXWGFifo_t*)0xCC008000)

/* The SDK colour record.  `_GXColor` is the struct tag (and the name the mangled setters encode); the
 * `GXColor` typedef is the spelling the SDK's own prototypes use. size: 0x4 */
typedef struct _GXColor {
    u8 r; /* +0x0 */
    u8 g; /* +0x1 */
    u8 b; /* +0x2 */
    u8 a; /* +0x3 */
} GXColor;

/* A `GXColor` read as one word: red in bits 31..24, green 23..16, blue 15..8, alpha 7..0.  The plain copy
 * `dst = src;` is the implicit `_GXColor::operator=` (`__as__8_GXColorFRC8_GXColor`, 0x8004C4F0, emitted in
 * userdata_item.cpp), called out of line where the caller is under `#pragma dont_inline on`. size: 0x4 */
typedef union GXColorWord {
    GXColor color; /* +0x0 */
    u32 word;      /* +0x0 */
} GXColorWord;

/* The SDK signed (10-bit) colour, a POD record: `__as__10GXColorS10FRC10GXColorS10` is its implicit
 * assignment, called out of line under `#pragma dont_inline on` (g3d/g3d_resmat.cpp). size: 0x8 */
typedef struct GXColorS10 {
    s16 r; /* +0x0 */
    s16 g; /* +0x2 */
    s16 b; /* +0x4 */
    s16 a; /* +0x6 */
} GXColorS10;

/* The TEV/blend selectors the `MHchar` material setters encode (`setTevKColor__6MHcharFUl14_GXTevKColorIDP8_GXColor`,
 * `setMatAlphaBlendMode__6MHcharFUl12_GXBlendMode14_GXBlendFactor14_GXBlendFactor10_GXLogicOp`).  The
 * mangling names the type, so these are the SDK's own tag names; only the names matter for the map, the
 * values are the SDK's enumeration (the call sites use GX_BM_BLEND/GX_BL_SRCALPHA/GX_BL_INVSRCALPHA/GX_LO_CLEAR
 * and GX_KCOLOR3). */
typedef enum _GXBlendMode {
    GX_BM_NONE, GX_BM_BLEND, GX_BM_LOGIC, GX_BM_SUBTRACT, GX_MAX_BLENDMODE
} _GXBlendMode;

typedef enum _GXBlendFactor {
    GX_BL_ZERO, GX_BL_ONE, GX_BL_SRCCLR, GX_BL_INVSRCCLR,
    GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_BL_DSTALPHA, GX_BL_INVDSTALPHA
} _GXBlendFactor;

typedef enum _GXLogicOp {
    GX_LO_CLEAR, GX_LO_AND, GX_LO_REVAND, GX_LO_COPY, GX_LO_INVAND, GX_LO_NOOP, GX_LO_XOR, GX_LO_OR,
    GX_LO_NOR, GX_LO_EQUIV, GX_LO_INV, GX_LO_REVOR, GX_LO_INVCOPY, GX_LO_INVOR, GX_LO_NAND, GX_LO_SET
} _GXLogicOp;

/* The channel selector (`setMatColor__6MHcharFUl12_GXChannelID8_GXColorb` mangles its tag name). */
enum _GXChannelID {
    GX_COLOR0,
    GX_COLOR1,
    GX_ALPHA0,
    GX_ALPHA1,
    GX_COLOR0A0,
    GX_COLOR1A1,
    GX_COLORZERO,
    GX_ALPHA0A0,
    GX_ALPHA1A1,
    GX_ALPHAZERO
};

typedef enum _GXTevKColorID {
    GX_KCOLOR0, GX_KCOLOR1, GX_KCOLOR2, GX_KCOLOR3
} _GXTevKColorID;

/* The SDK's opaque texture and TLUT objects (the nw4r material blocks embed them). size: 0x20 */
typedef struct _GXTexObj {
    u32 dummy[8]; /* +0x0 */
} GXTexObj;

/* The SDK's opaque 0x40-byte light record (`GXLoadLightObjImm` loads it into the hardware).  size: 0x40 */
typedef struct _GXLightObj {
    u32 dummy[16]; /* +0x0 */
} GXLightObj;

/* size: 0xC */
typedef struct _GXTlutObj {
    u32 dummy[3]; /* +0x0 */
} GXTlutObj;

/* The SDK's opaque texture-cache and TLUT region records (`GXInitTexCacheRegion`, `GXInitTlutRegion`). size: 0x10 */
typedef struct _GXTexRegion {
    u32 dummy[4]; /* +0x0 */
} GXTexRegion;

/* size: 0x10 */
typedef struct _GXTlutRegion {
    u32 dummy[4]; /* +0x0 */
} GXTlutRegion;

/* The region allocators `GXLoadTexObj` / `GXLoadTlut` call (`GXSetTexRegionCallback`, `GXSetTlutRegionCallback`). */
typedef GXTexRegion* (*GXTexRegionCallback)(const GXTexObj* obj, s32 id);
typedef GXTlutRegion* (*GXTlutRegionCallback)(u32 idx);

/* The selectors the nw4r g3d material accessors take (their manglings encode the names). */
typedef enum _GXTexMapID {
    GX_TEXMAP0, GX_TEXMAP1, GX_TEXMAP2, GX_TEXMAP3, GX_TEXMAP4, GX_TEXMAP5, GX_TEXMAP6, GX_TEXMAP7
} _GXTexMapID;

typedef enum _GXTlut {
    GX_TLUT0, GX_TLUT1, GX_TLUT2, GX_TLUT3, GX_TLUT4, GX_TLUT5, GX_TLUT6, GX_TLUT7
} _GXTlut;

typedef enum _GXIndTexMtxID {
    GX_ITM_OFF, GX_ITM_0, GX_ITM_1, GX_ITM_2,
    GX_ITM_S0 = 5, GX_ITM_S1, GX_ITM_S2,
    GX_ITM_T0 = 9, GX_ITM_T1, GX_ITM_T2
} _GXIndTexMtxID;

typedef enum _GXTevRegID {
    GX_TEVPREV, GX_TEVREG0, GX_TEVREG1, GX_TEVREG2
} _GXTevRegID;

typedef enum _GXCompare {
    GX_NEVER, GX_LESS, GX_EQUAL, GX_LEQUAL, GX_GREATER, GX_NEQUAL, GX_GEQUAL, GX_ALWAYS
} _GXCompare;

typedef enum _GXAlphaOp {
    GX_AOP_AND, GX_AOP_OR, GX_AOP_XOR, GX_AOP_XNOR
} _GXAlphaOp;

typedef enum _GXCullMode {
    GX_CULL_NONE, GX_CULL_FRONT, GX_CULL_BACK, GX_CULL_ALL
} _GXCullMode;

#endif /* MHTRI_GX_H */
