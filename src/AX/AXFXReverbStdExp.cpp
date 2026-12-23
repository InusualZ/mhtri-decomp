/*
 * AX/AXFXReverbStdExp.cpp - the AXFX four-channel reverb body: init, settings rebuild, shutdown, the mix callback,
 *    the delay-line allocate / clear / free helpers and the settings validator.
 *
 * RANGE. .text 0x80475E30-0x80476DF0 (8 functions); .data 0x80612B20-0x80612CE0; .sdata2 0x8079D040-0x8079D080.
 *    Left edge: the end of `AX/AXFXReverbHiExp.c` (pool-proven: 0.0f repeats at 0x8079D044); right edge: the start
 *    of `AX/AXFXChorus.cpp`, which is NOT pool-proven - the tail owns no pooled data - and rests on the body
 *    owning every table and constant of the range.
 * FLAGS. the `OS` lib group with the 16-byte function alignment restored below; `#pragma fp_contract off`; loop
 *    counters are `u32`.
 * NAMES. GUESS: the AXFXReverbStdExp family for the four-channel body.  The static tables are named after their
 *    rows.  AXFXReverbStdExpGetMemSize is the SDK API name; its body is a GUESS (no target bytes).
 * RESIDUALS. none in `.text`.  `.data` 444 of 448 B (the trailing 4 B word is link fill before `OS/PPCArch`); the dead
 *    AXFXReverbStdExpGetMemSize adds `.text` the target does not carry (mwld strips it, as in `DVD/dvd_broadway.c`).
 * SHAPES. AXFXReverbStdExpCallback runs the three combs, the two series allpasses and each index wrap as `k` loops
 *    (MWCC unrolls them) with function-scope float locals, the shape of the Dolby Pro Logic II body in
 *    koopthekoopa/wii-ipl (CC0, 43469364f615), libs/RVL_SDK/src/axfx/AXFXReverbHiExpDpl2.c.  The early taps are one
 *    sum expression.
 *    ApplySettings indexes the mode tables through `reverb->mode`.
 *    AXFXReverbStdExpGetMemSize sits ahead of the init so 32000.0f leads `.sdata2` (MWCC pools literals as
 *    each function is generated); the decay exponent is a named temporary so -3.0f is pooled before 10.0.
 */

#pragma function_align 16
#pragma fp_contract off

#include "types.h"
#include "AX/AXCL.h"
#include "AX/AXFXHooks.h"
#include "AX/AXFXReverbStdExp.h"
#include "MSL/w_math.h"
#include "OS/OSInterrupt.h"
#include "Runtime.PPCEABI.H/memset.h"

