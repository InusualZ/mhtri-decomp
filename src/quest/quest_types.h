/*
 * The quest entry band's shared types (docs/plan.md 6.5 rule 1): the records both `quest/quest_item_slot.cpp`
 * (`.text` 0x803AA4A4..0x803AB3BC) and `quest/quest_entry.cpp` (0x803AB3BC..0x803B465C) read, in one place,
 * and the `Quest*` records the result screens share (moved from the band header `unsplit/menu.h`).
 * Each unit's own functions are declared in its own header.
 */
#ifndef MHTRI_QUEST_QUEST_TYPES_H
#define MHTRI_QUEST_QUEST_TYPES_H

#include "types.h"
#include "nw4r/math.h"                /* nw4r::math::VEC3 (Q_MoveWork) */
#include "quest/quest_result_work.h"   /* Q_QuestStat, Q_ResultWork (shared with menu/ and lobby/) */
#include "id_value.h"                 /* IdValue (Q_UserData's item box) */
#include "Pl/plw.h"                   /* _EQUIP (Q_UserData's worn equipment and equipment box) */
#include "enemy/ENEMY_MINI_WORK.h"     /* _ENEMY_MINI_WORK (QuestBossSpawn) */

/* The player work record `quest_item_work_merge`'s first argument points at (defined in `pl.h`);
 * nothing here reads it, so the forward declaration is all this header needs. */
struct _PLW;

/* `Q_ItemPair` (the 4-byte item id/count slot) is `quest/quest_result_work.h`'s, included above. */

/* The same 4-byte slot as the item-slot search reads it: the count is a signed byte. */
struct Q_ItemCount {
    /* +0x0 */ u16 id;
    /* +0x2 */ s8 num;
    /* +0x3 */ u8 unused_0x3;
};  /* size: 0x4 */

/* A record/count block of the save data and of the item work: `count` entries followed by the four
 * per-group totals an index of 0x24..0x27 sums, then the run's last entry.  The run is 0x29 `u16`s:
 * `result_hunt_rank_get` weighs all 0x29, and `enemy/em_set_work.h` overlays it on a `u16[0x29]`. */
struct Q_CountSet {
    /* +0x00 */ u16 count[0x24];
    /* +0x48 */ u16 total[4];
    /* +0x50 */ u16 count_last;
};  /* size: 0x52 */

/* One 4-byte entry of the weighted lot tables the pick helpers walk (`u16` key, one payload byte and
 * one weight byte); an entry whose key is 0 ends the table. */
struct Q_LotEntry {
    /* +0x0 */ u16 id;
    /* +0x2 */ u8 value;
    /* +0x3 */ u8 weight;
};  /* size: 0x4 */

/* One 8-byte slot pair of the result rows: the id a pick is matched against, the 0x30-byte group it
 * indexes, and the two counts the pick helper walks. */
struct Q_SlotPair {
    /* +0x0 */ u8 id_0x00;
    /* +0x1 */ u8 group_0x01;
    /* +0x2 */ u8 kind_0x02;
    /* +0x3 */ u8 count_0x03;
    /* +0x4 */ u8 arg_0x04;  /* the four spawn argument bytes the area spawn copies */
    /* +0x5 */ u8 arg_0x05;
    /* +0x6 */ u8 arg_0x06;
    /* +0x7 */ u8 arg_0x07;
};  /* size: 0x8 */

/* One arena item of a result row: the item `id`, the `count` asked for and the `remaining` count. */
struct Q_ArenaItem {
    /* +0x0 */ u16 id;
    /* +0x2 */ u16 count;
    /* +0x4 */ u16 remaining;
};  /* size: 0x6 */

/* The result row `Q_ItemWork::record_0x3C` points at, as this unit reads it: only the word at +0x310,
 * whose bit 0x00800000 marks a live row.  `quest/quest_entry.cpp`'s own view of the same record
 * (`QuestRecord`, below) names the rest of it; merging the two views is a follow-up. */
struct Q_ResultRow {
    /* +0x000 */ u8 pad_0x000[0x8B];
    /* +0x08B */ u8 state_0x8B;     /* the row's state byte: 7 marks a finished quest */
    /* +0x08C */ u8 pad_0x08C[0x310 - 0x8C];
    /* +0x310 */ u32 flags_0x310;   /* bit 0x00800000: the row is live */
    /* +0x314 */ u8 pad_0x314[0x34C - 0x314];
    /* +0x34C */ s32 objective_0x34C[3];  /* the main and the two sub-quest objectives; > 0 when the quest has one */
    /* +0x358 */ u8 pad_0x358[0x372 - 0x358];
    /* +0x372 */ u16 item_id_0x372;  /* the quest's item id, 0 when it has none */
    /* +0x374 */ u16 kind_0x374;     /* the row's quest kind (stored into the item work's +0x8B) */
    /* +0x376 */ u8 pad_0x376[0x37C - 0x376];
    /* +0x37C */ u32 area_ofs_0x37C; /* byte offset of the row's area block from the row, 0 when it has none */
    /* +0x380 */ u32 em_stat_0x380;  /* the parameter `quest_em_stat_tbl_get` returns for a monster id of 32 or more */
    /* +0x384 */ Q_ArenaItem items_0x384[2];
};  /* size: 0x390 (a prefix of the 0x714-byte row) */

/* One 0x60-byte element of the quest view of the work block (`Q_ItemWork::elements_0x94`): `flags` gates
 * it, `id`/`value` are what the callers match on.  Only those three are named here. */
struct Q_Element {
    /* +0x00 */ u32 flags;
    /* +0x04 */ u16 id;
    /* +0x06 */ u16 value;
    /* +0x08 */ u8 pad_0x08[0x58];
};  /* size: 0x60 */

/* The (smallest, largest) size pair the kill bookkeeping keeps per monster kind, in percent of the base size
 * (0 while none was recorded). */
struct Q_SizePair {
    /* +0x0 */ u16 min;
    /* +0x2 */ u16 max;
};  /* size: 0x4 */

/* The (flag byte, value byte) pair `quest_grade_set` keeps per element. */
struct Q_GradePair {
    /* +0x0 */ u8 flag;
    /* +0x1 */ s8 value;
};  /* size: 0x2 */

/* The item work (`get_move_work_adrs(0)->0xDC`), the same block `quest_work_ptr` points at; only the
 * offsets this unit names are here (the lot tables' run at 0x9C is one region, addressed but not
 * walked by name).  MEASURED size 0x6AB8 (`accessextent.py quest_work` / `quest_work_ptr`):
 *   * literal - `quest_init` clears the whole block, `memset(quest_work_ptr, 0, 0x6AB8)` at 0x803AD4BC,
 *     and `em_set_start` does the same at 0x803B7FA0 (`accessextent.py quest_work`, the object form);
 *   * cross-check - the block's readers reach 0x6AB4 at their furthest (`quest_start_load`'s `stb r0,27316`),
 *     i.e. 0x6AB8 rounded up, over 364 resolved accesses in 38 functions;
 *   * the tool's own DISAGREEMENT line here is the OTHER literal: `memcpy(quest_work_ptr, ..., 0x6000)`
 *     at 0x803AD680 copies the 0x6000-byte save sub-block INTO the record, so 0x6000 is not its extent.
 * The .bss row tiles the record exactly (`quest_text_buffer` begins at 0x806CC310 = 0x806C5858 + 0x6AB8).
 *
 * The 0x94..0x490 union: the quest view (three `Q_Element`s) and the arena view (weighted lot tables) are
 * told apart by the entry kind byte of the slot's move work, `Q_MoveWork::kind_0xFC` - 4 is the arena entry.
 * Evidence: `quest_start_enter` branches on `work->kind_0xFC == 4` for the arena message and time limit, and
 * `quest_element_build`/`quest_element_clear` return unless the caller's kind is 4 before they walk
 * `lot_0x9C`; the hunt paths (`quest_grade_set`, `quest_element_find`) read `elements_0x94` only. */
