/*
 * SYN/synpitch.c - the voice half of the software synthesizer on top of AX: the pitch ratio, the sample set-up and the
 *    per-frame voice run.
 *
 * RANGE. .text 0x804E0750-0x804E1120; .data 0x8062A730-0x8062AB20 (the four pitch tables); .sdata2
 *    0x8079D388-0x8079D3A0.
 * FLAGS. the `OS` lib's group with `cflags_base`, as `SYN/synvoice.c`.
 * NAMES. the file name `synpitch.c` and the table names are GUESSES, after the CC0 reconstruction of the HOME menu's
 *    copy of this code (ACreTeam/cf-decomp ecef279ab1d5, lib/RVL_SDK/hbm/sound/synpitch.cpp), which also gives the shape
 *    of `SYNVoicePitchRatio`.
 * EVIDENCE. a translation unit of its own: `SYNVoicePitchRatio` reaches the four tables from one base that is the first
 *    table (`addi 0x0`, `+0x190`, `+0x1C0`, `+0x1F0`), and the `.sdata2` pool holds a second int-to-double constant
 *    (0x8079D390; the first is `SYN/synvoice.c`'s 0x8079D380) with 1.0, 32000, the constant and 65536 in first-use order.
 *    Where the sample set-up and run functions end is not separated.
 * SHAPES. `SYNVoiceSetupAdpcm` counts the ten coefficients with an `s16` index.
 * SHAPES. `SYNVoicePitchRatio` needs the four tables as separate statics, and adds base pitch, LFO, modulation and bend
 *    in that order.
 * SHAPES. the DSP block words are stored as words through a macro (`SYNStoreWord`), not as halfword pairs; the sample
 *    set-up functions repeat the zero stores in both branches, compute the end address before the first block store (a
 *    store between the two `voice->sample` loads forces a reload), write the `sync` word through an `axVoice` local and
 *    copy the ADPCM loop context field by field (a struct copy is a word and a halfword).
 * RESIDUALS. `SYNVoiceSetupAdpcm` 0x804E09F0: in the one-shot branch retail keeps `adpcm` in r3 (ours r10) and the
 *    divide temporaries shift with it.
 *    Measured 2026-12-31 after Whippy's `__HBMSYNSetupAdpcm`: the loop address recomputed in the one-shot branch
 *    -49 B (as a local -1.4 B), `adpcm` read before `looped` no change; no scoped pragma gains.
 * SHAPES. `SYNVoiceSetupAdpcm` takes the sample base through `SYNSampleBase`, assigns `adpcm` before it and adds
 *    `SYNAdpcmNibble(count)` (the helper's `2 + frames * 16 + rest` form is after
 *    github.com/Etrainquandt17/Whippy @ 2abb43f36085 src/homebuttonLib/sound/synsample.cpp,
 *    `__HBMSYNGetNibbleAddress`). It is compiled outside `dont_inline`, which the other sample set-up rows need.
 */

#include "types.h"

#include "AX/AXAlloc.h"
#include "AX/AXVPB.h"
#include "MIX/mix.h"
#include "SYN/syn.h"
#include "SYN/synenv.h"
#include "SYN/synvoice.h"

#pragma fp_contract off
#pragma dont_inline on

