/* sound/snd_reverb_mgr.h - the declaration of `snd_reverb_mgr`, which `sound/fn_800E46E8.cpp` owns (docs/plan.md 6.5 rule 2); the signature is the one its callers use. */
#ifndef MHTRI_SOUND_SND_REVERB_MGR_H
#define MHTRI_SOUND_SND_REVERB_MGR_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif
extern struct ReverbMgr snd_reverb_mgr; /* the global reverb manager (built by the unit's `__sinit`, 0x800E5398) */
#ifdef __cplusplus
}
#endif

#endif
