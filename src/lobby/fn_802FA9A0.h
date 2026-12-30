/* Declarations of `lobby/fn_802FA9A0.cpp`'s symbols and the views of the `lobby_w`/`lobby_world_block` blocks it and
 * `lobby/lb_barter.cpp` read (one view per unit, like `lobby/fn_8021E1EC.h`). */
#ifndef MHTRI_LOBBY_FN_802FA9A0_H
#define MHTRI_LOBBY_FN_802FA9A0_H

#include "types.h"

/* The lobby work block (`lobby_w`, .bss 0x806AAB44, 0x17C B in the map) as THIS range sees it: only the fields
 * below are touched - the rest of the block is filler because the range never reaches into it (rule 5's padding
 * exception).  The offsets come from the range's own code.  size: 0x17C */
typedef struct LbLobbyView {
    /* +0x000 */ u8 field_0x000;   /* the lobby screen (`lb_barter_open` sets 11) */
    /* +0x001 */ u8 unused_0x001[0x2];
    /* +0x003 */ u8 field_0x003;   /* 0 while the lobby act layer is idle */
    /* +0x004 */ u8 unused_0x004[0x4];
    /* +0x008 */ u8 field_0x008;   /* `lb_barter_open` sets it to 1 */
    /* +0x009 */ u8 unused_0x009[0x70];
    /* +0x079 */ s8 field_0x079;   /* `lb_pig_dress_refresh` sets it to 2 around the dress refresh */
    /* +0x07A */ u8 unused_0x07A[0x32];
    /* +0x0AC */ struct LbBarterWork* menu_0x0AC;  /* the open screen's work block (the trade screen's here) */
    /* +0x0B0 */ u8 unused_0x0B0[0xAF];
    /* +0x15F */ u8 kujira_0x15F;  /* == 1 while the whale event is up (`LbCheckKujiraEvent`) */
    /* +0x160 */ u8 unused_0x160[0x1];
    /* +0x161 */ u8 field_0x161;   /* the second event gate `lb_event_gate2_ck` reports */
    /* +0x162 */ u8 unused_0x162[0x1A];
} LbLobbyView; /* size: 0x17C */

/* The whale-event work at +0x4832 of the block `lobby_world_block` points at: the trader's visit.  size: 0x0C (the
 * extent this range reads; the parent block's filler covers the gap to its next field) */
typedef struct LbKujiraWork {
    /* +0x00 */ u8 flag_0x00;   /* the trade kinds of the current visit, mirrored from +0x01 */
    /* +0x01 */ u8 bits_0x01;   /* one bit per unlocked trade kind (`lb_kujira_bit_set`) */
    /* +0x02 */ s8 count_0x02;  /* days left: negative while the trader stays, positive while it is away */
    /* +0x03 */ u8 field_0x03;  /* cleared when a stay starts */
    /* +0x04 */ u16 seed_0x04;  /* the trade seed `lb_kujira_seed_roll` draws */
    /* +0x06 */ u16 item_0x06;  /* the item the trader was given (0xFB/0xED shorten the absence) */
    /* +0x08 */ u8 unused_0x08[0x4];
} LbKujiraWork; /* size: 0x0C */

/* The block the `.sbss` pointer `lobby_world_block` (0x80794880) points at, as this range sees it: the
 * mode byte at +0x3E01 (`lb_world_mode_get`), the per-kind state bytes at +0x4654 (`lb_world_upgrade_get`) and the
 * whale-event work at +0x4832.  Everything between them is filler.  size: 0x6010 (the neighbour view's extent -
 * `lobby/fn_8021E1EC.h`) */
