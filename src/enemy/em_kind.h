/* enemy/em_kind.h - the declarations of `enemy/em_kind.cpp` its consumers call (docs/plan.md 6.5 rule 2). */
#ifndef MHTRI_ENEMY_EM_KIND_H
#define MHTRI_ENEMY_EM_KIND_H

#include "types.h"

struct EnemyData;
struct _ENEMY_WORK;

#ifdef __cplusplus
extern "C" {
#endif

/* 0x80140C00 - the enemy data record of team `group`, entry `index`. */
struct EnemyData* enemy_data_by_team_get(u8 group, u8 index);

/* The command-stream helpers `em_kind.cpp` defines (0x801406E0-0x80140B10).  The two length readers return a
 * full word their callers narrow (`(u8)` at the use, retail's late `clrlwi`); a `u8` return re-extends at the call. */
u32 fn_801406E0(u32 code, u32 sub);
u32 em_stream_cmd_len(u8* in);
s16 fn_80140778(u8* in, u8 code, u8 mode);
s32 fn_801408B4(struct _ENEMY_WORK* self);
void fn_801409C8(struct _ENEMY_WORK* self);
void fn_80140AF8(struct _ENEMY_WORK* self, u32 a, u32 b);
void fn_80140B10(u32 unused, u32 a, u32 b);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_ENEMY_EM_KIND_H */