struct Q_ItemWork {
    /* +0x0000 */ u8 field_0x00;
    /* +0x0001 */ u8 field_0x01;
    /* +0x0002 */ u8 pad_0x0002[0xE];
    /* +0x0010 */ u16 quest_id_0x10;  /* the accepted quest's id (`quest_id_get` outside the entry state) */
    /* +0x0012 */ u8 pad_0x0012[0x2];
    /* +0x0014 */ u8 field_0x14;
    /* +0x0015 */ u8 pad_0x0015[0x1];
    /* +0x0016 */ u8 field_0x16;
    /* +0x0017 */ u8 pad_0x0017[0x5];
    /* +0x001C */ s32 time_total_0x1C;  /* the quest's whole time limit in frames */
    /* +0x0020 */ s32 time_base_0x20;  /* the time limit the screen counts down from (copied from +0x24) */
    /* +0x0024 */ s32 time_limit_0x24;  /* the quest time limit in frames */
    /* +0x0028 */ s32 frame_count_0x28;  /* frames the quest step has run (the element sync goes every 32) */
    /* +0x002C */ u8 step_0x2C;  /* the entry/result states set it to 2; the lobby acts bump it when they take over */
    /* +0x002D */ u8 field_0x2D;
    /* +0x002E */ u8 pad_0x002E[0x2];
    /* +0x0030 */ s32 rec_value_0x30;  /* copied from the accepted row's +0x34C word */
    /* +0x0034 */ s32 rec_value_0x34;  /* copied from the accepted row's +0x358 word */
    /* +0x0038 */ u32 rec_flags_0x38;  /* copied from the accepted row's +0x310 flag word */
    /* +0x003C */ Q_ResultRow* record_0x3C;  /* the current result row, 0 when there is none */
    /* +0x0040 */ Q_ItemCount slots_0x40[5];  /* the five delivered-item slots `quest_item_slot_add` merges into */
    /* +0x0054 */ u8 rot_0x54;  /* the round-robin slot the next new id takes */
    /* +0x0055 */ u8 flag_0x55;  /* set when a slot changed */
    /* +0x0056 */ u8 pad_0x0056[0x2];
    /* +0x0058 */ s8 supply_step_0x58;  /* the next step of the supply drop schedule */
    /* +0x0059 */ s8 time_rank_0x59;   /* the time limit in 9000-frame (2.5 minute) steps: the schedule's row */
    /* +0x005A */ u16 rand_state_0x5A;  /* the quest random source's state halfword */
    /* +0x005C */ s32 field_0x5C;
    /* +0x0060 */ s32 field_0x60;
    /* +0x0064 */ u8 pad_0x0064[0x8];
    /* +0x006C */ u16 rand_words_0x6C[15];  /* the clock snapshot words the seed sums */
    /* +0x008A */ u8 pad_0x008A[0x1];
    /* +0x008B */ s8 supply_kind_0x8B;  /* the supply drop kind (`Q_ResultRow::kind_0x374`): 0 none, 1 timed, 2 late */
    /* +0x008C */ u8 pad_0x008C[0x2];
    /* +0x008E */ s8 supply_limit_0x8E;  /* drops allowed: 1, or 2 when not kind 2 and the local slot has progressed */
    /* +0x008F */ s8 supply_count_0x8F;  /* drops delivered */
    /* +0x0090 */ s8 field_0x90;
    /* +0x0091 */ u8 faint_count_0x91;  /* faints so far (all players) */
    /* +0x0092 */ s8 my_faint_count_0x92;  /* faints of the local player (an `s8`: the result screen stores it into an `s8` without `extsb`) */
    /* +0x0093 */ u8 grade_0x93;  /* the quest grade `quest_grade_set` derives */
    /* +0x0094 */ union {
        struct {   /* the quest view of the block */
            /* +0x0094 */ Q_Element elements_0x94[3];  /* the three quest elements */
            /* +0x01B4 */ u8 pad_0x01B4[0x120];
            /* +0x02D4 */ u8 armed_0x2D4[3];  /* per-element "armed" bytes `quest_monsters_release` walks */
            /* +0x02D7 */ u8 pad_0x02D7[0xD];
            /* +0x02E4 */ s32 fee_0x2E4;  /* GUESS name: the quest fee; the result pays the host twice it back */
            /* +0x02E8 */ s32 reward_0x2E8;  /* the quest reward left to lose */
            /* +0x02EC */ s32 sub_reward_0x2EC[2];  /* the two sub-quests' rewards */
            /* +0x02F4 */ s32 penalty_0x2F4;  /* the reward one faint costs */
            /* +0x02F8 */ s32 points_0x2F8;  /* the main quest's hunter points */
            /* +0x02FC */ u8 pad_0x02FC[0x4];
            /* +0x0300 */ s32 sub_points_0x300[2];  /* the two sub-quests' hunter points */
            /* +0x0308 */ u8 result_kind_0x308;
            /* +0x0309 */ u8 pad_0x0309[0x3];
            /* +0x030C */ u8 field_0x30C;
            /* +0x030D */ u8 pad_0x030D[0x14];
            /* +0x0321 */ u8 respawn_kind_0x321;  /* the monster id the finish step respawns (0 = none) */
            /* +0x0322 */ u8 pad_0x0322[0x1];
            /* +0x0323 */ u8 respawn_gate_0x323;  /* the finish step respawns only while this is 3 */
            /* +0x0324 */ u8 pad_0x0324[0x148];
            /* +0x046C */ u16 slot_key_0x46C[6];  /* the spawn order of each monster slot, 0xFFFF when empty */
            /* +0x0478 */ u8 spawn_args_0x478[4][6];  /* each slot's four spawn argument bytes */
        };
        struct {   /* the arena view: the same bytes as weighted lot tables */
            /* +0x0094 */ u8 pad_0x0094[0x8];
            /* +0x009C */ union {
                /* +0x009C */ Q_LotEntry lot_0x9C[0xFD];  /* the first weighted lot table */
                struct {
                    /* +0x009C */ Q_LotEntry lot_e0a_0x9C[0xB];   /* element 0's own table (see `lot_e0b`) */
                    /* +0x00C8 */ Q_LotEntry lot_e0b_0xC8[0xD];   /* its second table: `quest_pair_roll_first` walks both */
                    /* +0x00FC */ Q_LotEntry lot_e1_0xFC[0x18];   /* element 1's table */
                    /* +0x015C */ Q_LotEntry lot_e2_0x15C[0xCD];  /* element 2's table */
                };
                /* +0x009C */ u8 pad_0x009C[0x3F4];
            };
        };
    };
    /* +0x0490 */ Q_CountSet set_c;
    /* +0x04E2 */ Q_CountSet set_d;
    /* +0x0534 */ Q_SizePair size_0x534[0x24];  /* the smallest/largest size of each monster kind slain or captured */
    /* +0x05C4 */ u8 pad_0x05C4[0x14];
    /* +0x05D8 */ u16 score_0x5D8;  /* the run's point score */
    /* +0x05DA */ u8 pad_0x05DA[0x6];
    /* +0x05E0 */ u8 field_0x5E0;  /* `quest_entry_setup` stores 40 */
    /* +0x05E1 */ u8 pad_0x05E1[0x1];
    /* +0x05E2 */ Q_ItemPair supply_0x5E2[0x18];  /* the quest's supply pairs `quest_item_pair_copy_block` fills */
    /* +0x0642 */ u8 pad_0x0642[0x42];
    /* +0x0684 */ u32 bits_0x684[2];  /* the lobby act handlers' mask words, cleared at entry */
    /* +0x068C */ u8 pad_0x068C[0x3];
    /* +0x068F */ Q_GradePair grade_pair_0x68F[3];  /* per-element grade pairs (flag byte, value byte) */
    /* +0x0695 */ u8 pad_0x0695[0x60C7];
    /* +0x675C */ s32 hunt_active_0x675C;  /* non-zero while a hunt is running */
    /* +0x6760 */ u8 release_kind_0x6760;  /* the kind released when the hand-off has no armed element */
    /* +0x6761 */ u8 pad_0x6761[0x17];
    /* +0x6778 */ Q_ItemPair pouch_0x6778[35];  /* the carried-item pouch: 0x18 + 8 pairs, then the flag bytes */
    /* +0x6804 */ u8 pad_0x6804[0x173];
    /* +0x6977 */ u8 hunt_end_0x6977;  /* set when the quest hand-off has released its monsters */
    /* +0x6978 */ u8 phase_0x6978;  /* the finish step's phase: 0 wait, 1/2 respawn, 3 done */
    /* +0x6979 */ u8 pad_0x6979[0x3];
    /* +0x697C */ s32 counter_0x697C;  /* frames the finish step has waited */
    /* +0x6980 */ u8 tier_count_0x6980[2];  /* how many monster rolls each of the two tiers makes */
    /* +0x6982 */ u8 pad_0x6982[0x2];
    /* +0x6984 */ u16 tier_monster_0x6984[2];  /* the monster id whose lot table each tier rolls */
    /* +0x6988 */ u8 pad_0x6988[0x4];
    /* +0x698C */ s32 tier_zenny_0x698C[2];  /* the reward per monster of each tier */
    /* +0x6994 */ u8 pad_0x6994[0x4];
    /* +0x6998 */ s32 tier_points_0x6998[2];  /* the hunter points per monster of each tier */
    /* +0x69A0 */ u8 pad_0x69A0[0x5];
    /* +0x69A5 */ u8 area_count_0x69A5;  /* how many area records `area_0x69A8` holds */
    /* +0x69A6 */ u8 pad_0x69A6[0x2];
    /* +0x69A8 */ u32 area_0x69A8[32];  /* the area entry handles `em_area_entry_make` returns */
    /* +0x6A28 */ u8 area_state_0x6A28;  /* 1 until `quest_area_list_refill` rebuilds the list (then 2) */
    /* +0x6A29 */ u8 flag_0x6A29;  /* cleared by the area list build; the lobby sets it when the entry reaches its limit */
    /* +0x6A2A */ s8 count_0x6A2A;  /* entries in the arena item table below */
    /* +0x6A2B */ u8 pad_0x6A2B[0x1];
    /* +0x6A2C */ Q_ArenaItem arena_items_0x6A2C[2];  /* the two arena items the record carries */
    /* +0x6A38 */ s8 time_class_0x6A38;  /* the next minute mark (`quest_time_class_tbl`) to announce, 0 for none */
    /* +0x6A39 */ s8 time_warned_0x6A39;  /* set once the quest step has announced the time limit */
    /* +0x6A3A */ u8 entry_send_0x6A3A[7];  /* the quest entry-send header block */
    /* +0x6A41 */ u8 pad_0x6A41[0x7];
    /* +0x6A48 */ f64 timer_0x6A48;  /* the clock `quest_init` zeroes, held at `OSGetTime` while a demo runs */
    /* +0x6A50 */ f64 timer_0x6A50;
    /* +0x6A58 */ f64 timer_rate_0x6A58;  /* the clock's rate divisor (`quest_clock_real_step`) */
    /* +0x6A60 */ f64 time_left_0x6A60;   /* the real-time limit the clock counts down */
    /* +0x6A68 */ u8 lobby_result_0x6A68;  /* the result the lobby hand-off (step 4) repeats */
    /* +0x6A69 */ u8 pad_0x6A69[0x37];
    /* +0x6AA0 */ s32 state_0x6AA0;  /* the state word `quest_work_state_get` returns */
    /* +0x6AA4 */ Q_QuestStat stat_0x6AA4;  /* the quest stat (the gallery demo of quest 44 sets valid, word_0x04, bit 1 of byte_0x01) */
    /* +0x6AB4 */ u8 pad_0x6AB4[0x4];
};  /* size: 0x6AB8 */

