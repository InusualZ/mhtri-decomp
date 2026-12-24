/*
 * SYN/synvoice.c - a software synthesizer on top of AX, part three: the voice envelopes, LFO, levels and the tables
 *    they read.
 *
 * RANGE. .text 0x804E01E0-0x804E0750; .data 0x8062A2A0-0x8062A730; .sdata2 0x8079D380-0x8079D388.  Between
 *    `SYN/synenv.c` and `SYN/synpitch.c`.  COARSE: the library's source files of this half are not separated.
 * FLAGS. the `OS` lib's group with `cflags_base` (configure.py `cflags=`): every function start of the band is
 *    16-aligned (`-O4,p` default alignment), not the 4-byte packing `cflags_os` gives.
 * NAMES. the file name `synvoice.c` is a GUESS (the library name `SYN` is a GUESS too); every `SYNVoice*` function
 *    and the tables `SYNLfoSineTable`, `SYNVolumeTable`, `SYNAttackCurve` are GUESSES from what the bodies do; no row
 *    is named in the map or the dump.
 * SHAPES. `SYNVoiceUpdateMix` passes the synth to the frame callback (`SYNFrameCallback` takes the voice, the synth and
 *    the channel). `#pragma dont_inline on` for the file with a window of `dont_inline off` around `SYNVoiceVolume`,
 *    `SYNVoiceChannelVolume` and `SYNVoiceUpdateMix` (the target expands the two level helpers in the mixer update and
 *    calls every other function).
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

f32 SYNLfoSineTable[64] = {
    0.0f, 0.09802f, 0.19509f, 0.29028f, 0.38268f, 0.4714f, 0.55557f, 0.63439f,
    0.70711f, 0.77301f, 0.83147f, 0.88192f, 0.92388f, 0.95694f, 0.98079f, 0.99518f,
    1.0f, 0.99518f, 0.98079f, 0.95694f, 0.92388f, 0.88192f, 0.83147f, 0.77301f,
    0.70711f, 0.63439f, 0.55557f, 0.4714f, 0.38268f, 0.29028f, 0.19509f, 0.09802f,
    0.0f, -0.09802f, -0.19509f, -0.29028f, -0.38268f, -0.4714f, -0.55557f, -0.63439f,
    -0.70711f, -0.77301f, -0.83147f, -0.88192f, -0.92388f, -0.95694f, -0.98079f, -0.99518f,
    -1.0f, -0.99518f, -0.98079f, -0.95694f, -0.92388f, -0.88192f, -0.83147f, -0.77301f,
    -0.70711f, -0.63439f, -0.55557f, -0.4714f, -0.38268f, -0.29028f, -0.19509f, -0.09802f,
};

s32 SYNVolumeTable[128] = {
    -62914560, -55149952, -47258631, -42642504, -39367310, -36826872,
    -34751184, -32996214, -31475990, -30135057, -28935552, -27850467,
    -26859863, -25948595, -25104893, -24319425, -23584669, -22894472,
    -22243736, -21628193, -21044231, -20488766, -19959147, -19453074,
    -18968542, -18503793, -18057274, -17627610, -17213572, -16814066,
    -16428104, -16054800, -15693348, -15343020, -15003151, -14673134,
    -14352415, -14040484, -13736873, -13441148, -13152910, -12871791,
    -12597446, -12329556, -12067826, -11811978, -11561753, -11316910,
    -11077221, -10842476, -10612472, -10387024, -10165954, -9949094,
    -9736289, -9527388, -9322252, -9120746, -8922745, -8728129,
    -8536784, -8348601, -8163479, -7981319, -7802027, -7625516,
    -7451699, -7280496, -7111830, -6945626, -6781814, -6620325,
    -6461095, -6304061, -6149164, -5996346, -5845552, -5696729,
    -5549827, -5404796, -5261590, -5120162, -4980470, -4842471,
    -4706125, -4571392, -4438236, -4306618, -4176505, -4047862,
    -3920657, -3794857, -3670432, -3547352, -3425589, -3305114,
    -3185901, -3067923, -2951155, -2835573, -2721152, -2607870,
    -2495703, -2384632, -2274633, -2165687, -2057774, -1950874,
    -1844968, -1740039, -1636067, -1533037, -1430931, -1329732,
    -1229425, -1129994, -1031424, -933700, -836808, -740733,
    -645463, -550983, -457281, -364343, -272158, -180714,
    -89998, 0,
};

s32 SYNAttackCurve[100] = {
    -62914560, -26157189, -22211529, -19903465, -18265868, -16995649,
    -15957805, -15080320, -14320208, -13649742, -13049989, -12507447,
    -12012145, -11556511, -11134660, -10741926, -10374548, -10029449,
    -9704081, -9396310, -9104329, -8826596, -8561787, -8308750,
    -8066484, -7834110, -7610850, -7396018, -7188999, -6989246,
    -6796265, -6609613, -6428887, -6253723, -6083789, -5918780,
    -5758421, -5602455, -5450650, -5302787, -5158668, -5018109,
    -4880936, -4746991, -4616126, -4488202, -4363090, -4240668,
    -4120824, -4003451, -3888449, -3775725, -3665190, -3556760,
    -3450358, -3345907, -3243339, -3142586, -3043586, -2946278,
    -2850605, -2756514, -2663953, -2572873, -2483227, -2394971,
    -2308063, -2222461, -2138128, -2055026, -1973120, -1892376,
    -1812761, -1734244, -1656795, -1580386, -1504989, -1430578,
    -1357127, -1284611, -1213008, -1142294, -1072448, -1003449,
    -935276, -867909, -801331, -735522, -670466, -606144,
    -542542, -479642, -417429, -355889, -295008, -234770,
    -175164, -116175, -57791, 0,
};

/* size: 0x3F0 - the pitch ratio tables: cents within a semitone, octaves, semitones, and semitones downwards. */
typedef struct SYNPitchTables {
    /* +0x000 */ f32 fine[100];
    /* +0x190 */ f32 octave[12];
    /* +0x1C0 */ f32 semitone[12];
    /* +0x1F0 */ f32 down[128];
} SYNPitchTables;

