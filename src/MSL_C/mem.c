/*
 * MSL_C/mem.c - the MSL memory routines: `memmove`, `memchr`, `__memrchr`, `memcmp` and the `__copy_longs_*`
 *    helpers `memmove` calls.
 *
 * RANGE. .text 0x8045B598..0x8045B9D8 (8 functions in the map, 0x440 B).
 * FLAGS. the `Runtime.PPCEABI.H` lib's `cflags_ppceabi`.
 * FLAGS. `__copy_longs_aligned` takes a scoped `#pragma opt_lifetimes off` (same size; the row is higher with it).
 * NAMES. file name GUESS (MSL `mem`); `memcpy` and `memset` are registered separately
 *    (`Runtime.PPCEABI.H/memcpy.c`, `memset.c`).
 * EVIDENCE. call-graph closure: `memmove` calls the four `__copy_longs` helpers, nothing else calls them; no data.
 * RESIDUALS. COARSE: MSL may split `mem` and `mem_funcs`; no evidence to separate them.
 *    `memcmp` is byte-identical: regsim search's exact plan declares `d`, `c`, `p`, `q` in that order.
 * SHAPES. the copy helpers align the destination bytewise, move 32-byte blocks, then single words, then the
 *    tail bytes; the unaligned ones merge two source words per destination word.
 * SHAPES. the helpers count the block loop in its own `j`; `__copy_longs_aligned` walks the source head bytes through a
 *    local `sp` and then sets `src` before `dst`; `__copy_longs_rev_unaligned` reads the last word into `w2`.
 * SHAPES. `__copy_longs_unaligned` advances its two parameters in place through byte and word cast-lvalue views
 *    (`SRC_BYTES`/`SRC_LONGS`), MSL's own form, after koopthekoopa/wii-ipl (CC0, 43469364f615),
 *    libs/MSL/src/MSL_Common/mem_funcs.c.  The same form on `__copy_longs_rev_unaligned` scores 95.8 against 99.77.
 * RESIDUALS. __copy_longs_rev_unaligned: the tail's byte source stays in r4 where retail forms it in r3 (`add r3,r4,r9`);
 *    a separate local for it scores lower (a whole-function byte cursor -8.2 B; `src = (const u8*)ws + soff` in one
 *    expression -4.4 B; the dead `dst` as the cursor -4.0 B; regsim models the current registers as exact).
 */
#include "types.h"

static void __copy_longs_aligned(u8* dst, const u8* src, u32 n);
static void __copy_longs_rev_aligned(u8* dst, const u8* src, u32 n);
static void __copy_longs_unaligned(u8* dst, const u8* src, u32 n);
static void __copy_longs_rev_unaligned(u8* dst, const u8* src, u32 n);

/* untyped: memmove-shaped byte range */
void* memmove(void* dst, const void* src, u32 n)
{
    int reverse = (u32)dst > (u32)src;

    if (n >= 32) {
        if ((((u32)dst ^ (u32)src) & 3) != 0) {
            if (!reverse) {
                __copy_longs_unaligned((u8*)dst, (const u8*)src, n);
            } else {
                __copy_longs_rev_unaligned((u8*)dst, (const u8*)src, n);
            }
        } else {
            if (!reverse) {
                __copy_longs_aligned((u8*)dst, (const u8*)src, n);
            } else {
                __copy_longs_rev_aligned((u8*)dst, (const u8*)src, n);
            }
        }
        return dst;
    }
    if (!reverse) {
        const u8* s = src;
        u8* d = dst;

        s--;
        d--;
        n++;
        while (--n != 0) {
            *++d = *++s;
        }
    } else {
        const u8* s = src;
        u8* d = dst;

        s += n;
        d += n;
        n++;
        while (--n != 0) {
            *--d = *--s;
        }
    }
    return dst;
}

/* untyped: byte range */
void* memchr(const void* buf, int ch, u32 n)
{
    u32 want = (u8)ch;
    const u8* p = buf;

    p--;
    n++;
    while (--n != 0) {
        if (*++p == want) {
            return (void*)p;
        }
    }
    return 0;
}

/* untyped: byte range */
void* __memrchr(const void* buf, int ch, u32 n)
{
    const u8* p = buf;
    u32 want = (u8)ch;

    p += n;
    n++;
    while (--n != 0) {
        if (*--p == want) {
            return (void*)p;
        }
    }
    return 0;
}

/* untyped: byte range */
int memcmp(const void* a, const void* b, u32 n)
{
    u32 d;
    u32 c;
    const u8* p;
    const u8* q;

    q = b;
    p = a;
    p--;
    q--;
    for (n++; --n != 0;) {
        c = *++p;
        d = *++q;
        if (c != d) {
            return (*p < *q) ? -1 : 1;
        }
    }
    return 0;
}