/* The game's save/user block, seen only as the four count blocks this unit reads.  It is the arena
 * buffer `get_userdata` hands out (`*(void**)(&system_w + 0x95C)`, set by `ef/system_core.cpp`'s
 * `memory_layout_init`), and 0x6000 is the whole extent `fn_80047398.cpp`'s `userdata_init`/`userdata_clear`
 * clear with `memset(get_userdata(), 0, 0x6000)`.  Nothing reads at or past it: of the 344 functions
 * that reach the block the furthest is `menu/get_pop_dat_ptr.cpp`'s `lb_room_wpad_step`, at `+0x5364` for
 * sixteen 2-byte entries, so the run past the count sets stays unnamed filler. */
/* One free-hunt monster record of the save block, indexed by monster kind: the bytes and halfwords
 * `em_set_entry_rec_apply` copies into a placement entry.  size: 0x10 */
struct EmSetSaveRec {
    /* +0x0 */ u8 monster_0x0;
    /* +0x1 */ u8 param_0x1[3];
    /* +0x4 */ u8 act_set_0x4;
    /* +0x5 */ u8 unused_0x5;
    /* +0x6 */ u16 act_sub_0x6;
    /* +0x8 */ u16 stat_a_0x8;
    /* +0xA */ u16 stat_b_0xA;
    /* +0xC */ u8 unused_0xC[4];
};

/* The save block's free-hunt run: the records by kind, the two live kinds, the season and a flag.
 * size: 0xD6 */
struct EmSetSave {
    /* +0x00 */ EmSetSaveRec recs_0x00[13];
    /* +0xD0 */ u8 active_0xD0[2];      /* the live kinds, 0 for none */
    /* +0xD2 */ u16 season_0xD2;
    /* +0xD4 */ u16 flag_0xD4;          /* `em_set_userdata_flag_ck` */
};

/* The note trade's voyage record at `lobby_world_block + 0x5270` (`note_timer_*`, `note_trade_*`): the route sent
 * and the points it brings back, the bonus route and its points, the visit's random seed, the voyages left, the
 * reward each route's next 100 points give, the routes' points, and each route's offer seed (stepped 50 times a
 * tick: the retail source's own leftover nesting, which the target's codegen reproduces exactly).
 * size: 0x18 */
typedef struct NoteTimer {
    /* +0x00 */ s8 slot_0x00;
    /* +0x01 */ u8 gain_0x01;
    /* +0x02 */ u8 bonus_slot_0x02;
    /* +0x03 */ u8 bonus_gain_0x03;
    /* +0x04 */ u16 seed_0x04;
    /* +0x06 */ s8 voyage_0x06;
    /* +0x07 */ u8 pad_0x07;
    /* +0x08 */ s8 reward_0x08[4];
    /* +0x0C */ u8 points_0x0C[4];
    /* +0x10 */ u16 seed_0x10[4];
} NoteTimer;

/* One arena quest's record holders in the save block: the two hunter names the best time was set with.
 * size: 0x34 */
struct Q_ArenaRecord {
    /* +0x00 */ char name_a[0x14];
    /* +0x14 */ char name_b[0x20];
};

/* One trade-ship order in the save block (`lobby/lb_equip_page.cpp`): the goods ordered, the bonus item asked for, the
 * voyages left, the voyage count when the hold was last emptied and the order's own random seed.  size: 0x8 */
typedef struct LbShipOrder {
    /* +0x00 */ u16 item_0x00;
    /* +0x02 */ u16 bonus_0x02;
    /* +0x04 */ u8 voyages_0x04;
    /* +0x05 */ u8 voyages_seen_0x05;
    /* +0x06 */ u16 seed_0x06;
} LbShipOrder;

/* The trade ship's save record: the grade of each of the four goods tables (0 locked), the three ships' orders and
 * how many ships sail.  size: 0x1E (the u16 orders align it) */
typedef struct LbShipBlock {
    /* +0x00 */ u8 grade_0x00[4];
    /* +0x04 */ LbShipOrder orders_0x04[3];
    /* +0x1C */ u8 ships_0x1C;
    /* +0x1D */ u8 pad_0x1D;
} LbShipBlock;

/* One saved equipment set of the save block: the equipment-box indices of the weapon, the two bowgun parts and
 * the six armour pieces (0xFFFF for none, `Q_UserData::box_weapon_0x008C`'s layout) and a flag `my_set_store`
 * clears.  size: 0x2A */
struct Q_MySet {
    /* +0x00 */ u16 weapon_0x00;
    /* +0x02 */ u16 parts_0x02[2];
    /* +0x06 */ u16 armour_0x06[6];
    /* +0x12 */ u8 flag_0x12;
    /* +0x13 */ u8 unused_0x13[0x2A - 0x13];
};

/* One saved bowgun set: the weapon's and the two parts' equipment-box indices and a flag.  size: 0x1E */
struct Q_GunSet {
    /* +0x00 */ u16 weapon_0x00;
    /* +0x02 */ u16 parts_0x02[2];
    /* +0x06 */ u8 flag_0x06;
    /* +0x07 */ u8 unused_0x07[0x1E - 0x07];
};

/* The ids of an item-menu row record after its kind word; one nested record, so a row copy moves it as words.
 * size: 0xC */
struct Q_ItemRowIds {
    /* +0x00 */ u16 equip_kind_0x00;
    /* +0x02 */ u16 equip_id_0x02;
    /* +0x04 */ u16 item_id_0x04;
    /* +0x06 */ u16 id_0x06;
    /* +0x08 */ u16 value_0x08;
    /* +0x0A */ u8 unused_0x0A[0xC - 0xA];
};

/* One row record of the save block's item-menu log, as the save side reads it (the menu reads the same 16 bytes
 * through `menu/menu_item_page.h`'s `MenuRowData`): the row kind (0 for an empty row) and the ids the kinds use -
 * 3/4 an equipment id at +0x06, 1/2 an item id at +0x08, 6 an id at +0x0A.  size: 0x10 */
struct Q_ItemRow {
    /* +0x00 */ u32 kind_0x00;
    /* +0x04 */ Q_ItemRowIds ids_0x04;
};