void SYNVoiceStepVolumeEnvelope(SYNVoice* voice)
{
    switch (voice->volPhase) {
    case 0:
        voice->volAttackBase += voice->volAttackRate;
        if (voice->volAttackBase >= 0x630000) {
            voice->volLevel = 0;
        } else {
            voice->volLevel = SYNAttackCurve[voice->volAttackBase >> 16];
        }
        if (voice->volLevel == 0) {
            voice->volPhase = 1;
        }
        break;
    case 1:
        voice->volLevel += voice->volDecayRate;
        if (voice->volLevel <= voice->volSustainLevel) {
            voice->volLevel = voice->volSustainLevel;
            voice->volPhase = 2;
        }
        if (voice->volLevel <= -0x2D00000) {
            voice->volPhase = 4;
            voice->synth->noteVoice[voice->channel][voice->key] = NULL;
        }
        break;
    case 3:
        if (voice->volLevel <= -0x2D00000) {
            voice->volPhase = 4;
        } else {
            voice->volLevel += voice->volReleaseRate;
        }
        break;
    }
}

void SYNVoiceStepModulationEnvelope(SYNVoice* voice)
{
    s32 peak = voice->modPeak;

    if (peak == 0) {
        return;
    }
    switch (voice->modPhase) {
    case 0:
        voice->modLevel += voice->modAttackRate;
        if (peak > 0) {
            if (voice->modLevel >= peak) {
                voice->modPeak = voice->modLevel;
                voice->modPhase = 1;
            }
        } else if (voice->modLevel <= peak) {
            voice->modPeak = voice->modLevel;
            voice->modPhase = 1;
        }
        break;
    case 1:
        voice->modLevel += voice->modDecayRate;
        if (peak > 0) {
            if (voice->modLevel <= 0) {
                voice->modLevel = 0;
                voice->modPeak = 0;
                return;
            }
            if (voice->modLevel <= voice->modSustainLevel) {
                voice->modLevel = voice->modSustainLevel;
                voice->modPhase = 2;
            }
        } else {
            if (voice->modLevel >= 0) {
                voice->modLevel = 0;
                voice->modPeak = 0;
                return;
            }
            if (voice->modLevel >= voice->modSustainLevel) {
                voice->modLevel = voice->modSustainLevel;
                voice->modPhase = 2;
            }
        }
        break;
    case 3:
        voice->modLevel += voice->modReleaseRate;
        if (peak > 0) {
            if (voice->modLevel <= 0) {
                voice->modLevel = 0;
                voice->modPeak = 0;
            }
        } else if (voice->modLevel >= 0) {
            voice->modLevel = 0;
            voice->modPeak = 0;
        }
        break;
    }
}

