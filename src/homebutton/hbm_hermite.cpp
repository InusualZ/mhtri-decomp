/*
 * homebutton/hbm_hermite.cpp - software-keyboard code of the tiHKBManager band: the kana modifier tables and their
 * toggles (voiced, semi-voiced, small, cycle), the name helpers, and the cubic Hermite and rectangle helpers.
 *
 * RANGE.     .text 0x8055EAF0..0x8055F728 (16 functions); .data 0x80652340..0x80652530 (the four kana tables and their
 *            pointer array, emitted by the source); .sbss 0x80795A78..0x80795A90 (the three toggle pairs); .ctors entry.
 * FLAGS.     GC/3.0a5.2 + cflags_hkb (configure.py); the retail object has no extab/extabindex, so `#pragma exceptions off`.
 * FLAGS.     Scoped `#pragma auto_inline on` from the toggle search to hbmKanaIsSmall: retail inlines the search and the
 *            toggles into one another and keeps their out-of-line copies (which call one another back).
 * NAMES.     GUESS file name: the band's `hbm_` prefix + the Hermite helper; no `__FILE__` string, no runtime-dump name.
 * NAMES.     GUESS names hbmKana* (the tables hold plain/voiced/semi-voiced/small kana, U+3000 for none) and the record
 *            HbmKanaPair; map rows renamed with them (request hbm-misc).
 * SHAPES.    The pairs are initialised from the non-const table array, so MWCC emits the static initialiser
 *            __sinit_\hbm_hermite_cpp (retail 0x8055F6E8) with its .ctors entry.
 * SHAPES.    hbmKanaTogglePair takes the two-entry table array and reads `map[1 - i][offset]` twice; each toggle
 *            searches the other modifier's table with a direct wcschr and returns `toggled` when it differs.
 * SHAPES.    The kana tables and pairs are defined after hbmToFullWidth, so its two literal wide strings come first in
 *            .data; the rectangle helpers take literal floats, which pools .sdata2 in retail's order.
 * SHAPES.    hbmKanaCycle reads the table element twice and keeps the `else return c;` (retail's two return blocks).
 * NAMES.     Bodies of hbmHermite and the kana toggles follow textinput::util (hermiteInterporation,
 *            KBD_ConvertDakuten/Handaku/Small, ConvertDakutenEtc) of ACreTeam/cf-decomp ecef279ab1d5 (CC0),
 *            src/lib/keyboard/tiUtil.cpp.
 * SHAPES.    hbmToWideChar reads hkb_cellphone_letter_tables (homebutton/hkb_cellphone_keys.h) as an unsized array: retail
 *            addresses it with `lis`/`@l` pairs, a sized declaration gives `@sda21`.
 * SHAPES.    hbmVec4Set takes (y, w, z, x): the parameter order that reproduces retail's register assignment.
 */

#include "types.h"
#include "sys_mem.h"

/* The retail object has no extab/extabindex: exceptions are off for this band. */
#pragma exceptions off

#include "homebutton/hbm_vu_object.h"
#include "homebutton/hbm_hermite.h"
#include "MSL_C/wstring.h"
#include "homebutton/hkb_cellphone_keys.h"
#include "MSL/strlen.h" /* strlen (rule 2) */
#include "MSL_C/string.h" /* strncpy (rule 2) */
#include "Runtime.PPCEABI.H/memset.h" /* memset (rule 2) */

/* ---------------------------------------------------------------------------------------------------
 * helpers that live in other splits.  They sit in the unsplit `main` band (fn_80501xxx / fn_8054xxx /
 * fn_8053xxx), so no registered unit owns them - rule 2 leaves them a counted gap (tools/units/stylelint.py,
 * "address band interleaves modules"), the same way the neighbouring `homebutton/gui.cpp` declares them.
 * ------------------------------------------------------------------------------------------------ */
extern "C" {


s32   strncmp(const char* a, const char* b, u32 n);



}