/* The pitch ratio of each cent within a semitone. */
static f32 SYNCentsTable[100] = {
        1.0f, 1.000578f, 1.001156f, 1.001734f, 1.002313f, 1.002892f,
        1.003472f, 1.004052f, 1.004632f, 1.005212f, 1.005793f, 1.006374f,
        1.006956f, 1.007537f, 1.00812f, 1.008702f, 1.009285f, 1.009868f,
        1.010451f, 1.011035f, 1.011619f, 1.012204f, 1.012789f, 1.013374f,
        1.013959f, 1.014545f, 1.015132f, 1.015718f, 1.016305f, 1.016892f,
        1.01748f, 1.018068f, 1.018656f, 1.019244f, 1.019833f, 1.020423f,
        1.021012f, 1.021602f, 1.022192f, 1.022783f, 1.023374f, 1.023965f,
        1.024557f, 1.025149f, 1.025741f, 1.026334f, 1.026927f, 1.02752f,
        1.028114f, 1.028708f, 1.029302f, 1.029897f, 1.030492f, 1.031087f,
        1.031683f, 1.032279f, 1.032876f, 1.033472f, 1.03407f, 1.034667f,
        1.035265f, 1.035863f, 1.036462f, 1.03706f, 1.03766f, 1.038259f,
        1.038859f, 1.039459f, 1.04006f, 1.040661f, 1.041262f, 1.041864f,
        1.042466f, 1.043068f, 1.043671f, 1.044274f, 1.044877f, 1.045481f,
        1.046085f, 1.046689f, 1.047294f, 1.047899f, 1.048505f, 1.049111f,
        1.049717f, 1.050323f, 1.05093f, 1.051537f, 1.052145f, 1.052753f,
        1.053361f, 1.05397f, 1.054579f, 1.055188f, 1.055798f, 1.056408f,
        1.057018f, 1.057629f, 1.05824f, 1.058851f,
};
/* The ratios of the octaves upwards. */
static f32 SYNOctaveTable[12] = {
        1.0f, 2.0f, 4.0f, 8.0f, 16.0f, 32.0f,
        64.0f, 128.0f, 256.0f, 512.0f, 1024.0f, 2048.0f,
};
/* The ratios of the semitones within an octave. */
static f32 SYNSemitoneTable[12] = {
        1.0f, 1.059463f, 1.122462f, 1.189207f, 1.259921f, 1.33484f,
        1.414214f, 1.498307f, 1.587401f, 1.681793f, 1.781797f, 1.887749f,
};
/* The ratios of the semitones downwards. */
static f32 SYNSemitoneDownTable[128] = {
        1.0f, 0.943874f, 0.890899f, 0.840896f, 0.793701f, 0.749154f,
        0.707107f, 0.66742f, 0.629961f, 0.594604f, 0.561231f, 0.529732f,
        0.5f, 0.471937f, 0.445449f, 0.420448f, 0.39685f, 0.374577f,
        0.353553f, 0.33371f, 0.31498f, 0.297302f, 0.280616f, 0.264866f,
        0.25f, 0.235969f, 0.222725f, 0.210224f, 0.198425f, 0.187288f,
        0.176777f, 0.166855f, 0.15749f, 0.148651f, 0.140308f, 0.132433f,
        0.125f, 0.117984f, 0.111362f, 0.105112f, 0.099213f, 0.093644f,
        0.088388f, 0.083427f, 0.078745f, 0.074325f, 0.070154f, 0.066216f,
        0.0625f, 0.058992f, 0.055681f, 0.052556f, 0.049606f, 0.046822f,
        0.044194f, 0.041714f, 0.039373f, 0.037163f, 0.035077f, 0.033108f,
        0.03125f, 0.029496f, 0.027841f, 0.026278f, 0.024803f, 0.023411f,
        0.022097f, 0.020857f, 0.019686f, 0.018581f, 0.017538f, 0.016554f,
        0.015625f, 0.014748f, 0.01392f, 0.013139f, 0.012402f, 0.011706f,
        0.011049f, 0.010428f, 0.009843f, 0.009291f, 0.008769f, 0.008277f,
        0.007813f, 0.007374f, 0.00696f, 0.00657f, 0.006201f, 0.005853f,
        0.005524f, 0.005214f, 0.004922f, 0.004645f, 0.004385f, 0.004139f,
        0.003906f, 0.003687f, 0.00348f, 0.003285f, 0.0031f, 0.002926f,
        0.002762f, 0.002607f, 0.002461f, 0.002323f, 0.002192f, 0.002069f,
        0.001953f, 0.001844f, 0.00174f, 0.001642f, 0.00155f, 0.001463f,
        0.001381f, 0.001304f, 0.00123f, 0.001161f, 0.001096f, 0.001035f,
        0.000977f, 0.000922f, 0.00087f, 0.000821f, 0.000775f, 0.000732f,
        0.000691f, 0.000652f,
};

/* Stores a pair of halfwords as one word, the way the DSP block is written. */
#define SYNStoreWord(firstHalf, value) (*(u32*)(firstHalf) = (value))

/* The ADPCM nibble address of a sample count: 14 samples per 16-nibble frame behind a two-nibble header. */
static inline u32 SYNAdpcmNibble(u32 count)
{
    u32 frames = count / 14;
    u32 rest = count % 14;

    return 2 + frames * 16 + rest;
}

/* The first byte of the voice's sample in the synth's ADPCM bank, as a nibble address. */
static inline u32 SYNSampleBase(SYNVoice* voice)
{
    return voice->synth->sampleBaseAdpcm + voice->sample->dataOffset;
}

