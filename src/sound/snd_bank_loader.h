/* sound/snd_bank_loader.h - the declarations `sound/snd_bank_loader.cpp` owns that other units call (docs/plan.md 6.5 rule 2).  The signatures are the ones the callers use;
 * a function the unit has not written yet is declared from its callers. */
#ifndef MHTRI_SOUND_SND_BANK_LOADER_H
#define MHTRI_SOUND_SND_BANK_LOADER_H

#include "types.h"

/* The four half-words `snd_voice_mix_get` copies out of a voice (its pan/mix block at +0x24). */
typedef struct SndVoiceMix {
    /* +0x00 */ u16 pan;
    /* +0x02 */ u16 curveIndex;
    /* +0x04 */ u16 field_04;
    /* +0x06 */ u16 field_06;
} SndVoiceMix; /* size: 0x8 */

#ifdef __cplusplus
extern "C" {
#endif
void snd_voice_mix_get(u32 handle, s32 id, SndVoiceMix* out);
/* 0x80791610 (.sdata) - the volume per option step `set_SE_volume`/`set_BGM_volume` index (GUESS name). */
extern u8 se_volume_table[];
void fn_800F0F9C(u8 id);
/* 0x800F0F38 - drops one reference of monster `id`'s SE slot, freeing it at zero. */
void snd_em_se_slot_release(u8 id);
/* 0x800F13D8 - loads the quest NPC's voice banks (`c_npc_nekotaku` when the call is demoted, `c_npc_sansai` otherwise). */
void snd_npc_voice_bank_load(u8 arg0, u8 arg1);
/* 0x800F16D4 - requests sound-effect slot `id` (the demo slot is skipped). */
void se_slot_req(s32 id);
#ifdef __cplusplus
}
#endif

/* 0x800EF270 / 0x800EF5C8 - set the quest stage's BGM (track, two bytes) and load the lobby quest's BGM (GUESS
 * names from the quest start). */
#ifdef __cplusplus
extern "C" {
#endif
void snd_quest_bgm_set(u8 track, u8 a, u8 b);
void snd_quest_bgm_load(void);
/* 0x800EF064 / 0x800EFAC0 - load the stage's sound bank for the map, area and rank byte, and every player slot's
 * voice banks (GUESS names from those loads; the owner spells an unused `u8` parameter on the second, its callers
 * pass none). */
void snd_stage_bank_load(u8 map, u8 area, u8 rank);
void snd_player_banks_load(void);

/* 0x800F22A8 - starts loading the lobby BGM stream (GUESS name). */
void lobby_bgm_load(void);
/* 0x800F051C - loads the sound bank pair of map `kind`'s area `index` (GUESS name). */
void snd_area_bank_load(u8 kind, u8 index);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
/* 0x800EEEFC - resets the quest sound work (C++ scope: the map row is `quest_snd_wk_init__Fv`). */
void quest_snd_wk_init(void);
#endif

#ifdef __cplusplus
/* 0x800F21AC - loads the movie's BGM (C++ scope: `movie_bgm_load__Fv`). */
void movie_bgm_load(void);
#endif

#ifdef __cplusplus
extern "C" {
#endif
/* 0x800F0554 - resets the sound bank loader (the system core's full reset). */
void snd_bank_loader_reset(void);
#ifdef __cplusplus
}
#endif

#endif