#pragma push
#pragma opt_lifetimes off
static void __copy_longs_aligned(u8* dst, const u8* src, u32 n)
{
    u32 i = (-(u32)dst) & 3;
    u32* wd;
    u32 j;
    const u32* ws;
    const u8* sp;

    sp = src - 1;
    dst = dst - 1;
    if (i != 0) {
        n -= i;
        do {
            *++dst = *++sp;
        } while (--i != 0);
    }
    sp -= 3;
    dst -= 3;
    ws = (const u32*)sp;
    wd = (u32*)dst;
    j = n >> 5;
    if (j != 0) {
        do {
            wd[1] = ws[1];
            wd[2] = ws[2];
            wd[3] = ws[3];
            wd[4] = ws[4];
            wd[5] = ws[5];
            wd[6] = ws[6];
            wd[7] = ws[7];
            *(wd += 8) = *(ws += 8);
        } while (--j != 0);
    }
    j = (n >> 2) & 7;
    if (j != 0) {
        do {
            *++wd = *++ws;
        } while (--j != 0);
    }
    src = (const u8*)ws;
    dst = (u8*)wd;
    src += 3;
    dst += 3;
    n &= 3;
    if (n != 0) {
        do {
            *++dst = *++src;
        } while (--n != 0);
    }
}
#pragma pop

static void __copy_longs_rev_aligned(u8* dst, const u8* src, u32 n)
{
    u8* d = dst + n;
    const u8* s = src + n;
    u32 i = (u32)d & 3;
    u32* wd;
    const u32* ws;

    if (i != 0) {
        n -= i;
        do {
            *--d = *--s;
        } while (--i != 0);
    }
    wd = (u32*)d;
    ws = (const u32*)s;
    i = n >> 5;
    if (i != 0) {
        do {
            wd[-1] = ws[-1];
            wd[-2] = ws[-2];
            wd[-3] = ws[-3];
            wd[-4] = ws[-4];
            wd[-5] = ws[-5];
            wd[-6] = ws[-6];
            wd[-7] = ws[-7];
            *(wd -= 8) = *(ws -= 8);
        } while (--i != 0);
    }
    i = (n >> 2) & 7;
    if (i != 0) {
        do {
            *--wd = *--ws;
        } while (--i != 0);
    }
    d = (u8*)wd;
    s = (const u8*)ws;
    n &= 3;
    if (n != 0) {
        do {
            *--d = *--s;
        } while (--n != 0);
    }
}

/* Byte and word views of the two cursors, which the helper advances in place (MSL's own form). */
#define SRC_BYTES ((u8*)pSrc)
#define DEST_BYTES ((u8*)pDest)
#define SRC_LONGS ((u32*)pSrc)
#define DEST_LONGS ((u32*)pDest)

static void __copy_longs_unaligned(u8* pDest, const u8* pSrc, u32 n) {
    u32 i, v1, v2;
    u32 src, ls, rs;

    i = (-(u32)pDest) & 3;
    SRC_BYTES = ((u8*)pSrc) - 1;
    DEST_BYTES = ((u8*)pDest) - 1;

    if (i != 0) {
        n -= i;

        do {
            *++DEST_BYTES = *++SRC_BYTES;
        } while (--i);
    }

    src = ((u32)(SRC_BYTES + 1)) & 3;
    ls = src << 3;
    rs = 32 - ls;

    SRC_BYTES -= src;

    SRC_LONGS = &((u32*)&SRC_BYTES[1])[-1];
    DEST_LONGS = &((u32*)&DEST_BYTES[1])[-1];

    i = n >> 3;
    v1 = *++SRC_LONGS;

    do {
        v2 = *++SRC_LONGS;
        *++DEST_LONGS = (v1 << ls) | (v2 >> rs);
        v1 = *++SRC_LONGS;
        *++DEST_LONGS = (v2 << ls) | (v1 >> rs);
    } while (--i);

    if (n & 4) {
        v2 = *++SRC_LONGS;
        *++DEST_LONGS = (v1 << ls) | (v2 >> rs);
    }

    SRC_BYTES = &((u8*)&SRC_LONGS[1])[-1];
    DEST_BYTES = &((u8*)&DEST_LONGS[1])[-1];

    n &= 3;

    if (n != 0) {
        SRC_BYTES -= 4 - src;
        do {
            *++DEST_BYTES = *++SRC_BYTES;
        } while (--n);
    }
}

#pragma push
#pragma optimization_level 1
static void __copy_longs_rev_unaligned(u8* dst, const u8* src, u32 n)
{
    u8* d = dst + n;
    u32 i = (u32)d & 3;
    u32 j;
    u32 w0;
    u32 w1;
    u32 w2;
    u32 soff;
    u32 lsh;
    const u32* ws;
    u32 rsh;
    u32* wd;

    src = src + n;
    if (i != 0) {
        n -= i;
        do {
            *--d = *--src;
        } while (--i != 0);
    }
    lsh = ((u32)src << 3) & 0x18;
    soff = (u32)src & 3;
    rsh = 32 - lsh;
    j = n >> 3;
    src = src + (4 - soff);
    ws = (const u32*)src;
    wd = (u32*)d;
    w0 = *--ws;
    do {
        w1 = *--ws;
        *--wd = (w1 << lsh) | (w0 >> rsh);
        w0 = *--ws;
        *--wd = (w0 << lsh) | (w1 >> rsh);
    } while (--j != 0);
    if (n & 4) {
        w2 = *--ws;
        *--wd = (w2 << lsh) | (w0 >> rsh);
    }
    n &= 3;
    d = (u8*)wd;
    if (n != 0) {
        src = (const u8*)ws;
        src += soff;
        do {
            *--d = *--src;
        } while (--n != 0);
    }
}
#pragma pop