/* 0x804E0750 (0x134): the playback ratio of a voice from its pitch in cents. */
f32 SYNVoicePitchRatio(SYNVoice* voice)
{
    s32 cents = voice->basePitch + voice->lfoPitchOut + voice->modLevel + voice->synth->pitchBend[voice->channel];
    cents /= 65536;

    if (cents > 0) {
        s32 octaves = cents / 1200;
        s32 semitones = cents % 1200 / 100;

        cents %= 100;

        return SYNOctaveTable[octaves] * SYNSemitoneTable[semitones] * SYNCentsTable[cents];
    } else if (cents < 0) {
        s32 semitones = cents / 100;

        cents %= 100;
        if (cents) {
            cents += 100;
            semitones -= 1;
        }

        semitones *= -1;

        return SYNSemitoneDownTable[semitones] * SYNCentsTable[cents];
    } else {
        return 1.0f;
    }
}

void SYNVoiceInitPitch(SYNVoice* voice)
{
    voice->sampleGain = (f32)voice->sample->sampleRate / 32000.0f;
    voice->basePitch = (voice->key - voice->layer->rootKey) * 100;
    voice->basePitch = (voice->basePitch + voice->layer->fineTune) << 16;
}

void SYNVoiceStartPitch(SYNVoice* voice)
{
    u32 ratio = (u32)(65536.0f * (voice->sampleGain * SYNVoicePitchRatio(voice)));
    AXPB* pb;

    voice->axVoice->pb.srcSelect = 1;
    pb = &voice->axVoice->pb;
    pb->srcRatio[0] = ratio >> 16;
    pb->srcRatio[1] = ratio;
    pb->srcFraction = 0;
    pb->srcLast[0] = 0;
    pb->srcLast[1] = 0;
    pb->srcLast[2] = 0;
    pb->srcLast[3] = 0;
    voice->axVoice->sync &= ~0x20000;
    voice->axVoice->sync |= 0x10001;
}

void SYNVoiceUpdatePitch(SYNVoice* voice)
{
    SYNStoreWord(voice->axVoice->pb.srcRatio, (u32)(65536.0f * (voice->sampleGain * SYNVoicePitchRatio(voice))));
    voice->axVoice->sync |= 0x20000;
}

#pragma dont_inline reset
void SYNVoiceSetupAdpcm(SYNVoice* voice)
{
    SYNLayer* layer = voice->layer;
    AXVPB* axVoice = voice->axVoice;
    AXPB* pb = &axVoice->pb;
    SYNAdpcm* adpcm;
    u32 base;
    u32 loopAddress;
    u32 endAddress;
    s16 i;

    if (layer->loopStart + layer->loopLength != 0) {
        voice->looped = 1;
        adpcm = voice->adpcm;
        base = SYNSampleBase(voice);
        loopAddress = base + SYNAdpcmNibble(layer->loopStart);
        endAddress = base + SYNAdpcmNibble(layer->loopStart + layer->loopLength - 1);
        SYNStoreWord(&pb->addrFormat.first, 0x10000);
        SYNStoreWord(&pb->addrLoop.hi, loopAddress);
        SYNStoreWord(&pb->addrEnd.hi, endAddress);
        SYNStoreWord(&pb->addrCurrent.hi, base + 2);
        for (i = 0; i < 10; i++) {
            pb->adpcm[i] = adpcm->coef[i];
        }
        pb->adpcmLoop.predScale = adpcm->loop.predScale;
        pb->adpcmLoop.yn1 = adpcm->loop.yn1;
        pb->adpcmLoop.yn2 = adpcm->loop.yn2;
        axVoice->sync = (axVoice->sync & 0xFFFF87FF) | 0x40000 | 0x8400;
    } else {
        voice->looped = 0;
        adpcm = voice->adpcm;
        base = SYNSampleBase(voice);
        endAddress = base + SYNAdpcmNibble(voice->sample->length - 1);
        SYNStoreWord(&pb->addrFormat.first, 0);
        SYNStoreWord(&pb->addrLoop.hi, base);
        SYNStoreWord(&pb->addrEnd.hi, endAddress);
        SYNStoreWord(&pb->addrCurrent.hi, base + 2);
        for (i = 0; i < 10; i++) {
            pb->adpcm[i] = adpcm->coef[i];
        }
        axVoice->sync = (axVoice->sync & 0xFFFF87FF) | 0x8400;
    }
}

