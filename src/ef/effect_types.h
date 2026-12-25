/* ef/effect_types.h - the types and macros `ef/effect.cpp` and `ef/eft_model_slot.cpp` share (one definition each). */
#ifndef MHTRI_EF_EFFECT_TYPES_H
#define MHTRI_EF_EFFECT_TYPES_H

#include "types.h"
#include "nw4r/math.h"
#include "nw4r/g3d/scnmdl.h"
#include "gx.h"
#include "ef.h"
#include "pl.h"
#include "g3d/g3d_anmscn.h" /* the g3d_anmscn.cpp declarations (rule 2) */
#include "mh3_pad.h" /* VEC3::VEC3() / VEC3::operator= / VEC3(x, y, z) (rule 2) */
#include "userdata_util/mtx.h" /* the matrix helpers */

/* The effect state `eft_water_state_ck`/`eft_state_flags_set` read and write. */
typedef struct EftFrameState {
    /* +0x00 */ u32 field_0x00;
    /* +0x04 */ u8 flags_0x04;
    /* +0x05 */ u8 mode_0x05;
    /* +0x06 */ u8 pad_0x06[0x16];
    /* +0x1C */ f32 value_0x1C;
} EftFrameState; /* size: 0x20 */
#endif /* MHTRI_EF_EFFECT_TYPES_H */