extern "C" {


static inline u16 hbmKanaTogglePair(const u16* map[], u16 ch)
{
    for (int i = 0; i < 2; i++) {
        const u16* first = wcschr(map[i], ch);

        if (first != 0) {
            u32 offset = first - map[i];

            if (map[1 - i][offset] != 0x3000) {
                return map[1 - i][offset];
            } else {
                return ch;
            }
        }
    }
    return ch;
}

/* 0x8055EAF0 (0x78): Maps `c` from the upper-case letter table to the same slot of the lower-case one; unchanged when
 * it is not an upper-case letter. */
u16 hbmToWideChar(u16 c)
{
    wchar_t* upper = hkb_cellphone_letter_tables[1];
    u16* found = wcschr((const u16*)upper, c);

    if (found != 0) {
        return hkb_cellphone_letter_tables[0][found - (u16*)upper];
    }
    return c;
}

/* 0x8055EB68 (0xD4): Maps an ASCII letter or digit to its full-width form (+0xFEE0) and a punctuation mark of the
 * second table to the same slot of the first; any other character is kept. */
u16 hbmToFullWidth(u16 c)
{
    u32 ch = c;

    if (ch >= 'a' && ch <= 'z') {
        return ch + 0xFEE0;
    }
    if (ch >= 'A' && ch <= 'Z') {
        return ch + 0xFEE0;
    }
    if (ch >= '0' && ch <= '9') {
        return ch + 0xFEE0;
    }
    /* size: 0x8 */
    struct {
        /* +0x00 */ const wchar_t* fullWidth;
        /* +0x04 */ const wchar_t* ascii;
    } punct = {
        L"\xFF0C" L"\xFF0E" L"\xFF01" L"\xFF1F" L"\xFF1A" L"\x3000" L"\xFF20" L"\xFF0F" L"\xFF3F" L"\xFF0D",
        L",.!?: @/_-",
    };
    u16* found = wcschr((const u16*)punct.ascii, ch);
    if (found != 0) {
        return punct.fullWidth[found - (u16*)punct.ascii];
    }
    return ch;
}

/* ---------------------------------------------------------------------------------------------------
 * the kana modifier tables (.data) and the three toggle pairs built from them (.sbss, filled by the unit's static
 * initialiser because they read the table array)
 * ------------------------------------------------------------------------------------------------ */
/* 0x80652340: the plain kana (hiragana then katakana) every other table is indexed by (59 characters and the terminator). */
u16 hbmKanaBase[60] = {
    0x3042, 0x3044, 0x3046, 0x3048, 0x304A, 0x304B, 0x304D, 0x304F, 0x3051, 0x3053,
    0x3055, 0x3057, 0x3059, 0x305B, 0x305D, 0x305F, 0x3061, 0x3064, 0x3066, 0x3068,
    0x306F, 0x3072, 0x3075, 0x3078, 0x307B, 0x3084, 0x3086, 0x3088, 0x308F, 0x30A2,
    0x30A4, 0x30A6, 0x30A8, 0x30AA, 0x30AB, 0x30AD, 0x30AF, 0x30B1, 0x30B3, 0x30B5,
    0x30B7, 0x30B9, 0x30BB, 0x30BD, 0x30BF, 0x30C1, 0x30C4, 0x30C6, 0x30C8, 0x30CF,
    0x30D2, 0x30D5, 0x30D8, 0x30DB, 0x30E4, 0x30E6, 0x30E8, 0x30EF, 0x0000, 0x0000,
};

/* 0x806523B8: the voiced (dakuten) form of each plain kana, U+3000 where there is none (59 characters and the terminator). */
u16 hbmKanaDakutenForms[60] = {
    0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x304C, 0x304E, 0x3050, 0x3052, 0x3054,
    0x3056, 0x3058, 0x305A, 0x305C, 0x305E, 0x3060, 0x3062, 0x3065, 0x3067, 0x3069,
    0x3070, 0x3073, 0x3076, 0x3079, 0x307C, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000,
    0x3000, 0x30F4, 0x3000, 0x3000, 0x30AC, 0x30AE, 0x30B0, 0x30B2, 0x30B4, 0x30B6,
    0x30B8, 0x30BA, 0x30BC, 0x30BE, 0x30C0, 0x30C2, 0x30C5, 0x30C7, 0x30C9, 0x30D0,
    0x30D3, 0x30D6, 0x30D9, 0x30DC, 0x3000, 0x3000, 0x3000, 0x3000, 0x0000, 0x0000,
};

/* 0x80652430: the semi-voiced (handakuten) form of each plain kana, U+3000 where there is none (59 characters and the terminator). */
u16 hbmKanaHandakutenForms[60] = {
    0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000,
    0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000,
    0x3071, 0x3074, 0x3077, 0x307A, 0x307D, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000,
    0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000,
    0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x30D1,
    0x30D4, 0x30D7, 0x30DA, 0x30DD, 0x3000, 0x3000, 0x3000, 0x3000, 0x0000, 0x0000,
};

/* 0x806524A8: the small form of each plain kana, U+3000 where there is none (59 characters and the terminator). */
u16 hbmKanaSmallForms[60] = {
    0x3041, 0x3043, 0x3045, 0x3047, 0x3049, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000,
    0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3063, 0x3000, 0x3000,
    0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3083, 0x3085, 0x3087, 0x308E, 0x30A1,
    0x30A3, 0x30A5, 0x30A7, 0x30A9, 0x30F5, 0x3000, 0x3000, 0x30F6, 0x3000, 0x3000,
    0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x3000, 0x30C3, 0x3000, 0x3000, 0x3000,
    0x3000, 0x3000, 0x3000, 0x3000, 0x30E3, 0x30E5, 0x30E7, 0x30EE, 0x0000, 0x0000,
};

/* 0x80652520: the four kana tables, in the order the cycle walks them. */
const u16* hbmKanaTables[4] = {
    hbmKanaBase,
    hbmKanaDakutenForms,
    hbmKanaHandakutenForms,
    hbmKanaSmallForms,
};

HbmKanaPair hbmKanaDakuten = { hbmKanaTables[0], hbmKanaTables[1] };
HbmKanaPair hbmKanaHandakuten = { hbmKanaTables[0], hbmKanaTables[2] };
HbmKanaPair hbmKanaSmall = { hbmKanaTables[0], hbmKanaTables[3] };

/* 0x8055EC3C (0x464): toggles the voiced mark of a kana, first undoing a semi-voiced or small form. */
#pragma push
#pragma auto_inline on
BOOL hbmKanaIsDakuten(u16 c);
BOOL hbmKanaIsHandakuten(u16 c);
BOOL hbmKanaIsSmall(u16 c);
u16 hbmKanaToggleDakuten(u16 c)
{
    if (c == 0x3000)
        return c;
    if (wcschr(hbmKanaHandakuten.table[1], c) != 0) {
        u16 plain = hbmKanaToggleHandakuten(c);
        u16 toggled = hbmKanaTogglePair(hbmKanaDakuten.table, plain);
        if (toggled != plain) {
            return toggled;
        } else {
            return c;
        }
    }

    if (wcschr(hbmKanaSmall.table[1], c) != 0) {
        u16 plain = hbmKanaToggleSmall(c);
        u16 toggled = hbmKanaTogglePair(hbmKanaDakuten.table, plain);
        if (toggled != plain) {
            return toggled;
        } else {
            return c;
        }
    }

    return hbmKanaTogglePair(hbmKanaDakuten.table, c);
}

u16 hbmKanaToggleHandakuten(u16 c)
{
    if (c == 0x3000)
        return c;
    if (wcschr(hbmKanaDakuten.table[1], c) != 0) {
        u16 plain = hbmKanaToggleDakuten(c);
        u16 toggled = hbmKanaTogglePair(hbmKanaHandakuten.table, plain);
        if (toggled != plain) {
            return toggled;
        } else {
            return c;
        }
    }

    return hbmKanaTogglePair(hbmKanaHandakuten.table, c);
}

u16 hbmKanaToggleSmall(u16 c)
{
    if (c == 0x3000)
        return c;
    if (wcschr(hbmKanaDakuten.table[1], c) != 0) {
        u16 plain = hbmKanaToggleDakuten(c);
        u16 toggled = hbmKanaTogglePair(hbmKanaSmall.table, plain);
        if (toggled != plain) {
            return toggled;
        } else {
            return c;
        }
    }

    return hbmKanaTogglePair(hbmKanaSmall.table, c);
}

#pragma pop


/* 0x8055F378 (0x160): cycles a kana through its plain, voiced, semi-voiced and small forms (skipping the missing ones). */
u16 hbmKanaCycle(u16 c)
{
    s32 table;
    s32 index;
    s32 step;

    if (c == 0x3000)
        return c;
    for (table = 0; table < 4; table++) {
        const u16* found = wcschr(hbmKanaTables[table], c);

        if (found != 0) {
            index = found - hbmKanaTables[table];
            break;
        }
    }
    if (table < 4) {
        for (step = 1; step < 4; step++) {
            if (hbmKanaTables[(table + step) % 4][index] != 0x3000)
                return hbmKanaTables[(table + step) % 4][index];
        }
    } else {
        return c;
    }
    return c;
}

/* ---------------------------------------------------------------------------------------------------
 * string/predicate helpers of the band's tail (the pool +0x8055F4D8..0x8055F5E8)
 * ------------------------------------------------------------------------------------------------ */
/* 0x8055F4D8 (0x38): whether `c` is a voiced kana. */
BOOL hbmKanaIsDakuten(u16 c)
{
    return wcschr(hbmKanaDakuten.table[1], c) != 0;
}

/* 0x8055F510 (0x38): whether `c` is a semi-voiced kana. */
BOOL hbmKanaIsHandakuten(u16 c)
{
    return wcschr(hbmKanaHandakuten.table[1], c) != 0;
}

/* 0x8055F548 (0x38): whether `c` is a small kana. */
BOOL hbmKanaIsSmall(u16 c)
{
    return wcschr(hbmKanaSmall.table[1], c) != 0;
}

s32 hbmNameMatches(const char* a, const char* b)
{
    u32 n = (u32)strlen(a);

    if (n >= 0x10)
        n = 0x10;
    if (strncmp(a, b, n) == 0)
        return 1;
    return 0;
}

void hbmNameCopyWithChar(char* dst, u32 n, const char* src, u32 idx, char ch)
{
    memset(dst, 0, n);
    strncpy(dst, src, n);
    dst[idx] = ch;
}

/* ---------------------------------------------------------------------------------------------------
 * constant returns
 * ------------------------------------------------------------------------------------------------ */
s32 hbmCanBreakBefore(u16 c) { (void)c; return 1; }

/* Cubic Hermite interpolation of the band's shaped-value helpers. */
f32 hbmHermite(f32 a, f32 b, f32 c, f32 d, f32 e, f32 f, f32 g)
{
    f32 dt;
    f32 sq;
    f32 h;
    f32 u;
    f32 span;
    f32 t;
    f32 result;

    dt = a - b;
    span = e - b;
    t = dt / span;
    sq = t * t;
    result = t + t;
    u = sq - t;
    span = c - f;
    h = (result * u) - sq;
    result = d + (d * u);
    h = c + (h * span);
    result += g * u;
    result = (t * d) - result;
    return h - (dt * result);
}

}

/* Stores the four components; the parameter order (y, w, z, x) is the one that reproduces retail's register
 * assignment (see SHAPES in the unit header). */
static inline void hbmVec4Set(VuVec4* self, f32 y, f32 w, f32 z, f32 x)
{
    self->x = x;
    self->z = z;
    self->w = w;
    self->y = y;
}

extern "C" {

void hbmGetScreenRect4x3(VuVec4* self)
{
    hbmVec4Set(self, -228.0f, 228.0f, 304.0f, -304.0f);
}

void hbmGetScreenRect16x9(VuVec4* self)
{
    hbmVec4Set(self, -228.0f, 228.0f, 416.0f, -416.0f);
}
}