/* The text fields of a saved friend, each its own type so a row copy goes field by field (as the retail copy does). */
struct Q_FriendName {
    /* +0x00 */ char text_0x00[0x14];
};  /* size: 0x14 */
struct Q_FriendId {
    /* +0x00 */ char text_0x00[0xB];
};  /* size: 0xB */
struct Q_FriendProfile {
    /* +0x00 */ u8 data_0x00[0x15];
};  /* size: 0x15 */

/* One saved friend: the name, the id text the lobby's friend rows are matched by, and profile bytes.  size: 0x34 */
struct Q_FriendRow {
    /* +0x00 */ Q_FriendName name_0x00;
    /* +0x14 */ Q_FriendId id_0x14;
    /* +0x1F */ Q_FriendProfile profile_0x1F;
};

/* The saved friend list: the count and up to 50 rows.  size: 0xA2C */
struct Q_FriendBook {
    /* +0x000 */ s32 count_0x000;
    /* +0x004 */ Q_FriendRow rows_0x004[50];
};

/* One arena quest's saved row (the lobby keeps the first 0x1F bytes of each).  size: 0x25 */
struct Q_ArenaRow {
    /* +0x00 */ u8 data_0x00[0x1F];
    /* +0x1F */ u8 unused_0x1F[0x25 - 0x1F];
};

struct Q_UserData {
    /* +0x0000 */ u8 hunter_sex_0x0000;     /* the character make's model (0 or 1) */
    /* +0x0001 */ u8 hunter_face_0x0001;
    /* +0x0002 */ u8 hunter_hair_0x0002;
    /* +0x0003 */ char hunter_name_0x0003[0x11];
    /* +0x0014 */ u32 hair_color_0x0014;     /* the hair colour as an RGBA word */
    /* +0x0018 */ s32 zenny_0x18;  /* the player's money (`score_add_clamped` credits it) */
    /* +0x001C */ u32 profile_0x001C;    /* a word the network profile exports carry beside the hunter rank */
    /* +0x0020 */ _EQUIP weapon_0x0020;     /* the worn weapon */
    /* +0x002C */ _EQUIP parts_0x002C[2];   /* the worn bowgun parts (kinds 12 and 13) */
    /* +0x0044 */ _EQUIP armour_0x0044[6];  /* the worn armour, kinds 1..6 */
    /* +0x008C */ u16 box_weapon_0x008C;    /* each worn record's index in `equip_box_0x0E00`, 0xFFFF for none */
    /* +0x008E */ u16 box_parts_0x008E[2];
    /* +0x0092 */ u16 box_armour_0x0092[6];
    /* +0x009E */ u8 hunter_equip_0x009E;   /* the character make's demo equipment set */
    /* +0x009F */ u8 hunter_voice_0x009F;
    /* +0x00A0 */ IdValue pouch_a_0x00A0[0x18];  /* the blademaster item pouch (`userdata_pouch_get` kind 0) */
    /* +0x0100 */ IdValue pouch_b_0x0100[0x20];  /* the gunner item pouch (kind 1); its last 8 are the ammo page */
    /* +0x0180 */ IdValue box_0x180[0x18];  /* the item box's first page */
    /* +0x01E0 */ u8 pad_0x01E0[0x490 - 0x1E0];
    /* +0x0490 */ Q_CountSet set_c;
    /* +0x04E2 */ Q_CountSet set_d;
    /* +0x0534 */ u8 pad_0x0534[0xE00 - 0x534];
    /* +0x0E00 */ _EQUIP equip_box_0x0E00[800];   /* the equipment box `userdata_equip_box_add_new` fills */
    /* +0x3380 */ Q_MySet my_set_0x3380[20];      /* the saved equipment sets (`my_set_*`) */
    /* +0x36C8 */ Q_GunSet gun_set_0x36C8[20];    /* the saved bowgun sets (`gun_set_*`) */
    /* +0x3920 */ u16 seed_0x3920[0x20];   /* the random seeds; the first four are `system_w`'s `ran_suu` ring */
    /* +0x3960 */ u8 flags_0x3960[0x40];   /* a bit set the new game seeds from `userdata_default_flag_bits` */
    /* +0x39A0 */ u8 face_type_0x39A0;
    /* +0x39A1 */ u8 face_eye_0x39A1;
    /* +0x39A2 */ u16 slots_0x39A2[8];      /* eight ids a new game sets to 0xFFFF (none) */
    /* +0x39B2 */ u8 slot_bytes_0x39B2[8];  /* cleared beside them */
    /* +0x39BA */ u8 appearance_0x39BA;    /* an appearance byte the VS user block carries beside the face and makeup */
    /* +0x39BB */ u8 pad_0x39BB;
    /* +0x39BC */ u32 inner_color_0x39BC;    /* the inner-wear colour as an RGBA word */
    /* +0x39C0 */ Q_CountSet set_a;
    /* +0x3A12 */ u8 pad_0x3A12[0x3AC0 - 0x3A12];
    /* +0x3AC0 */ Q_CountSet set_b;
    /* +0x3B12 */ u8 pad_0x3B12[0x3BC0 - 0x3B12];
    /* +0x3BC0 */ Q_SizeRecord sizes_0x3BC0[0x29];  /* the best monster sizes, by monster index */
    /* +0x3C64 */ u8 pad_0x3C64[0x3DE0 - 0x3C64];
    /* +0x3DE0 */ s32 hunter_points_0x3DE0;  /* the hunter points total */
    /* +0x3DE4 */ u16 hunter_rank_0x3DE4;    /* the hunter rank */
    /* +0x3DE6 */ u8 makeup_0x3DE6;
    /* +0x3DE7 */ u8 makeup_color_0x3DE7;
    /* +0x3DE8 */ u8 pad_0x3DE8[0x3E00 - 0x3DE8];
    /* +0x3E00 */ u8 item_list_sel_0x3E00;  /* the item list's saved row, restored when the offline lobby starts */
    /* +0x3E01 */ u8 state_0x3E01;          /* three bytes a new game clears */
    /* +0x3E02 */ u8 state_0x3E02;
    /* +0x3E03 */ u8 state_0x3E03;
    /* +0x3E04 */ u8 pad_0x3E04[0x3F04 - 0x3E04];
    /* +0x3F04 */ s32 points_0x3F04;          /* the resource points (`userdata_zenny_add` credits them) */
    /* +0x3F08 */ u8 pad_0x3F08[0x3F0A - 0x3F08];
    /* +0x3F0A */ u8 profile_0x3F0A;         /* the community profile's +0x92 byte */
    /* +0x3F0B */ u8 net_rank_0x3F0B;        /* the community profile's rank byte (+0xF2) */
    /* +0x3F0C */ u8 net_level_0x3F0C;       /* its level byte (+0xF3) */
    /* +0x3F0D */ u8 opening_seen_0x3F0D;    /* set once the opening movie has played (`userdata_opening_seen_set`) */
    /* +0x3F0E */ u8 pad_0x3F0E[0x3F28 - 0x3F0E];
    /* +0x3F28 */ Q_QuestStat quest_stat;  /* the stat `quest_init` copies into the work block's own */
    /* +0x3F38 */ u8 record_0x3F38[0x24];    /* a record a new game clears */
    /* +0x3F5C */ u8 pad_0x3F5C[0x3F81 - 0x3F5C];
    /* +0x3F81 */ u8 name_by_kind_0x3F81[0x17];   /* the name index by NPC kind; the three kitchen Felynes (kinds 0x14..0x16) use it */
    /* +0x3F98 */ EmSetSave em_set_0x3F98;   /* the free hunt's monster records (`em_set_work_init`) */
    /* +0x406E */ u8 pad_0x406E[0x4078 - 0x406E];
    /* +0x4078 */ Q_ItemRow item_rows_0x4078[8];  /* the item menu's eight row records (`userdata_item_rows_get`) */
    /* +0x40F8 */ u8 pad_0x40F8[0x40FC - 0x40F8];
    /* +0x40FC */ u8 profile_0x40FC[5];      /* the community profile's +0x7C bytes */
    /* +0x4101 */ u8 pad_0x4101[0x4114 - 0x4101];
    /* +0x4114 */ Q_ArenaRow arena_rows_0x4114[12];  /* one row per arena quest (`userdata_arena_rows_export`) */
    /* +0x42D0 */ Q_ArenaRecord arena_0x42D0[12];  /* the arena quests' record holders, by arena quest */
    /* +0x4540 */ u8 pad_0x4540[0x4654 - 0x4540];
    /* +0x4654 */ LbShipBlock ship_0x4654;   /* the trade ship (`lobby/lb_equip_page.cpp`) */
    /* +0x4672 */ u8 pad_0x4672[0x47DA - 0x4672];
    /* +0x47DA */ u16 progress_flags_0x47DA[0x30];  /* the progress flags, 16 per halfword (`userdata_progress_flag_*`; the
                                                    * extent runs to the next named field) */
    /* +0x483A */ u8 pig_name_0x483A;   /* the Poogie's name index (`name_menu_step`) */
    /* +0x483B */ u8 pig_dress_0x483B;  /* the Poogie's costume (`pig_menu_step`) */
    /* +0x483C */ char profile_0x483C[0x11];   /* the community profile's +0x81 bytes; a new game fills them with 0xFF */
    /* +0x484D */ u8 profile_0x484D;         /* the community profile's +0x93 byte */
    /* +0x484E */ u16 kitchen_seed_0x484E;    /* the kitchen's roll seed, re-drawn after every meal */
    /* +0x4850 */ u8 record_0x4850[0x10];    /* four records a new game clears */
    /* +0x4860 */ u8 record_0x4860[0x78];
    /* +0x48D8 */ u8 record_0x48D8[0x100];
    /* +0x49D8 */ u8 record_0x49D8[0x100];
    /* +0x4AD8 */ u32 item_seen_0x4AD8[30];         /* one bit per item id (`userdata_item_seen_set` takes ids 0..746) */
    /* +0x4B50 */ u8 equip_flags_0x4B50[1500];      /* per equipment item: bit flags (bit 2 the "new" mark), indexed by
                                                    * the kind's base plus the item id */
    /* +0x512C */ u32 event_flags_0x512C[0x10];     /* one bit per event in the event-id table (`userdata_flag_ck`) */
    /* +0x516C */ union {   /* one run, two views (rule 5) */
        /* +0x516C */ u8 kitchen_pairs_0x516C[0xF0];  /* the ingredient pairs tried offline, one bit per pair */
        struct {
            /* +0x516C */ u8 kitchen_bits_0x516C[0x30];
            /* +0x519C */ u32 timer_0x519C;   /* a new game sets 60 */
            /* +0x51A0 */ u16 count_0x51A0;
            /* +0x51A2 */ u16 count_0x51A2;
            /* +0x51A4 */ u8 flag_0x51A4;
            /* +0x51A5 */ u8 flag_0x51A5;     /* a new game sets 1 */
            /* +0x51A6 */ u8 record_0x51A6[0xE];
            /* +0x51B4 */ u8 pad_0x51B4[0x525C - 0x51B4];
        };
    };
    /* +0x525C */ u8 kitchen_pairs_0x525C[0x14];  /* the pairs tried online (approximate: to the note timer) */
    /* +0x5270 */ NoteTimer note_timer_0x5270;   /* the note trade's voyage record (`note_timer_*`, `note_trade_*`) */
    /* +0x5288 */ u32 note_rewards_0x5288;   /* one bit per route reward won (route * 6 + reward) */
    /* +0x528C */ u8 comment_0x528C[0x56];   /* the community profile's comment record (+0x9C) */
    /* +0x52E2 */ u16 event_bits_0x52E2;  /* the event flags the result screen reports as new */
    /* +0x52E4 */ u32 vs_slot_a_0x52E4[10];  /* the VS user block's `slot_a_0x6C`, copied in before a box save */
    /* +0x530C */ u32 vs_slot_b_0x530C[10];  /* its `slot_b_0x94` */
    /* +0x5334 */ u32 arena_best_0x5334[12];  /* the arena quests' best times in frames, 0 when unset */
    /* +0x5364 */ union {   /* one run, two views (rule 5) */
        /* +0x5364 */ u32 vs_items_0x5364[0x10];  /* the VS user block's 16 item slots (`item_0x2C`) */
        /* +0x5364 */ IdValue vs_item_pairs_0x5364[0x10];  /* the same slots as item and count halves */
    };
    /* +0x53A4 */ s32 vs_point_0x53A4;       /* its `point_0x18` credit */
    /* +0x53A8 */ u32 seed_0x53A8;           /* the save slot in the top byte and a random value */
    /* +0x53AC */ Q_FriendBook friends_0x53AC;   /* the saved friend list (`lobby_friend_list_sort` keeps it in step) */
    /* +0x5DD8 */ u8 pad_0x5DD8[0x6000 - 0x5DD8];
};  /* size: 0x6000 */