extern "C" {

/* Per-mode delay-line lengths (taps 0..2 of the early network). */
static u32 sStdExpModeLength[8][3] = {
    {157, 479, 829},
    {317, 809, 1117},
    {479, 941, 1487},
    {641, 1259, 1949},
    {797, 1667, 2579},
    {967, 1901, 2903},
    {1123, 2179, 3413},
    {1279, 2477, 3889},
};

/* Per-mode tap gains. */
static f32 sStdExpModeGain[8][3] = {
    {0.4f, -1.0f, 0.3f},
    {0.5f, -0.95f, 0.3f},
    {0.6f, -0.9f, 0.3f},
    {0.75f, -0.85f, 0.3f},
    {-0.9f, 0.8f, 0.3f},
    {-1.0f, 0.7f, 0.3f},
    {-1.0f, 0.7f, 0.3f},
    {-1.0f, 0.7f, 0.3f},
};

/* Per-filter-mode lengths: three comb lines, two all-pass lines and four output lines. */
static u32 sStdExpFilterLength[7][9] = {
    {1789, 1999, 2333, 433, 149, 47, 73, 67, 71},
    {149, 293, 449, 251, 103, 47, 73, 67, 71},
    {947, 1361, 1531, 433, 137, 47, 73, 67, 71},
    {1279, 1531, 1973, 509, 149, 47, 73, 67, 71},
    {1531, 1847, 2297, 563, 179, 47, 73, 67, 71},
    {1823, 2357, 2693, 571, 137, 47, 73, 67, 71},
    {1823, 2357, 2693, 571, 179, 47, 73, 67, 71},
};

BOOL AXFXReverbStdExpAllocLines(AXFXReverbStd* reverb);
void AXFXReverbStdExpClearLines(AXFXReverbStd* reverb);
void AXFXReverbStdExpFreeLines(AXFXReverbStd* reverb);
BOOL AXFXReverbStdExpApplySettings(AXFXReverbStd* reverb);

/* Returns the delay-line bytes an init allocates for the four channels; nothing calls it, so the link strips it. */
s32 AXFXReverbStdExpGetMemSize(AXFXReverbStd* reverb)
{
    s32 words = (s32)(32000.0f * reverb->pre_delay);

    words += sStdExpModeLength[7][2];
    words += sStdExpFilterLength[6][0] + sStdExpFilterLength[6][1] + sStdExpFilterLength[6][2];
    words += sStdExpFilterLength[6][3] + sStdExpFilterLength[6][4];
    words += sStdExpFilterLength[6][5] + sStdExpFilterLength[6][6] + sStdExpFilterLength[6][7] +
             sStdExpFilterLength[6][8];
    return words * 4 * 4;
}

/* Marks the unit disabled and frees its delay lines with interrupts off. */
static inline void ReverbStdFreeLocked(AXFXReverbStd* reverb)
{
    u32 level = OSDisableInterrupts();

    reverb->flags |= 1;
    AXFXReverbStdExpFreeLines(reverb);
    OSRestoreInterrupts(level);
}

/* Builds the delay-line sizes from the mode tables, allocates the lines and arms the effect. */
BOOL AXFXReverbStdExpInit(AXFXReverbStd* reverb)
{
    u32 level = OSDisableInterrupts();

    if (AXGetMode() != 2) {
        OSRestoreInterrupts(level);
        return FALSE;
    }
    reverb->flags = 1;
    if (reverb->pre_delay < 0.0f) {
        ReverbStdFreeLocked(reverb);
        OSRestoreInterrupts(level);
        return FALSE;
    }
    reverb->size0 = sStdExpModeLength[7][2];
    reverb->size1 = (u32)(32000.0f * reverb->pre_delay);
    reverb->size2[0] = sStdExpFilterLength[6][0];
    reverb->size2[1] = sStdExpFilterLength[6][1];
    reverb->size2[2] = sStdExpFilterLength[6][2];
    reverb->size3[0] = sStdExpFilterLength[6][3];
    reverb->size3[1] = sStdExpFilterLength[6][4];
    reverb->size4[0] = sStdExpFilterLength[6][5];
    reverb->size4[1] = sStdExpFilterLength[6][6];
    reverb->size4[2] = sStdExpFilterLength[6][7];
    reverb->size4[3] = sStdExpFilterLength[6][8];
    if (!AXFXReverbStdExpAllocLines(reverb)) {
        ReverbStdFreeLocked(reverb);
        OSRestoreInterrupts(level);
        return FALSE;
    }
    AXFXReverbStdExpClearLines(reverb);
    if (!AXFXReverbStdExpApplySettings(reverb)) {
        ReverbStdFreeLocked(reverb);
        OSRestoreInterrupts(level);
        return FALSE;
    }
    reverb->flags = reverb->flags & ~1;
    OSRestoreInterrupts(level);
    return TRUE;
}

/* Rebuilds an armed unit in place: free the old lines, re-run the init, keep the flag word. */
BOOL AXFXReverbStdExpSettings(AXFXReverbStd* reverb)
{
    u32 level;

    level = OSDisableInterrupts();
    reverb->flags |= 1;
    ReverbStdFreeLocked(reverb);
    if (!AXFXReverbStdExpInit(reverb)) {
        ReverbStdFreeLocked(reverb);
        OSRestoreInterrupts(level);
        return FALSE;
    }
    reverb->flags = (reverb->flags | 2) & ~1;
    OSRestoreInterrupts(level);
    return TRUE;
}

/* Disables the unit and frees its delay lines. */
void AXFXReverbStdExpShutdown(AXFXReverbStd* reverb)
{
    u32 level = OSDisableInterrupts();

    reverb->flags |= 1;
    AXFXReverbStdExpFreeLines(reverb);
    OSRestoreInterrupts(level);
}

/* Runs one 96-sample block of the four-channel reverb network over the buffers in place. */
void AXFXReverbStdExpCallback(AXFXBufferStd* buffer, AXFXReverbStd* reverb)
{
    u32 i, j, k;

    f32* earlyLine;
    f32* allpassLine;

    s32* busParam[4];
    f32 mixed[4];
    f32 out[4];
    s32* busIn[4];
    s32* busOut[4];
    f32 in;
    f32 earlySum;
    f32* preDelayLine;
    f32 delayed;
    f32* combLine;
    f32 combOut;
    f32 allpassCoef;
    f32 lpfOut;
    f32 lpfGain;
    f32 lpfCoef;
    f32 fusedGain;
    f32 crosstalk;
    f32 others0;
    f32 others1;
    f32 others2;
    f32 others3;

    f32 sum;
    f32 tap;
    f32 feed;

    if (reverb->flags != 0) {
        reverb->flags &= ~2;
        return;
    }
    busParam[0] = buffer->out[0];
    busParam[1] = buffer->out[1];
    busParam[2] = buffer->out[2];
    busParam[3] = buffer->out[3];
    if (reverb->early_buf != 0) {
        busIn[0] = reverb->early_buf->out[0];
        busIn[1] = reverb->early_buf->out[1];
        busIn[2] = reverb->early_buf->out[2];
        busIn[3] = reverb->early_buf->out[3];
    }
    if (reverb->fused_buf != 0) {
        busOut[0] = reverb->fused_buf->out[0];
        busOut[1] = reverb->fused_buf->out[1];
        busOut[2] = reverb->fused_buf->out[2];
        busOut[3] = reverb->fused_buf->out[3];
    }
    lpfGain = 1.0f - reverb->coef10;
    lpfCoef = reverb->coef10;
    allpassCoef = reverb->coef6;
    fusedGain = 0.6f * reverb->dry_gain;
    crosstalk = 0.333333f * reverb->crosstalk;
    for (i = 0; i < 96; i++) {
        for (j = 0; j < 4; j++) {
            if (reverb->early_buf != 0) {
                in = *busParam[j] + *busIn[j]++;
            } else {
                in = *busParam[j];
            }
            earlyLine = (f32*)reverb->delay0[j];
            earlySum = (reverb->coef0 * earlyLine[reverb->early_idx[0]]) + (reverb->coef1 * earlyLine[reverb->early_idx[1]]) +
                       (reverb->coef2 * earlyLine[reverb->early_idx[2]]);
            earlyLine[reverb->early_idx[2]] = in;
            if (reverb->length1 != 0) {
                preDelayLine = (f32*)reverb->delay1[j];
                delayed = preDelayLine[reverb->idx3];
                preDelayLine[reverb->idx3] = in;
            } else {
                delayed = in;
            }
            sum = 0.0f;
            for (k = 0; k < 3; k++) {
                combLine = (f32*)reverb->delay2[j][k];
                combOut = combLine[reverb->filter_idx[k]];
                combLine[reverb->filter_idx[k]] = delayed + (combOut * reverb->filter_gain[k]);
                sum += combOut;
            }
            for (k = 0; k < 2; k++) {
                allpassLine = (f32*)reverb->delay3[j][k];
                tap = allpassLine[reverb->allpass_idx[k]];
                feed = sum + (tap * allpassCoef);
                allpassLine[reverb->allpass_idx[k]] = feed;
                sum = tap - (feed * allpassCoef);
            }
            lpfOut = (lpfGain * sum) + (lpfCoef * reverb->coef7[j]);
            reverb->coef7[j] = lpfOut;
            allpassLine = (f32*)reverb->delay4[j];
            tap = allpassLine[reverb->idx9[j]];
            feed = lpfOut + (tap * allpassCoef);
            allpassLine[reverb->idx9[j]] = feed;
            out[j] = tap - (feed * allpassCoef);
            if (++reverb->idx9[j] >= reverb->length7[j]) {
                reverb->idx9[j] = 0;
            }
            out[j] *= fusedGain;
            out[j] += earlySum;
        }
        others0 = out[1] + out[2] + out[3];
        others1 = out[0] + out[2] + out[3];
        others2 = out[0] + out[1] + out[3];
        others3 = out[0] + out[1] + out[2];
        mixed[0] = out[0] + (others0 * crosstalk);
        mixed[1] = out[1] + (others1 * crosstalk);
        mixed[2] = out[2] + (others2 * crosstalk);
        mixed[3] = out[3] + (others3 * crosstalk);
        *busParam[0]++ = (s32)(mixed[0] * reverb->mix);
        *busParam[1]++ = (s32)(mixed[1] * reverb->mix);
        *busParam[2]++ = (s32)(mixed[2] * reverb->mix);
        *busParam[3]++ = (s32)(mixed[3] * reverb->mix);
        if (reverb->fused_buf != 0) {
            *busOut[0]++ = (s32)(mixed[0] * reverb->early_gain);
            *busOut[1]++ = (s32)(mixed[1] * reverb->early_gain);
            *busOut[2]++ = (s32)(mixed[2] * reverb->early_gain);
            *busOut[3]++ = (s32)(mixed[3] * reverb->early_gain);
        }
        for (k = 0; k < 3; k++) {
            if (++reverb->early_idx[k] >= reverb->length0) {
                reverb->early_idx[k] = 0;
            }
        }
        if (reverb->length1 != 0) {
            if (++reverb->idx3 >= reverb->length1) {
                reverb->idx3 = 0;
            }
        }
        for (k = 0; k < 3; k++) {
            if (++reverb->filter_idx[k] >= reverb->filter_len[k]) {
                reverb->filter_idx[k] = 0;
            }
        }
        for (k = 0; k < 2; k++) {
            if (++reverb->allpass_idx[k] >= reverb->allpass_len[k]) {
                reverb->allpass_idx[k] = 0;
            }
        }
    }
}

/* Allocates the delay lines from the sizes the init just wrote; FALSE on the first failure. */
BOOL AXFXReverbStdExpAllocLines(AXFXReverbStd* reverb)
{
    u32 i;
    u32 j;

    for (i = 0; i < 4; i++) {
        reverb->delay0[i] = AXFXAlloc(reverb->size0 * 4);
        if (reverb->delay0[i] == 0) {
            return FALSE;
        }
        if (reverb->size1 != 0) {
            reverb->delay1[i] = AXFXAlloc(reverb->size1 * 4);
            if (reverb->delay1[i] == 0) {
                return FALSE;
            }
        } else {
            reverb->delay1[i] = 0;
        }
        for (j = 0; j < 3; j++) {
            reverb->delay2[i][j] = AXFXAlloc(reverb->size2[j] * 4);
            if (reverb->delay2[i][j] == 0) {
                return FALSE;
            }
        }
        for (j = 0; j < 2; j++) {
            reverb->delay3[i][j] = AXFXAlloc(reverb->size3[j] * 4);
            if (reverb->delay3[i][j] == 0) {
                return FALSE;
            }
        }
        reverb->delay4[i] = AXFXAlloc(reverb->size4[i] * 4);
        if (reverb->delay4[i] == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

/* Zeroes the delay lines the init just allocated. */
void AXFXReverbStdExpClearLines(AXFXReverbStd* reverb)
{
    u32 i;
    u32 j;

    for (i = 0; i < 4; i++) {
        if (reverb->delay0[i] != 0) {
            memset(reverb->delay0[i], 0, reverb->size0 * 4);
        }
        if (reverb->delay1[i] != 0) {
            memset(reverb->delay1[i], 0, reverb->size1 * 4);
        }
        for (j = 0; j < 3; j++) {
            if (reverb->delay2[i][j] != 0) {
                memset(reverb->delay2[i][j], 0, reverb->size2[j] * 4);
            }
        }
        for (j = 0; j < 2; j++) {
            if (reverb->delay3[i][j] != 0) {
                memset(reverb->delay3[i][j], 0, reverb->size3[j] * 4);
            }
        }
        if (reverb->delay4[i] != 0) {
            memset(reverb->delay4[i], 0, reverb->size4[i] * 4);
        }
    }
}

/* Frees the delay lines of an armed unit. */
void AXFXReverbStdExpFreeLines(AXFXReverbStd* reverb)
{
    u32 i;
    u32 j;

    for (i = 0; i < 4; i++) {
        if (reverb->delay0[i] != 0) {
            AXFXFree(reverb->delay0[i]);
            reverb->delay0[i] = 0;
        }
        if (reverb->delay1[i] != 0) {
            AXFXFree(reverb->delay1[i]);
            reverb->delay1[i] = 0;
        }
        for (j = 0; j < 3; j++) {
            if (reverb->delay2[i][j] != 0) {
                AXFXFree(reverb->delay2[i][j]);
                reverb->delay2[i][j] = 0;
            }
        }
        for (j = 0; j < 2; j++) {
            if (reverb->delay3[i][j] != 0) {
                AXFXFree(reverb->delay3[i][j]);
                reverb->delay3[i][j] = 0;
            }
        }
        if (reverb->delay4[i] != 0) {
            AXFXFree(reverb->delay4[i]);
            reverb->delay4[i] = 0;
        }
    }
}

/* Validates the settings against the mode tables and computes the delay lengths and filter coefficients. */
BOOL AXFXReverbStdExpApplySettings(AXFXReverbStd* reverb)
{
    u32 mode = reverb->mode;
    f32 preDelay;
    f32 decay;
    u32 len;
    u32 i;
    u32 tap;

    if (mode >= 8) {
        return FALSE;
    }
    preDelay = reverb->pre_delay2;
    if (preDelay < 0.0f || preDelay > reverb->pre_delay) {
        return FALSE;
    }
    if (reverb->filter_mode >= 6) {
        return FALSE;
    }
    if (reverb->time < 0.0f) {
        return FALSE;
    }
    if (reverb->damping < 0.0f || reverb->damping > 1.0f) {
        return FALSE;
    }
    if (reverb->coloration < 0.0f || reverb->coloration > 1.0f) {
        return FALSE;
    }
    if (reverb->crosstalk < 0.0f || reverb->crosstalk > 1.0f) {
        return FALSE;
    }
    if (reverb->out_gain < 0.0f || reverb->out_gain > 1.0f) {
        return FALSE;
    }
    if (reverb->dry_gain < 0.0f || reverb->dry_gain > 1.0f) {
        return FALSE;
    }
    if (reverb->mix < 0.0f || reverb->mix > 1.0f) {
        return FALSE;
    }
    if (reverb->early_gain < 0.0f || reverb->early_gain > 1.0f) {
        return FALSE;
    }
    reverb->length0 = sStdExpModeLength[reverb->mode][2];
    len = reverb->length0;
    reverb->early_idx[0] = len - sStdExpModeLength[reverb->mode][0];
    reverb->coef0 = reverb->out_gain * sStdExpModeGain[reverb->mode][0] * 0.6f;
    reverb->early_idx[1] = len - sStdExpModeLength[reverb->mode][1];
    reverb->coef1 = reverb->out_gain * sStdExpModeGain[reverb->mode][1] * 0.6f;
    reverb->early_idx[2] = len - sStdExpModeLength[reverb->mode][2];
    reverb->coef2 = reverb->out_gain * sStdExpModeGain[reverb->mode][2] * 0.6f;
    reverb->idx3 = 0;
    reverb->length1 = (u32)(32000.0f * preDelay);
    for (i = 0; i < 3; i++) {
        reverb->filter_idx[i] = 0;
        tap = sStdExpFilterLength[reverb->filter_mode][i];
        reverb->filter_len[i] = tap;
        decay = (-3.0f * (f32)tap) / (32000.0f * reverb->time);
        reverb->filter_gain[i] = (f32)pow(10.0, decay);
    }
    reverb->allpass_idx[0] = 0;
    reverb->allpass_len[0] = sStdExpFilterLength[reverb->filter_mode][3];
    reverb->allpass_idx[1] = 0;
    reverb->allpass_len[1] = sStdExpFilterLength[reverb->filter_mode][4];
    reverb->idx9[0] = 0;
    reverb->length7[0] = sStdExpFilterLength[reverb->filter_mode][5];
    reverb->idx9[1] = 0;
    reverb->length7[1] = sStdExpFilterLength[reverb->filter_mode][6];
    reverb->idx9[2] = 0;
    reverb->length7[2] = sStdExpFilterLength[reverb->filter_mode][7];
    reverb->idx9[3] = 0;
    reverb->length7[3] = sStdExpFilterLength[reverb->filter_mode][8];
    reverb->coef6 = reverb->damping;
    reverb->coef10 = 1.0f - reverb->coloration;
    if (reverb->coef10 > 0.95f) {
        reverb->coef10 = 0.95f;
    }
    reverb->coef7[0] = 0.0f;
    reverb->coef7[1] = 0.0f;
    reverb->coef7[2] = 0.0f;
    reverb->coef7[3] = 0.0f;
    return TRUE;
}

} /* extern "C" */