#pragma dont_inline on
void SYNVoiceSetupPcm16(SYNVoice* voice)
{
    SYNLayer* layer = voice->layer;
    AXVPB* axVoice = voice->axVoice;
    AXPB* pb = &axVoice->pb;
    u32 base;
    u32 loopStart;
    u32 loopEnd;

    if (layer->loopStart + layer->loopLength != 0) {
        voice->looped = 1;
        base = voice->synth->sampleBasePcm16 + voice->sample->dataOffset;
        loopStart = base + layer->loopStart;
        loopEnd = loopStart + layer->loopLength - 1;
        SYNStoreWord(&pb->addrFormat.first, 0x1000A);
        SYNStoreWord(&pb->addrLoop.hi, loopStart);
        SYNStoreWord(&pb->addrEnd.hi, loopEnd);
        SYNStoreWord(&pb->addrCurrent.hi, base);
        SYNStoreWord(&pb->adpcm[0].first, 0);
        SYNStoreWord(&pb->adpcm[1].first, 0);
        SYNStoreWord(&pb->adpcm[2].first, 0);
        SYNStoreWord(&pb->adpcm[3].first, 0);
        SYNStoreWord(&pb->adpcm[4].first, 0);
        SYNStoreWord(&pb->adpcm[5].first, 0);
        SYNStoreWord(&pb->adpcm[6].first, 0);
        SYNStoreWord(&pb->adpcm[7].first, 0);
        SYNStoreWord(&pb->adpcm[8].first, 0x08000000);
        SYNStoreWord(&pb->adpcm[9].first, 0);
    } else {
        voice->looped = 0;
        base = voice->synth->sampleBasePcm16 + voice->sample->dataOffset;
        loopEnd = base + voice->sample->length - 1;
        SYNStoreWord(&pb->addrFormat.first, 0xA);
        SYNStoreWord(&pb->addrLoop.hi, base);
        SYNStoreWord(&pb->addrEnd.hi, loopEnd);
        SYNStoreWord(&pb->addrCurrent.hi, base);
        SYNStoreWord(&pb->adpcm[0].first, 0);
        SYNStoreWord(&pb->adpcm[1].first, 0);
        SYNStoreWord(&pb->adpcm[2].first, 0);
        SYNStoreWord(&pb->adpcm[3].first, 0);
        SYNStoreWord(&pb->adpcm[4].first, 0);
        SYNStoreWord(&pb->adpcm[5].first, 0);
        SYNStoreWord(&pb->adpcm[6].first, 0);
        SYNStoreWord(&pb->adpcm[7].first, 0);
        SYNStoreWord(&pb->adpcm[8].first, 0x08000000);
        SYNStoreWord(&pb->adpcm[9].first, 0);
    }
    axVoice->sync = (axVoice->sync & 0xFFFF87FF) | 0x8400;
}