typedef struct LbBlockView {
    /* +0x0000 */ u8 unused_0x0000[0x3E01];
    /* +0x3E01 */ u8 mode_0x3E01;   /* the scene byte the area gate compares against 4 */
    /* +0x3E02 */ u8 village_rank_0x3E02; /* raised to 1..3 by the progress entries 0x1A/0x21/0x26 */
    /* +0x3E03 */ u8 unused_0x3E03[0x3F3A - 0x3E03];
    /* +0x3F3A */ u8 level_0x3F3A;   /* raised to 1/2 by the progress entries 0x00/0x03 */
    /* +0x3F3B */ u8 unused_0x3F3B[0x3F46 - 0x3F3B];
    /* +0x3F46 */ u8 level_0x3F46;   /* raised to 1/2 by the progress entries 0x01/0x04 */
    /* +0x3F47 */ u8 unused_0x3F47[0x3F52 - 0x3F47];
    /* +0x3F52 */ u8 level_0x3F52;   /* raised to 1/2 by the progress entries 0x02/0x05 */
    /* +0x3F53 */ u8 unused_0x3F53[0x4654 - 0x3F53];
    /* +0x4654 */ union {
        u8 states_0x4654[0x1E];      /* the trade ship's save record (`quest/quest_types.h`'s `LbShipBlock`) */
        struct {
            /* +0x4654 */ u8 grade_0x4654[4];   /* the grade of each goods table (0 locked) */
            /* +0x4658 */ u8 orders_0x4658[0x18];
            /* +0x4670 */ u8 ships_0x4670;      /* how many ships sail */
            /* +0x4671 */ u8 pad_0x4671;
        }; /* size: 0x1E */
    };
    /* +0x4672 */ u8 unused_0x4672[0x4832 - 0x4672];
    /* +0x4832 */ LbKujiraWork work_0x4832;
    /* +0x483E */ u8 unused_0x483E[0x516C - 0x483E];
    /* +0x516C */ u8 kitchen_pairs_0x516C[0xF0];  /* the kitchen pairs tried offline (`quest/quest_types.h`) */
    /* +0x525C */ u8 kitchen_pairs_0x525C[0x14];  /* the pairs tried online */
    /* +0x5270 */ u8 unused_0x5270[0x6010 - 0x5270];
} LbBlockView; /* size: 0x6010 */

/* The caller's record, only ever handled by address here (`struct _ENEMY_WORK*` parameters). */
struct _ENEMY_WORK;

#ifdef __cplusplus
extern "C" {
#endif

extern LbLobbyView lobby_w;      /* .bss 0x806AAB44 */
extern LbBlockView* lobby_world_block; /* .sbss 0x80794880 */

/* The two id tables the predicates walk, in this unit's `.data` claim: 28 entries (ids 0..27) and 12 (ids 28..39),
 * each pointing at a `u16` array terminated by 0xFFFF. */
extern u16* lb_unlock_cond_tbl0[28];
extern u16* lb_unlock_cond_tbl1[12];

/* `lb_world_mode_get` (0x802FB5E4) is defined by this range and read by `lb_event_state_ck` below. */
u8 lb_world_mode_get(void);

/* The screen-filter effect's (type 0x24) four state steps `enemy/em_sub_state_prog.cpp`'s `eft036_dispatch` dispatches
 * to; the record is the effect instance (`_EFT`), the parameter keeps the caller's `_ENEMY_WORK` spelling. */
void eft036_model_create(struct _ENEMY_WORK* work);
void eft036_move(struct _ENEMY_WORK* work);
void eft036_end(struct _ENEMY_WORK* work);
void eft036_release(struct _ENEMY_WORK* work);

/* 0x802FB97C */
u32 lb_event_state_ck(void);
/* 0x802FB9F8 - whether the lobby work block's second event gate (+0x161) is up. */
u32 lb_event_gate2_ck(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
/* 0x802FB9DC - whether the whale event is up; the `ef` band calls it.  C++ linkage: the map spells it mangled
 * (rule 9). */
u32 LbCheckKujiraEvent(void);
#endif

#endif /* MHTRI_LOBBY_FN_802FA9A0_H */