struct QuestEntrySlot;
/* What a large monster's spawn hands back: the area record `em_large_spawn` files the monster under (its +0x30 is
 * the linked enemy work); the layout is `enemy/ENEMY_MINI_WORK.h`'s. */
typedef struct _ENEMY_MINI_WORK QuestBossSpawn;
/* One 0x10-byte spawn record of the move work: the spawn order, the slot's count and monster, the slot it
 * came from and the large-monster record (NULL for a small one). size: 0x10 */
typedef struct QuestSpawnRec {
    /* +0x0 */ s32 order_0x0;
    /* +0x4 */ s16 count_0x4;
    /* +0x6 */ u16 monster_0x6;
    /* +0x8 */ struct QuestEntrySlot* slot_0x8;
    /* +0xC */ QuestBossSpawn* boss_0xC;
} QuestSpawnRec;

/* The per-slot "move work" `get_move_work_adrs` indexes; only the fields this unit names are here.
 * MEASURED size 0x22E8 (was 0x22E0 approximate): the record is the stride its own allocator clears -
 * `ef/system_core.cpp`'s `move_work_kind_alloc` sizes slot 0's block as `max * 0x22E8` (`mulli r30,r3,8936` at
 * 0x800CF9D4) and memsets exactly that (0x800CFA68), and no other site in the DOL indexes a move work by
 * a different constant (`grep 8936` = 1 site).  The literal and the reach disagree by 4 bytes, which is
 * the interesting case: the furthest access anything makes is +0x22E3 (`lb_area_change_flag`'s
 * `stb r0,8931(r3)`, the lobby band's own `flag_0x22E3`), so the inferred reach is 0x22E4 and the last 4
 * bytes are cleared but never read.  The literal decides - it is what the allocator reserved and what
 * `max` multiplies - so the tail stays filler. */