void SYNVoiceInitLfo(SYNVoice* voice)
{
    voice->lfoPitchOut = 0;
    voice->lfoVolumeOut = 0;
    voice->lfoPhase = 0;
    voice->lfoRate = voice->region->lfoRate;
    voice->lfoDelay = voice->region->lfoDelay;
    voice->lfoVolumeDepth = voice->region->lfoVolumeDepth;
    voice->lfoPitchDepth = voice->region->lfoPitchDepth;
    voice->lfoVolumeModDepth = voice->region->lfoVolumeModDepth;
    voice->lfoPitchModDepth = voice->region->lfoPitchModDepth;
}

void SYNVoiceStepLfo(SYNVoice* voice)
{
    f32 wheel;
    f32 wave;

    if (voice->lfoDelay != 0) {
        voice->lfoDelay--;
        return;
    }
    voice->lfoPhase += voice->lfoRate;
    wave = SYNLfoSineTable[(voice->lfoPhase >> 16) % 64];
    wheel = SYNKeyScaleTable[voice->synth->controller[voice->channel][1]];
    voice->lfoVolumeOut = (s32)(wave * ((f32)voice->lfoVolumeDepth + (f32)voice->lfoVolumeModDepth * wheel));
    voice->lfoPitchOut = (s32)(wave * ((f32)voice->lfoPitchDepth + (f32)voice->lfoPitchModDepth * wheel));
}

void SYNVoiceInitBaseVolume(SYNVoice* voice)
{
    voice->baseVolume = voice->layer->volumeOffset + SYNVolumeTable[voice->velocity];
}

void SYNVoiceInitPan(SYNVoice* voice)
{
    if (voice->channel == 9) {
        voice->pan = voice->region->drumPan;
    } else {
        voice->pan = voice->synth->controller[voice->channel][10];
    }
}

#pragma dont_inline off

s32 SYNVoiceVolume(SYNVoice* voice)
{
    s32 volume = voice->volLevel + voice->baseVolume;

    return (volume + voice->lfoVolumeOut) >> 16;
}

s32 SYNVoiceChannelVolume(SYNVoice* voice)
{
    SYNSynth* synth = voice->synth;

    return ((synth->masterVolume + synth->channelVolume[voice->channel]) + synth->expression[voice->channel]) >> 16;
}

void SYNVoiceUpdateMix(SYNVoice* voice)
{
    MIXSetInput(voice->axVoice, SYNVoiceVolume(voice));
    MIXSetAuxA(voice->axVoice, voice->synth->reverbSend[voice->channel] >> 16);
    MIXSetAuxB(voice->axVoice, voice->synth->chorusSend[voice->channel] >> 16);
    MIXSetFader(voice->axVoice, SYNVoiceChannelVolume(voice));
    if (voice->channel != 9) {
        MIXSetPan(voice->axVoice, voice->synth->controller[voice->channel][10]);
    }
    if (voice->synth->frameCallback != NULL) {
        voice->synth->frameCallback(voice->axVoice, voice->synth, voice->channel);
    }
}