void SYNVoiceSetupPcm8(SYNVoice* voice)
{
    SYNLayer* layer = voice->layer;
    AXVPB* axVoice = voice->axVoice;
    AXPB* pb = &axVoice->pb;
    u32 base;
    u32 loopStart;
    u32 loopEnd;

    if (layer->loopStart + layer->loopLength != 0) {
        voice->looped = 1;
        base = voice->synth->sampleBasePcm8 + voice->sample->dataOffset;
        loopStart = base + layer->loopStart;
        loopEnd = loopStart + layer->loopLength - 1;
        SYNStoreWord(&pb->addrFormat.first, 0x10019);
        SYNStoreWord(&pb->addrLoop.hi, loopStart);
        SYNStoreWord(&pb->addrEnd.hi, loopEnd);
        SYNStoreWord(&pb->addrCurrent.hi, base);
        SYNStoreWord(&pb->adpcm[0].first, 0);
        SYNStoreWord(&pb->adpcm[1].first, 0);
        SYNStoreWord(&pb->adpcm[2].first, 0);
        SYNStoreWord(&pb->adpcm[3].first, 0);
        SYNStoreWord(&pb->adpcm[4].first, 0);
        SYNStoreWord(&pb->adpcm[5].first, 0);
        SYNStoreWord(&pb->adpcm[6].first, 0);
        SYNStoreWord(&pb->adpcm[7].first, 0);
        SYNStoreWord(&pb->adpcm[8].first, 0x01000000);
        SYNStoreWord(&pb->adpcm[9].first, 0);
    } else {
        voice->looped = 0;
        base = voice->synth->sampleBasePcm8 + voice->sample->dataOffset;
        loopEnd = base + voice->sample->length - 1;
        SYNStoreWord(&pb->addrFormat.first, 0x19);
        SYNStoreWord(&pb->addrLoop.hi, base);
        SYNStoreWord(&pb->addrEnd.hi, loopEnd);
        SYNStoreWord(&pb->addrCurrent.hi, base);
        SYNStoreWord(&pb->adpcm[0].first, 0);
        SYNStoreWord(&pb->adpcm[1].first, 0);
        SYNStoreWord(&pb->adpcm[2].first, 0);
        SYNStoreWord(&pb->adpcm[3].first, 0);
        SYNStoreWord(&pb->adpcm[4].first, 0);
        SYNStoreWord(&pb->adpcm[5].first, 0);
        SYNStoreWord(&pb->adpcm[6].first, 0);
        SYNStoreWord(&pb->adpcm[7].first, 0);
        SYNStoreWord(&pb->adpcm[8].first, 0x01000000);
        SYNStoreWord(&pb->adpcm[9].first, 0);
    }
    axVoice->sync = (axVoice->sync & 0xFFFF87FF) | 0x8400;
}

void SYNVoiceSetupSample(SYNVoice* voice)
{
    switch (voice->sample->format) {
    case 0:
        SYNVoiceSetupAdpcm(voice);
        break;
    case 1:
        SYNVoiceSetupPcm16(voice);
        break;
    case 2:
        SYNVoiceSetupPcm8(voice);
        break;
    }
}

void SYNVoiceFreedCallback(AXVPB* axVoice)
{
    SYNSynth* synth = (SYNSynth*)axVoice->userContext;
    SYNVoice* voice = &SYNVoices[axVoice->index];

    MIXReleaseChannel(axVoice);
    if (voice->exclusiveClass != 0) {
        synth->exclusiveVoice[voice->channel][voice->exclusiveClass] = NULL;
    }
    if (synth->noteVoice[voice->channel][voice->key] == voice) {
        synth->noteVoice[voice->channel][voice->key] = NULL;
    }
    voice->synth = NULL;
    synth->voiceCount--;
}

void SYNVoiceRelease(SYNVoice* voice, u32 priority)
{
    voice->volPhase = 3;
    voice->modPhase = 3;
    AXSetVoicePriority(voice->axVoice, priority);
}

void SYNVoiceRun(u32 index)
{
    SYNSynth* synth;
    SYNVoice* voice = &SYNVoices[index];

    synth = voice->synth;

    if (synth != NULL) {
        if (voice->looped == 0 && voice->axVoice->pb.running == 0) {
            if (voice->exclusiveClass != 0) {
                synth->exclusiveVoice[voice->channel][voice->exclusiveClass] = NULL;
            }
            if (synth->noteVoice[voice->channel][voice->key] == voice) {
                synth->noteVoice[voice->channel][voice->key] = NULL;
            }
            voice->volPhase = 4;
        }
        SYNVoiceStepVolumeEnvelope(voice);
        if (voice->volPhase == 4) {
            if (voice->exclusiveClass != 0) {
                voice->synth->exclusiveVoice[voice->channel][voice->exclusiveClass] = NULL;
            }
            voice->synth = NULL;
            MIXReleaseChannel(voice->axVoice);
            AXFreeVoice(voice->axVoice);
            synth->voiceCount--;
            return;
        }
        SYNVoiceStepLfo(voice);
        SYNVoiceStepModulationEnvelope(voice);
        SYNVoiceUpdateMix(voice);
        SYNVoiceUpdatePitch(voice);
    }
}

s32 SYNVoiceBindLayer(SYNVoice* voice)
{
    SYNSynth* synth = voice->synth;
    u16 index = synth->keyMap[voice->channel]->layer[voice->key];

    if (index == 0xFFFF) {
        return 0;
    }
    voice->layer = &synth->layers[index];
    voice->region = &synth->regions[voice->layer->regionIndex];
    voice->sample = &synth->samples[voice->layer->sampleIndex];
    voice->adpcm = &synth->adpcms[voice->sample->adpcmIndex];
    return 1;
}