struct Q_MoveWork {
    /* +0x0000 */ u8 demo_state_0x0000;   /* the gallery demo task's step (0 start, 1 load, 2 run, 3 fade out) */
    /* +0x0001 */ u8 demo_sub_0x0001;     /* the step's sub-state */
    /* +0x0002 */ u8 demo_kind_0x0002;    /* the load step's own sub-step */
    /* +0x0003 */ u8 demo_scene_0x0003;   /* the demo's scene state (2 once it plays) */
    /* +0x0004 */ s16 demo_timer_0x0004;  /* the fade-out countdown (90 frames) */
    /* +0x0006 */ u8 pad_0x0006[0x8 - 0x6];
    /* +0x0008 */ s16 demo_wait_0x0008;   /* the frames the demo's end waits (20) before it leaves */
    /* +0x000A */ s16 demo_skip_0x000A;   /* set when a press skips the demo while the fade still runs */
    /* +0x000C */ u8 pad_0x000C[0xDC - 0xC];
    /* +0x00DC */ Q_ItemWork* item_work;   /* the item work `move_work_item_work_get` returns */
    /* +0x00E0 */ s32 area_slots_0xE0[2];     /* the stage area slot (`stage_area_slot_get`) per index */
    /* +0x00E8 */ u8 area_slot_index_0xE8;
    /* +0x00E9 */ u8 phase_0xE9;           /* the quest phase byte `quest_phase_get` returns */
    /* +0x00EA */ u8 sub_0xEA;             /* the phase's sub index `quest_area_spawn_apply` takes */
    /* +0x00EB */ u8 pad_0x00EB[0xED - 0xEB];
    /* +0x00ED */ u8 map_0xED;               /* the map the stage is handed at the quest entry */
    /* +0x00EE */ u8 area_0xEE;              /* the area the quest entered in */
    /* +0x00EF */ u8 npc_0xEF;               /* non-zero sets the NPC work up at the field setup */
    /* +0x00F0 */ u8 pad_0x00F0[0xFA - 0xF0];
    /* +0x00FA */ u8 sub_0xFA;              /* the sub-state `quest_move_sub_state_ck` tests */
    /* +0x00FB */ u8 field_0xFB;           /* the slot's result request: 6 fails, 4 clears */
    /* +0x00FC */ u8 kind_0xFC;            /* the entry kind (4 = arena entry) */
    /* +0x00FD */ u8 field_0xFD;           /* set to 4 when the quest clears */
    /* +0x00FE */ u8 pad_0x00FE[0x10C - 0xFE];
    /* +0x010C */ u16 item_id_0x10C;         /* the item `quest_item_work_merge` records */
    /* +0x010E */ s16 item_value_0x10E;      /* its handed-over value */
    /* +0x0110 */ u8 item_flag_0x110;        /* set while that record is live */
    /* +0x0111 */ u8 pad_0x0111;
    /* +0x0112 */ u8 local_0x112;          /* non-zero skips the quest scene's sound frame */
    /* +0x0113 */ u8 state_0x113;           /* 1 while the slot is in its entry state */
    /* +0x0114 */ s32 wait_0x114;            /* the field setup stores 60 */
    /* +0x0118 */ u8 intro_state_0x118;      /* `quest_intro_step`'s state: 0 idle, 1 counting, 2 done */
    /* +0x0119 */ u8 intro_timer_0x119;      /* its 60-frame countdown */
    /* +0x011A */ u8 pad_0x011A[0x120 - 0x11A];
    /* +0x0120 */ u32 quest_id_0x120;         /* the quest id the lobby picked */
    /* +0x0124 */ u8 pad_0x0124[0x128 - 0x124];
    /* +0x0128 */ nw4r::math::VEC3 entry_pos_0x128;  /* the area entry's position and facing */
    /* +0x0134 */ u16 entry_angle_0x134;
    /* +0x0136 */ u8 pad_0x0136[0x144 - 0x136];
    /* +0x0144 */ u32 area_0x144;            /* the area the hunt spawn table is indexed by */
    /* +0x0148 */ u32 unlock_bits_0x148[2];  /* the unlock flags the quest raised */
    /* +0x0150 */ u8* result_buffer_0x150;   /* the 0x4800-byte buffer the quest entry allocates */
    /* +0x0154 */ QuestSpawnRec area_recs_0x154[4][0x80];  /* the spawn records of the four area lists */
    /* +0x2154 */ u32 area_counts_0x2154[4];  /* the records each list holds (each list continues the previous key run) */
    /* +0x2164 */ u16 kinds_0x2164[6];        /* the monster kinds whose resources are resident */
    /* +0x2170 */ u16 kinds_prev_0x2170[6];   /* the same before `quest_area_spawn_apply` reworks them */
    /* +0x217C */ u8 pad_0x217C[0x2194 - 0x217C];
    /* +0x2194 */ s32 res_a_0x2194[4][6];     /* per area list and kind slot: a resource handle, -1 when free */
    /* +0x21F4 */ s32 res_b_0x21F4[4][6];
    /* +0x2254 */ u8 pad_0x2254[0x2258 - 0x2254];
    /* +0x2258 */ QuestSpawnRec* main_0x2258;  /* the record of the area's main monster (kind byte 0) */
    /* +0x225C */ s32 spawn_order_0x225C[6]; /* the spawn order each monster slot took */
    /* +0x2274 */ QuestSpawnRec spawn_0x2274[6];  /* what each monster slot spawned */
    /* +0x22D4 */ u8 state_0x22D4;          /* the state byte `quest_move_state_valid_ck`/`_get` read */
    /* +0x22D5 */ u8 bgm_0x22D5;            /* the two stage BGM bytes the quest start hands the sound side */
    /* +0x22D6 */ u8 bgm_0x22D6;
    /* +0x22D7 */ u8 pad_0x22D7;
    /* +0x22D8 */ u8 rank_sel_0x22D8;       /* the rank byte the quest uses (`LbParamWork::rank_sel_0x09`) */
    /* +0x22D9 */ u8 sub_flag_0x22D9;      /* set to 1 by `quest_move_sub_state_4_set` when its flag argument is 1 */
    /* +0x22DA */ u8 net_session_0x22DA; /* 1 while the scene runs as a network session (`_PL_ROOT::field_0x22DA`) */
    /* +0x22DB */ u8 em_level_0x22DB;       /* the enemy level the quest start set */
    /* +0x22DC */ u8 flag_0x22DC;          /* `LbParamWork::hunt_option_0x0A` at the free-hunt start */
    /* +0x22DD */ u8 pad_0x22DD[0x22E2 - 0x22DD];
    /* +0x22E2 */ u8 player_count_0x22E2;  /* the players the quest ran with */
    /* +0x22E3 */ u8 pad_0x22E3;          /* the lobby's own view names it (`flag_0x22E3`) */
    /* +0x22E4 */ u8 demo_play_0x22E4;     /* set while a gallery demo plays (`demo_play_ck`) */
    /* +0x22E5 */ u8 pad_0x22E5[0x22E8 - 0x22E5];
};  /* size: 0x22E8 */

/* One 3-byte entry of the reward-group table `quest_part_reward_roll` indexes by a group count (clamped to the
 * last entry) and reads `picks`/`flag` from: the band's own roll table at `.data` 0x805F7AC0. */
struct Q_RewardGroup {
    /* +0x0 */ u8 index;   /* the entry's own number, 0..5 */
    /* +0x1 */ u8 picks;   /* how many roll slots the group fills */
    /* +0x2 */ u8 flag;    /* the pair kind the rolls are stored with */
};  /* size: 0x3 */

/* The 8-byte slot pair `quest_pair_copy` moves and the 0x20-byte key block `quest_element_copy`
 * moves; both are the target's own byte-by-byte copies. */
struct Q_PairBlock {
    /* +0x00 */ u8 byte_0x00;
    /* +0x01 */ u8 byte_0x01;
    /* +0x02 */ u8 byte_0x02;
    /* +0x03 */ u8 byte_0x03;
    /* +0x04 */ u8 byte_0x04;
    /* +0x05 */ u8 byte_0x05;
    /* +0x06 */ u8 byte_0x06;
    /* +0x07 */ u8 byte_0x07;
};  /* size: 0x8 */

struct Q_ElementBlock {
    /* +0x00 */ u8 byte_0x00;
    /* +0x01 */ u8 byte_0x01;
    /* +0x02 */ u8 byte_0x02;
    /* +0x03 */ u8 byte_0x03;
    /* +0x04 */ u8 byte_0x04;
    /* +0x05 */ u8 byte_0x05;
    /* +0x06 */ u8 byte_0x06;
    /* +0x07 */ u8 byte_0x07;
    /* +0x08 */ u32 word_0x08;
    /* +0x0C */ u32 word_0x0C;
    /* +0x10 */ u32 word_0x10;
    /* +0x14 */ u32 word_0x14;
    /* +0x18 */ u32 word_0x18;
    /* +0x1C */ u32 word_0x1C;
};  /* size: 0x20 */

/* The arena element record `quest_element_build` fills and the pick's output lands in: the 0x40-byte
 * payload the builder clears, and the sub-flag byte just past it that its caller arms.  Only the two
 * offsets this band touches are named. */
struct Q_ArenaElement {
    /* +0x000 */ u8 pad_0x000[0x3F4];
    /* +0x3F4 */ Q_ItemPair payload_0x3F4[0x10];  /* 0x40 B, the pick's own output region */
    /* +0x434 */ u8 flag_0x434;
};  /* size: 0x435 (approximate: the highest offset this band reads + 1) */

/* ---- the arena/quest-result records (the `Quest*` view) ----
 *
 * The records `src/quest/quest_entry.cpp` and the result-screen units read: `quest_work` is the 0x6AB8-byte
 * block `quest_init` (0x803AD47C) memsets and stores into `quest_work_ptr`.  `QuestWork` and `Q_ItemWork`
 * above (and `lobby/lb_companion_ui.h`'s `LbCompanionWork`) are three views of that one block.
 */
/* One item slot of the result screen's per-player item list. size: 0x4 */
typedef struct QuestItemSlot {
    /* +0x000 */ u16 id;      /* the item id the count belongs to */
    /* +0x002 */ s16 count;
} QuestItemSlot;
/* One 0x6-byte entry of the arena item table at `quest_work.arena_items_0x6A2C`: the item `id`, the
 * `count` the caller matches on, and the `remaining` count `quest_element_item_apply` spends.
 * size: 0x6 */
typedef struct QuestArenaItem {
    /* +0x000 */ u16 id;
    /* +0x002 */ u16 count;
    /* +0x004 */ u16 remaining;
} QuestArenaItem;
/* One 0x8-byte entry of the result record's first per-slot run (+0x314): the slot's `value` byte and the
 * `armed` byte that says it is set.  size: 0x8 */
typedef struct QuestRecordSlotByte {
    /* +0x0 */ u8 value;
    /* +0x1 */ u8 unused_0x1[0x2];
    /* +0x3 */ u8 armed;
    /* +0x4 */ u8 unused_0x4[0x4];
} QuestRecordSlotByte;
/* One 0x8-byte entry of the result record's second per-slot run (+0x330): the slot's state `flags` and
 * its `value` halfword.  size: 0x8 */
