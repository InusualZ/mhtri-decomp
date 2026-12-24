#ifndef MHTRI_EF_EFT002_CREATE_H
#define MHTRI_EF_EFT002_CREATE_H

#include "types.h"

/* Declarations for the symbols `src/ef/eft002_create.cpp` owns (docs/plan.md 6.5, rule 2).  C-visible;
 * kept minimal.
 */
#ifdef __cplusplus
extern "C" {
#endif

struct _EFT;

void eft002_effect_create(struct _EFT* self);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_EF_EFT002_CREATE_H */
