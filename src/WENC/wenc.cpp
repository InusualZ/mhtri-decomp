/* WENC/wenc.cpp - the Wii remote speaker encoder (`WENCGetEncodeData`): 16-bit samples to 4-bit adaptive differential codes.
 * RANGE. .text 0x804EB22C-0x804EB510 (1 function); .rodata 0x80573C40-0x80573C80; .sdata2 0x8079D3C0-0x8079D3C8.
 *   Edges: its .rodata table and .sdata2 literal are read only by this function; both edges are 4-aligned (the
 *   function starts at 0x804EB22C, so the TU compiled without 16-byte function alignment, unlike its neighbours,
 *   whose starts are all 16-aligned).
 * FLAGS. `mw_version="GC/3.0a5.2"` (owner-approved 2026-12-23): with the body below WENCGetEncodeData is 100 % on
 *   GC/3.0a5.2 and 88.35 on the pinned Wii/1.3 (the previous Wii/1.3 source scored 93.32); the TU's 4-aligned start
 *   (its neighbours are 16-aligned) agrees with a different toolchain. No other cflags.
 * NAMES. `WENCGetEncodeData` is the map's name; the state record `WENCInfo` and its field names are read from the algorithm.
 *   The body follows github.com/robojumper/sdk_2009-12-11 @ 19e2ec48d61a `source/wenc/wenc.c` (no licence; owner-approved
 *   2026-12-23).
 */

#include "types.h"
#include "WENC/wenc.h"
#include "Runtime.PPCEABI.H/memset.h"

/* Encodes `sampleCount` samples into `out`, high nibble first; returns `sampleCount`. */
/* Source: github.com/robojumper/sdk_2009-12-11 @ 19e2ec48d61a source/wenc/wenc.c (no licence; owner-approved 2026-12-23). */
s32 WENCGetEncodeData(WENCInfo* info, u32 flags, const s16* samples, s32 sampleCount, u8* out)
{
    const f64 stepScale[8] = { 0.8984375, 0.8984375, 0.8984375, 0.8984375, 1.19921875, 1.59765625, 2.0, 2.3984375 };
    u8 nibble;
    u8* dst;
    const s16* src;
    int i;
    s32 sample;
    s32 sign;
    s32 bit2;
    s32 bit1;
    s32 bit0;
    s32 halfQuarter;
    s32 next;
    s32 shift;
    s32 index;
    s32 byteCount;
    s32 predictor;
    s32 step;
    s32 delta;
    s32 remainder;
    s32 half;
    s32 quarter;

    byteCount = (sampleCount + 1) / 2;

    memset(out, 0, byteCount);

    src = samples;
    dst = out;

    if (!(flags & 1)) {
        predictor = 0;
        step = 127;
        delta = 0;
        remainder = 0;
        half = 0;
        quarter = 0;
    } else {
        predictor = info->predictor;
        step = info->step;
        delta = info->delta;
        remainder = info->remainder;
        half = info->half;
        quarter = info->quarter;
    }

    for (i = 0; i < sampleCount; i++) {
        sign = bit2 = bit1 = bit0 = 0;

        sample = *src++;
        if (sample < predictor) {
            sign = 1;
        }

        remainder = __abs(sample - predictor);
        if (remainder >= step) {
            bit2 = 1;
            remainder -= step;
        }

        half = step / 2;
        if (remainder >= half) {
            bit1 = 1;
            remainder -= half;
        }

        quarter = half / 2;
        if (remainder >= quarter) {
            bit0 = 1;
            remainder -= quarter;
        }

        halfQuarter = quarter / 2;

        delta = (1 - sign * 2) * (step * bit2 + half * bit1 + quarter * bit0 + halfQuarter);

        if (delta > 0xffff) {
            delta = 0xffff;
        }

        if (delta < -0x10000) {
            delta = -0x10000;
        }

        next = predictor + delta;

        if (next > 0x7fff) {
            next = 0x7fff;
        }

        if (next < -0x8000) {
            next = -0x8000;
        }

        predictor = next;
        shift = (i & 1) == 0 ? 4 : 0;

        nibble = sign * 8 + bit2 * 4 + bit1 * 2 + bit0;
        dst[i / 2] |= nibble << shift;

        index = bit2 * 4 + bit1 * 2 + bit0;
        step = step * stepScale[index];

        if (step <= 0x007f) {
            step = 0x007f;
        }

        if (step >= 0x6000) {
            step = 0x6000;
        }
    }

    info->predictor = predictor;
    info->step = step;
    info->delta = delta;
    info->remainder = remainder;
    info->half = half;
    info->quarter = quarter;

    return sampleCount;
}
