/* ef/eft036.h - `ef/eft036.cpp`'s camera screen filter (`_EFT` type 0x24): its spawner, for `stage/stg_w.cpp`, and its
 * state steps.  C linkage (the map rows are plain names). */
#ifndef MHTRI_EF_EFT036_H
#define MHTRI_EF_EFT036_H

#include "types.h"

struct _EFT;

#ifdef __cplusplus
extern "C" {
#endif

/* 0x802FA804 - starts the camera screen filter `kind`. */
void em_sub_area_fx2_set(u8 kind);

void eft036_models_release(struct _EFT* self);
void eft036_dispatch(struct _EFT* self);
void eft036_model_create(struct _EFT* self);
void eft036_move(struct _EFT* self);
void eft036_end(struct _EFT* self);
void eft036_release(struct _EFT* self);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_EF_EFT036_H */