typedef struct QuestRecordSlotWord {
    /* +0x0 */ u32 flags;
    /* +0x4 */ u16 value;
    /* +0x6 */ u8 unused_0x6[0x2];
} QuestRecordSlotWord;
/* One 0x60-byte entry of the result record's third run (+0x394); only its leading word is read. size: 0x60 */
typedef struct QuestRecordRow {
    /* +0x00 */ u32 field_0x00;
    /* +0x04 */ u8 unused_0x04[0x5C];
} QuestRecordRow;
/* The record `quest_work.pad_0x03C` points at: one player's quest/arena result row.  Only the
 * offsets this band reads are named.  MEASURED size 0x4B8: `lobby/lb_quest_screen.cpp`'s `quest_record_copy`
 * (0x803A8994) is a plain struct assignment, which MWCC copies member by member - retail copies 0x000..0x4B8 and
 * its member grouping fixes the layout below (no member at +0x30E, one 4-byte array at +0x32C, words at
 * +0x35C..+0x368, halfwords at +0x374..+0x378, a word at +0x380 and a 12-byte array at +0x384).
 * size: 0x4B8 */
typedef struct QuestRecord {
    /* +0x000 */ char field_0x000[0x02C];  /* the leading text run: the record's own name, which
                                             * `quest_result_field_text_get`'s field kinds 0/22 copy */
    /* +0x02C */ u16 field_0x02C;     /* the clear time in frames (compare against 0x2710/0x2328) */
    /* +0x02E */ char field_0x02E[0x05C];  /* the second text run, rendered by field kinds 1/16/17 */
    /* +0x08A */ u8 category_0x08A;   /* the quest category + 1 (`arena_quest_info_build` stores it minus one) */
    /* +0x08B */ u8 field_0x08B;      /* index into string table 5 */
    /* +0x08C */ char field_0x08C[0x029];  /* field kind 2's text run (when the flag test fails) */
    /* +0x0B5 */ char field_0x0B5[0x029];  /* field kind 3's text run */
    /* +0x0DE */ char field_0x0DE[0x05C];  /* field kind 4's text run */
    /* +0x13A */ s16 field_0x13A;     /* formatted through string table 6's format 0 */
    /* +0x13C */ char field_0x13C[0x05C];  /* field kind 5's text run */
    /* +0x198 */ union {
        u8 field_0x198;              /* index into string table 41 */
        u16 condition_0x198;         /* the row of `quest_ex_condition_tbl` (read as a halfword) */
    };
    /* +0x19A */ char field_0x19A[0x02F];  /* field kind 7's text run */
    /* +0x1C9 */ char field_0x1C9[0x143];  /* field kind 8's text run */
    /* +0x30C */ u8 field_0x30C[2];  /* the two per-slot monster ids (bytes 0/1)
                                      * `quest_monster_text_get` renders through string table 33 */
    /* +0x30E */                     /* alignment padding: the record copy skips it */
    /* +0x310 */ u32 flags_0x310;    /* the row's flag word the `quest_flag_*_ck` predicates test */
    /* +0x314 */ union {
        QuestRecordSlotByte slot_bytes_0x314[3];   /* slot 0's byte is the arena quest-info row's flag byte */
        Q_SlotPair slot_pairs_0x314[3];            /* the same three slots as the monster keys they hold */
    };
    /* +0x32C */ union {
        u8 bytes_0x32C[4];              /* the four bytes as the one array the record copy moves */
        struct {
            /* +0x32C */ u8 field_0x32C;
            /* +0x32D */ u8 bonus_rank_0x32D;  /* the rank whose weight (`quest_rank_weight_tbl`) the bonus carries */
            /* +0x32E */ u8 field_0x32E;
            /* +0x32F */ u8 intruder_set_0x32F;  /* the intruder set the enemy side's check (`nora_set_proc`) takes */
        };
    };
    /* +0x330 */ union {
        u32 words_0x330[15];            /* the run as the one block the record copy moves */
        struct {
            /* +0x330 */ QuestRecordSlotWord slot_words_0x330[3];
            /* +0x348 */ s32 field_0x348;
            /* +0x34C */ s32 field_0x34C;
            /* +0x350 */ s32 field_0x350;
            /* +0x354 */ s32 field_0x354;
            /* +0x358 */ s32 field_0x358;     /* `quest_id_set` copies it to the item work's +0x34 */
            /* +0x35C */ s32 unused_0x35C;
            /* +0x360 */ s32 unused_0x360;
            /* +0x364 */ s32 unused_0x364;
            /* +0x368 */ s32 unused_0x368;
        };
    };
    /* +0x36C */ u16 field_0x36C;     /* `quest_slot_progress_get` returns its low byte */
    /* +0x36E */ u8 lobby_kind_0x36E;  /* the lobby quest kind (`lb_quest_work_init`) */
    /* +0x36F */ u8 stage_0x36F;       /* the stage whose dcm archive the quest entry loads */
    /* +0x370 */ u8 unused_0x370[0x002];
    /* +0x372 */ u16 field_0x372;
    /* +0x374 */ u16 unused_0x374;
    /* +0x376 */ u16 unused_0x376;
    /* +0x378 */ u16 unused_0x378;
    /* +0x37A */ u16 field_0x37A;
    /* +0x37C */ union {
        u32 words_0x37C[5];             /* the run as the one block the record copy moves */
        struct {
            /* +0x37C */ u32 area_ofs_0x37C;   /* byte offset of the row's area block from the row */
            /* +0x380 */ u32 em_stat_0x380;    /* the parameter `quest_em_stat_tbl_get` returns for a monster id of 32 or more */
            /* +0x384 */ Q_ArenaItem items_0x384[2];  /* the two arena items (`Q_ResultRow::items_0x384`) */
        };
    };
    /* +0x390 */ u32 em_level_0x390;   /* the enemy level plus one, 0 for the default */
    /* +0x394 */ QuestRecordRow rows_0x394[3];
    /* +0x4B4 */ u32 acdata_ofs_0x4B4;  /* byte offset from the record to its 0xA0-byte-per-player acdata equip records (`dl_acdata_to_ar_eqdata`) */
} QuestRecord; /* size: 0x4B8 */
/* One 0x60-byte entry of the quest work block's element array at `quest_work` +0x94: `flags` gates
 * the entry, `id` is the u16 the callers match on and `value` is the count/target they compare.
 * `key_bytes` is the same +0x04..+0x06 pair as three bytes - `quest_players_state_get` reads the
 * three bytes of entry 6. size: 0x60 */
typedef struct QuestElement {
    /* +0x00 */ u32 flags;
    union {
        struct {
            /* +0x04 */ u16 id;
            union {
                /* +0x06 */ s16 value;
                /* +0x06 */ u16 target_count;   /* the same halfword as the arena passes read it */
            };
        };
        /* +0x04 */ u8 key_bytes[3];
    };
    /* +0x08 */ u8 unused_0x08[0x58];
} QuestElement;
/* One 0x30-byte monster slot of the work block's run at +0x34C, filled by `quest_pair_apply` from a result
 * row's slot pair: the monster id and count, its element block (from the monster's variant table), the index
 * of the loaded element that names it (3 when none) and that element's flags with bit 8 set. size: 0x30 */
typedef struct QuestEntrySlot {
    /* +0x00 */ s32 monster_0x00;
    /* +0x04 */ s32 count_0x04;
    /* +0x08 */ Q_ElementBlock element_0x08;  /* byte 2 is overwritten with the pair's kind */
    /* +0x28 */ s8 element_index_0x28;
    /* +0x29 */ u8 unused_0x29[0x3];
    /* +0x2C */ u32 flags_0x2C;
} QuestEntrySlot;
/* The quest/arena work block (`quest_work`, .bss 0x806C5858, 0x6AB8 B - the size `quest_init`
 * memsets).  `quest_work_ptr` (.sbss 0x80794C40) is the same object's address.  Only the offsets
 * the band reads are named, in ascending order. size: 0x6AB8 */
typedef struct QuestWork {
    /* +0x0000 */ u8 unused_0x0000[0x010];
    /* +0x0010 */ u16 stat_word_0x10;           /* `quest_result_stat_fill` stores it into the result stat's last word */
    /* +0x0012 */ u8 unused_0x0012[0x00A];
    /* +0x001C */ s32 field_0x01C;              /* a clear-time-like pair with +0x020 */
    /* +0x0020 */ s32 field_0x020;
    /* +0x0024 */ s32 field_0x024;
    /* +0x0028 */ u8 unused_0x0028[0x014];
    /* +0x003C */ QuestRecord* record_0x03C;    /* the current result row, 0 when there is none */
    /* +0x0040 */ u8 unused_0x0040[0x018];
    /* +0x0058 */ s8 supply_step_0x58;          /* the next step of the supply drop schedule */
    /* +0x0059 */ s8 time_rank_0x59;            /* the schedule's row (the time limit in 9000-frame steps) */
    /* +0x005A */ u8 unused_0x005A[0x031];
    /* +0x008B */ s8 supply_kind_0x8B;          /* the supply drop kind: 0 none, 1 timed, 2 late, 3 none */
    /* +0x008C */ u8 unused_0x008C[0x002];
    /* +0x008E */ s8 supply_limit_0x8E;         /* drops allowed */
    /* +0x008F */ s8 supply_count_0x8F;         /* drops delivered */
    /* +0x0090 */ s8 field_0x090;               /* the two bytes `sprintf` formats as the score */
    /* +0x0091 */ s8 field_0x091;
    /* +0x0092 */ u8 my_faint_count_0x92;      /* faints of the local player */
    /* +0x0093 */ u8 grade_0x93;               /* the quest grade (`quest_grade_set`) */
    /* +0x0094 */ QuestElement elements_0x0094[3];
    /* +0x01B4 */ QuestElement arena_elements_0x01B4[3];   /* the same 0x60-stride array's entries 3..5
                                                          * (entry 6's +0x04..+0x06 is +0x2D4 below) */
    /* +0x02D4 */ u8 player_state_0x2D4[3];     /* entry 6's three key bytes */
    /* +0x02D7 */ u8 unused_0x02D7;
    /* +0x02D8 */ s32 counters_0x2D8[3];       /* cleared at the quest start */
    /* +0x02E4 */ s32 reward_head_0x2E4;       /* the first word of the 0x24-byte reward run the start copies */
    /* +0x02E8 */ s32 field_0x2E8;              /* clamped to 0 before it is formatted */
    /* +0x02EC */ u8 unused_0x02EC[0x008];
    /* +0x02F4 */ s32 penalty_0x2F4;           /* the reward one faint costs */
    /* +0x02F8 */ u8 unused_0x02F8[0x010];
    /* +0x0308 */ s8 spawn_count_0x308;        /* the monsters spawned so far */
    /* +0x0309 */ u8 slot_ids_0x309[3];        /* `quest_init` sets all three to 0xFF (none) */
    /* +0x030C */ u8 unused_0x030C;
    /* +0x030D */ u8 bonus_0x30D;               /* the bonus byte `quest_bonus_pick` draws */
    /* +0x030E */ u8 unused_0x030E[0x00B];
    /* +0x0319 */ Q_SlotPair key_rows_0x0319[6];  /* the monster keys `quest_pair_apply` copies in */
    /* +0x0349 */ u8 unused_0x0349[0x003];
    /* +0x034C */ QuestEntrySlot slots_0x34C[6];  /* the monster slots `quest_pair_apply` fills, cleared by `quest_init` */
    /* +0x046C */ u16 spawn_key_0x46C[6];       /* the spawn order of each monster slot, 0xFFFF when empty */
    /* +0x0478 */ u8 spawn_args_0x478[4][6];   /* each slot's four spawn argument bytes */
    /* +0x0490 */ u8 unused_0x0490[0x028];
    /* +0x04B8 */ u16 stat_gate_0x4B8;          /* non-zero clears the result stat instead of filling it */
    /* +0x04BA */ u8 unused_0x04BA[0x028];
    /* +0x04E2 */ u16 capture_counts_0x4E2[41];  /* per monster key, the captures `quest_capture_reward_roll` pays */
    /* +0x0534 */ u8 result_block_0x534[0x0A4];  /* the run the result fill copies into the result's +0xA4 block */
    /* +0x05D8 */ u16 field_0x5D8;              /* the run's point score */
    /* +0x05DA */ u8 unused_0x05DA[0x007];
    /* +0x05E1 */ s8 supply_cursor_0x5E1;      /* the supply box cell the cockpit's cursor is on (`hud/cockpit_quest.cpp`) */
    /* +0x05E2 */ Q_ItemPair supply_0x5E2[0x28];  /* the supply box, 5 rows of 8 pairs; each drop adds a row */
    /* +0x0682 */ u8 unused_0x0682[0x002];
    /* +0x0684 */ u32 supply_taken_0x684[2];   /* one bit per supply box cell already taken */
    /* +0x068C */ s8 take_row_0x68C;          /* the cockpit's take-item menu row (`hud/cockpit_quest.cpp`) */
    /* +0x068D */ s8 take_confirm_0x68D;      /* the take-item confirmation's yes/no cursor */
    /* +0x068E */ s8 take_count_0x68E;        /* the count the take-item page shows */
    /* +0x068F */ u8 unused_0x068F[0x007];
    /* +0x0696 */ u16 take_flags_0x696;       /* the take-item page counter's flags */
    /* +0x0698 */ Q_UserData userdata_0x698;    /* the save block mirror `quest_init` copies in */
    /* +0x6698 */ u16* slot_values_0x6698[8];   /* the eight u16 stacks `quest_slot_items_get` copies */
    /* +0x66B8 */ s32 slot_counts_0x66B8[8];
    /* +0x66D8 */ u8 unused_0x66D8[0x080];
    /* +0x6758 */ s32 field_0x6758;             /* quest_init stores 0x19 here */
    /* +0x675C */ QuestEntrySlot* monsters_0x675C;  /* the quest's own monster list, NULL for the area's */
    /* +0x6760 */ Q_SlotPair release_0x6760;    /* the monster the hand-off releases (the area spawn's fourth) */
    /* +0x6768 */ u8 unused_0x6768[0x09B];
    /* +0x6803 */ union {
        u8 part_counts_0x6803[41][8];      /* per monster key, the parts broken of each of its eight kinds */
        u8 part_count_run_0x6803[41 * 8];  /* the same table read as one run (`quest_arena_need_get`) */
    };
    /* +0x694B */ u8 unused_0x694B;
    /* +0x694C */ u8 key_bits_0x694C[0x029];    /* per-id bit masks `quest_arena_key_clear` tests against `1 << value` */
    /* +0x6975 */ u8 field_0x6975;             /* the screen's active flag */
    /* +0x6976 */ u8 intruder_done_0x6976;      /* set once an intruder replaced a key monster */
    /* +0x6977 */ u8 intruder_index_0x6977;     /* the intruder key row in use, from row 3 on */
    /* +0x6978 */ u8 field_0x6978;             /* the screen phase the dispatchers switch on */
    /* +0x6979 */ u8 unused_0x6979[0x003];
    /* +0x697C */ s32 field_0x697C;
    /* +0x6980 */ u8 slot_kills_0x6980[3];    /* kills of the move work's three tracked monster slots outside the elements */
    /* +0x6983 */ u8 unused_0x6983[0x021];
    /* +0x69A4 */ u8 sync_count_0x69A4;         /* the players the lobby-synchronised intruder heard from */
    /* +0x69A5 */ u8 unused_0x69A5[0x085];
    /* +0x6A2A */ s8 count_0x6A2A;             /* entries in the arena item table below */
    /* +0x6A2B */ u8 unused_0x6A2B;
    /* +0x6A2C */ QuestArenaItem arena_items_0x6A2C[2];
    /* +0x6A38 */ s8 time_class_0x6A38;       /* the time limit's class: -1, 0, 1 or 2 by `quest_time_class_tbl` */
    /* +0x6A39 */ u8 unused_0x6A39;
    /* +0x6A3A */ u8 entry_send_0x6A3A[7];      /* the quest entry-send header block */
    /* +0x6A41 */ u8 unused_0x6A41[0x007];
    /* +0x6A48 */ f64 timer_0x6A48;             /* `quest_init` stores 0.0 */
    /* +0x6A50 */ f64 timer_0x6A50;             /* `quest_init` stores 0.0 */
    /* +0x6A58 */ f64 timer_0x6A58;             /* `quest_init` stores 29970.0 */
    /* +0x6A60 */ f64 time_left_0x6A60;         /* the real-time limit the clock counts down */
    /* +0x6A68 */ u8 unused_0x6A68[0x002];
    /* +0x6A6A */ QuestItemSlot player_items_0x6A6A[4][3];
    /* +0x6A9A */ u8 unused_0x6A9A[0x00A];
    /* +0x6AA4 */ Q_QuestStat stat_0x6AA4;      /* the quest stat `quest_init` copies from the save block */
    /* +0x6AB4 */ u8 bonus_weight_0x6AB4;     /* the bonus weight the quest start draws */
    /* +0x6AB5 */ u8 unused_0x6AB5[0x003];
} QuestWork;
/* `quest_work`, `quest_work_ptr`, `quest_text_buffer`, the band's data tables and the three `quest_list_*`
 * globals are declared in `quest/quest_entry.h`, their owner's header. */

#endif /* MHTRI_QUEST_QUEST_TYPES_H */
