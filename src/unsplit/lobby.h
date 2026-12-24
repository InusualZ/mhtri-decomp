/* Not-yet-reconstructed `lobby`-band symbols (the bracketing registered units both name `lobby`).
 *
 * The declarations the lobby menu-layer unit (`src/lobby/fn_801E7530.cpp`) needs live here, not in its
 * own source: docs/plan.md 6.5 rule 2 says an extern belongs with the unit that owns the symbol, or in
 * `unsplit/<module>.h` when no unit owns it.  Every address below is unclaimed in splits.txt and
 * its bracketing registered bands name `lobby`.
 *
 * The `fn_XXXXXXXX` names and `lbl_*` objects keep the map's own spelling.  The C-linkage functions are
 * inside `extern "C"` so the C++ consumer links them by their map names; the C++-linkage callees
 * (`LbStr`, `draw_sprite_*`, `get_lsp_data`, ...) are declared outside it, with the real signatures that
 * make the front-end emit the map's mangling (rule 9).
 */
#ifndef MHTRI_UNSPLIT_LOBBY_H
#define MHTRI_UNSPLIT_LOBBY_H

#include "types.h"
#include "lobby/lb_npc.h"
#include "lobby/lb_list.h"   /* LbList, the menu screen's choice list record (rule 1) */

/* Owner headers (rule 2).  The menu range's list/cursor entry points and the camera range's
 * `camera_talk_lock_set` group were declared in this band header before their ranges were registered; both
 * owners are registered now (`menu/menu_message.cpp`, `camera/camera_main.cpp`), so their declarations
 * live in these headers and this one re-exports them for the units that already include it.  The
 * `ef/eft052.cpp` entry points this header used to declare (`eft052_page_count_add`,
 * `eft052_hold_row_get`, `eft052_hold_entry_set`) made the same move into `ef/eft052.h`. */
#include "camera/camera.h"
#include "ef/eft052.h"
#include "menu/menu_message.h"
#include "lobby/fn_801E7530.h"

/* The 2D integer vector the lobby/HUD helpers exchange (`_mh_ivec2_` in the map's mangling).
 * size: 0x4 */
typedef struct _mh_ivec2_ {
    /* +0x00 */ s16 x;
    /* +0x02 */ s16 y;
} _mh_ivec2_;

/* The sprite-data record the `draw_sprite` family takes by reference; only ever passed through, so the
 * incomplete type is enough here. */
struct _SPR_DATA_;

/* One 6-byte row of the lobby selection tables (`lb_trade_price_rows`, `lb_trade_flag_rows`, `lb_trade_pair_rows`): a
 * u16 id, a u16 payload and a u16 gate flag. */
typedef struct LbTableRow {
    /* +0x00 */ u16 id_0x00;
    /* +0x02 */ u16 value_0x02;
    /* +0x04 */ u16 flag_0x04;
} LbTableRow; /* size: 0x6 */

/* One entry of the menu screen's 6-row selection block at `LbMenuWork::entries_0xD0`. */
typedef struct LbMenuEntry {
    /* +0x00 */ u8 kind_0x00;
    /* +0x01 */ u8 icon_kind_0x01;
    /* +0x02 */ u16 id_0x02;
    /* +0x04 */ s32 value_0x04;
} LbMenuEntry; /* size: 0x8 */

/* The lobby menu screen work object, reached through `lobby_w.menu_0xAC`. */
typedef struct LbMenuWork {
    /* +0x00 */ u8 state_0x00;
    /* +0x01 */ u8 mode_0x01;
    /* +0x02 */ u8 unused_0x02[2];
    /* +0x04 */ u8 active_0x04;
    /* +0x05 */ u8 open_0x05;
    /* +0x06 */ u8 timer_0x06;
    /* +0x07 */ u8 unused_0x07;
    /* +0x08 */ s16 selected_0x08;
    /* +0x0A */ u8 unused_0x0A[2];
    /* +0x0C */ s16 list_mode_0x0C;
    /* +0x0E */ s16 stage_0x0E;
    /* +0x10 */ s16 count_0x10;
    /* +0x12 */ u16 item_id_0x12;
    /* +0x14 */ u8 unused_0x14[4];
    /* +0x18 */ s32 yes_no_0x18;   /* the yes/no answer the hold step's confirm window shows */
    /* +0x1C */ s32 data_0x1C;
    /* +0x20 */ s32 data_0x20;
    /* +0x24 */ LbList list_0x24;   /* the screen's choice list (`lb_choice_init`/`lb_choice_step`) */
    /* +0x44 */ u16 slots_0x44[4];
    /* +0x4C */ s16 bound_0x4C;
    /* +0x4E */ s16 bound_0x4E;
    /* +0x50 */ u16 flags_0x50[0x40];
    /* +0xD0 */ LbMenuEntry entries_0xD0[6];
    /* +0x100 */ s32 value_0x100;
} LbMenuWork; /* size: 0x104 */

#include "lobby/lobby_w.h" /* `LbLobbyWork`/`lobby_w`, owned by lobby/fn_8021E1EC.cpp (rule 1/2) */
#include "fn_80047398/lobby_world_block.h" /* `lobby_world_block`, owned by fn_80047398.cpp (rule 2) */

/* The lobby's NPC move table block (`lb_npc_move_data`, .bss): +0x0C is the `LbNpcMotionEntry` array
 * `_LB_NPC::field_0x204` is pointed at.  Only the pointer is read here. size: 0x10 */
typedef struct LbNpcMoveData {
    /* +0x00 */ LbNpcMotionEntry* cat_farm_0x00;   /* the cat-farm NPC's tables by event state 4, 3 and 2 */
    /* +0x04 */ LbNpcMotionEntry* cat_farm_0x04;
    /* +0x08 */ LbNpcMotionEntry* cat_farm_0x08;
    /* +0x0C */ LbNpcMotionEntry* table_0x0C;
    /* +0x10 */ LbNpcMotionEntry* table_0x10;
    /* +0x14 */ LbNpcMotionEntry* table_0x14;
    /* +0x18 */ LbNpcMotionEntry** list_0x18;
    /* +0x1C */ LbNpcMotionEntry** list_0x1C;
    /* +0x20 */ LbNpcMotionEntry** list_0x20;
    /* +0x24 */ LbNpcMotionEntry** list_0x24;
    /* +0x28 */ LbNpcMotionEntry** list_0x28;
    /* +0x2C */ LbNpcMotionEntry** list_0x2C;
    /* +0x30 */ LbNpcMotionEntry** model12_0x30;   /* model 12's tables by its talk id */
    /* +0x34 */ LbNpcMotionEntry* model12_mode1_0x34;
} LbNpcMoveData; /* size: 0x38 */

/* One entry of the map's NPC spot tables (`lbl_805B8EF0`, `lbl_805B8F28`, ...): an x and a z the
 * `_LB_NPC`'s position is tested against; each table ends with the 10000.0f / 0.0f terminator the
 * scan's limit names. size: 0x8 */
typedef struct LbNpcMoveSpot {
    /* +0x0 */ f32 x;
    /* +0x4 */ f32 z;
} LbNpcMoveSpot;

/* One 0xB20-byte record of the enemy move work `get_move_work_adrs(2)` returns; the NPC band copies
 * its vector at +0x3C into an NPC's target. size: 0xB20 */
typedef struct LbNpcMoveWorkEntry {
    /* +0x00 */ u8 pad_0x00[0x3C];
    /* +0x3C */ VEC3 vec_0x3C;
    /* +0x48 */ u8 pad_0x48[0xAD8];
} LbNpcMoveWorkEntry;

/* The per-item rate record `lb_goods_pair_row_get`/`lb_goods_flag_row_get` return: a pair of 16-bit rates. */
typedef struct LbItemData {
    /* +0x00 */ u8 unused_0x00[2];
    /* +0x02 */ u16 rate_0x02;
    /* +0x04 */ u16 rate_0x04;
} LbItemData; /* size: 0x6 */

/* The 8-byte string block `lb_hunt_day_copy` copies (four u16 code units). */
typedef struct LbStrBlock {
    /* +0x00 */ u16 code_0x00;
    /* +0x02 */ u16 code_0x02;
    /* +0x04 */ u16 code_0x04;
    /* +0x06 */ u16 code_0x06;
} LbStrBlock; /* size: 0x8 */

/* One 0xC-byte lobby part slot at `lobby_world_block + 0x3F38 + i * 0xC`. */
typedef struct LbPartSlot {
    /* +0x00 */ u8 kind_0x00;
    /* +0x01 */ u8 sub_0x01;
    /* +0x02 */ u8 unused_0x02[0xA];
} LbPartSlot; /* size: 0xC */

/* One 0x10-byte part record copied by `lb_part_rec_copy` (`lbl_805B7F28 + i * 0x10`). */
typedef struct LbPartRec {
    /* +0x00 */ u8 kind_0x00;
    /* +0x01 */ u8 flag_0x01;
    /* +0x02 */ u8 sub_0x02;
    /* +0x03 */ u8 mode_0x03;
    /* +0x04 */ u8 level_0x04;
    /* +0x05 */ u8 count_0x05;
    /* +0x06 */ u16 id_0x06;
    /* +0x08 */ u16 value_0x08;
    /* +0x0A */ u16 rate_0x0A;
    /* +0x0C */ s32 data_0x0C;
} LbPartRec; /* size: 0x10 */

/* A 0xC-byte byte/word copy block (`lb_param_copy` copies one onto another). */
typedef struct LbParam {
    /* +0x00 */ u8 kind_0x00;
    /* +0x01 */ u8 type_0x01;
    /* +0x02 */ u8 sub_0x02;
    /* +0x03 */ u8 flag_0x03;
    /* +0x04 */ u8 level_0x04;
    /* +0x05 */ u8 count_0x05;
    /* +0x06 */ u16 id_0x06;
    /* +0x08 */ u16 value_0x08;
    /* +0x0A */ u8 rate_0x0A;
    /* +0x0B */ u8 mode_0x0B;
} LbParam; /* size: 0xC */

/* The 0x1C-byte parameter block `eft052_hold_entry_set` reads (the `lb_deli_screen_step` menu action). */
typedef struct LbSeParam {
    /* +0x00 */ s32 value_0x00;
    /* +0x04 */ s16 mode_0x04;
    /* +0x06 */ s16 id_0x06;
    /* +0x08 */ s16 limit_0x08;
    /* +0x0A */ s16 max_0x0A;
    /* +0x0C */ s16 cur_0x0C;
    /* +0x0E */ s16 title_0x0E;   /* the window's title string */
    /* +0x10 */ u16 time_0x10;
    /* +0x12 */ s16 count_0x12;
    /* +0x14 */ void* data_0x14;
    /* +0x18 */ s8 flag_0x18;
} LbSeParam; /* size: 0x1C */

/* The big lobby data block at `lobby_world_block`; this unit reads two byte fields and one string run. */
typedef struct LbBigBlock {
    /* +0x0000 */ u8 unused_0x0000[0x4068];
    /* +0x4068 */ u8 name_0x4068[4];
    /* +0x406C */ u8 index_0x406C;
    /* +0x406D */ u8 unused_0x406D[0x1FA3];
    /* +0x6010 */ u8 tail_0x6010[];
} LbBigBlock; /* size: 0x6010+ */

#ifdef __cplusplus
extern "C" {
#endif

#include "mh3_pad/lb_param_w.h" /* `LbParamWork`/`lb_param_w`, owned by src/mh3_pad.cpp (rule 1/2) */
#include "mh3_pad/Psw.h"        /* `PlayerPad`/`Psw[4]`, owned by src/mh3_pad.cpp (rule 1/2) */

/* .sbss 0x80794B08 / 0x80794B0C: the pointers to the trade rows' two string tables (only `lobby/fn_801E7530.cpp` reads them). */
extern s32* lbex_main_str;
extern s32* lbex_zaco_str;
extern u8 lbl_805B7A88[64];
extern u8 lbl_805B7CB0[40];
extern const u16 lbl_805B7CFC[8];
extern u16 lbl_805B7D0C[6];
extern const u16 lbl_805B7D18[16];
extern const u16 lbl_805B7D38[10];
extern const u16 lbl_805B7D4C[8];
extern const u16 lbl_805B7D5C[10];
extern const u16 lbl_805B7D70[24];
extern const u16 lbl_805B7DA0[18];
extern const u16 lbl_805B7DC4[30];
extern u8 lbl_805B7E00[12];
extern const u16 lbl_805B7E0C[6];
extern u8 lbl_805B7E18[24];
extern const u16 lbl_805B7E30[16];
extern const u16 lbl_805B7E50[6];
extern const u16 lbl_805B7E5C[6];
extern const u16 lbl_805B7E68[12];
extern const u16 lbl_805B7E80[6];
extern const u16 lbl_805B7E8C[30];
extern u8 lbl_805B7EC8[24];
extern const u16 lbl_805B7EE0[10];
extern u16 lbl_805B7EF4[6];
extern const u16 lbl_805B7F00[20];
extern u8 lbl_805B7F28[208];
extern u8 lbl_805B8348[12];
extern u8 lbl_805B8354[12];
extern u8 lbl_805B8360[36];
extern u16 lbl_805B8384[10];
extern u8 lbl_805B83F4[28];
extern u8 lbl_805B84B0[24];

/* The `.data`/`.sdata` tables the character-edit (hair/inner colour) screen unit
 * (`src/lobby/lb_pane_ui.cpp`) addresses; no registered unit owns them yet, so they are declared
 * here rather than in that unit's source (rule 2). */
extern u8 pl_common_motion_res_ids[40];
extern u32 ainpc_anim_res_ids[4];
/* The 0xA-byte colour record the character-edit screen's `lbl_805B8674` table holds, and the two
 * 14-entry selection index tables beside it (`-2`/`-3` are the "no colour" sentinels the callers test).
 * Declared here because no registered unit owns the `.data` range (rule 2). */
typedef struct LbChangeColorRec {
    /* +0x0 */ u16 id_0x00;
    /* +0x2 */ u8 unused_0x02;
    /* +0x3 */ u8 r_0x03;
    /* +0x4 */ u8 g_0x04;
    /* +0x5 */ u8 b_0x05;
    /* +0x6 */ s16 value_0x06;
    /* +0x8 */ s16 value_0x08;
} LbChangeColorRec; /* size: 0xA */

extern LbChangeColorRec lbl_805B8674[23];
extern const s16 lbl_805B875C[6];
extern const u16 lbl_805B8768[8];
extern const u16 lbl_805B8798[8];
extern const s16 lbl_805B87D8[14];
extern const s16 lbl_805B87F4[14];
extern const u16 lbl_805B89D0[20];
extern const u16 lbl_805B8A04[6];
extern const u16 lb_dye_pane_frame[18];
extern const u16 lb_dye_part_lsp[10];
extern const u16 lb_dye_grid_frame[20];
extern const u16 lb_dye_part_icon[8];
extern const u16 lb_color_pane_cell_lsp[14];
extern const s16 lb_color_pane_grid_frame[8];
extern const u16 lb_color_pane_free_frame[12];
extern const u16 lb_color_pane_grid_mark[6];
extern const u16 lb_color_pane_frame[20];
extern const char lbl_805B8CE0[16];
extern u8 stage_dcm_buffer_tbl[200];
extern const u16 lb_dye_part_equip_index[4];
extern const u16 lb_color_pane_head_hair[4];
extern const u16 lb_color_pane_head_inner[4];
extern const f64 lbl_80799878;

extern u16 lb_trade_price_rows[58];
extern u16 lb_trade_flag_rows[34];
extern u16 lb_trade_pair_rows[28];
extern const u16 lb_ship_box_frames[10];
extern u8 eft052_item_box[88];
extern u16 lbl_80791B70[4];
extern u16 lbl_80791B78[4];
extern u16 lbl_80791B80[4];
extern u8 lbl_80791B88[3];
extern u8 lbl_80791B90[8];
extern u16 lbl_80791B98[4];
extern u16 lbl_80791BA0[4];
extern u16 lbl_80791BA8[1];
extern u16 lbl_80791BAC[4];
extern u16 lbl_80791BB8[4];
extern u8 lbl_80791BC0[5];
extern u8 lbl_80791BE8[8];
extern u8 lbl_80791BF0[8];
/* The lobby NPC band's own `.sdata2` pool (`src/lobby/fn_802029B4.cpp`'s state machines hand these to
 * `lb_npc_motion_play` as its motion speed/base pair).  The run is unclaimed, so the band header is their
 * home; the names are the map's own. */
extern f32 lbl_8079999C;
extern f32 lbl_807999A0;
extern f32 lbl_807999B0;
extern f32 lbl_807999C4;
extern f32 lbl_807999C8;
extern f32 lbl_807999CC;
extern f32 lbl_807999D0;
extern f32 lbl_807999D4;
extern f32 lbl_807999D8;
extern f32 lbl_807999DC;
extern f32 lbl_807999E4;
extern f32 lbl_807999E8;
extern f32 lbl_807999EC;
extern f32 lbl_807999F0;
extern f32 lbl_807999F4;
extern f32 lbl_807999E0;
extern f32 lbl_807999F8;
extern f32 lbl_807999FC;
extern f32 lbl_80799A00;
extern f32 lbl_80799A14;
extern f32 lbl_80799A18;
extern f32 lbl_80799A10;
extern f32 lbl_80799A1C;
extern f32 lbl_80799A20;
extern f32 lbl_80799A24;
extern f32 lbl_80799A28;
extern f32 lbl_80799A2C;
extern f32 lbl_80799A30;
extern f32 lbl_80799A34;
extern f32 lbl_80799A38;
extern f32 lbl_80799A3C;
extern f32 lbl_80799A40;
extern f32 lbl_80799A74;
extern f32 lbl_80799A78;
extern f32 lbl_80799A7C;
extern f32 lbl_80799A80;
extern f32 lbl_80799A84;
extern f32 lbl_80799A5C;
extern f32 lbl_80799A88;
extern f32 lbl_80799A8C;
extern f32 lbl_80799AA4;
extern f32 lbl_80799AA8;
extern f32 lbl_80799AAC;
extern f32 lbl_80799AB0;
extern f32 lbl_80799AB4;
extern f32 lbl_80799AB8;
extern f32 lbl_80799ABC;
extern f32 lbl_80799AC0;
extern f32 lbl_80799AC4;
extern f32 lbl_80799AC8;
extern f32 lbl_80799ACC;
extern f32 lbl_80799AD0;
extern f32 lbl_80799AD4;
extern f32 lbl_80799AD8;
extern f32 lbl_80799ADC;
extern LbNpcMoveData lb_npc_move_data;
/* The NPC shops' stock lists (`lobby/lb_npc.cpp`'s buy list pages through them; no registered unit claims the
 * run 0x805DD298..0x805DD598): (item, unlock condition) u16 pairs, 0-terminated.  GUESS names (registry). */
extern u16 lb_shop_items_npc5[];       /* .data 0x805DD298 */
extern u16 lb_shop_items_npc39[];      /* .data 0x805DD380 */
extern u16 lb_shop_items_npc39_net[];  /* .data 0x805DD3D8: the online extra stock */
extern u16 lb_shop_items_npc41[];      /* .data 0x805DD408 */
extern u16 lb_shop_items_npc41_net[];  /* .data 0x805DD460 */
extern u16 lb_shop_items_npc50[];      /* .data 0x805DD4A0 */
extern u16 lb_shop_halfprice_skip[];   /* .data 0x805DD580: the items the half-price event leaves alone */
extern LbNpcMotionEntry lbl_805B8EC8;
extern LbNpcMoveSpot lbl_805B8EF0[7];
extern LbNpcMoveSpot lbl_805B8F28[2];
extern LbNpcMoveSpot lbl_805B8F38[3];
extern LbNpcMoveSpot lbl_805B8F50[2];
extern LbNpcMoveSpot lbl_805B8F60[2];
extern LbNpcMoveSpot lbl_805B8F70[3];

/* The unsplit plain-C callees. */
void* lb_goods_pair_row_get(u16 id);
void* lb_goods_flag_row_get(u16 id);
s32 spr_data_copy(s16 *, void *);
void lb_goods_sale_close(void);
s32 lb_goods_count_get(u16, u8);
s32 lb_goods_sale_list_build(void *);
s32 lb_goods_sale_step(void *);
u16 item_price_get(u16);
s32 lb_goods_hold_step(void *);
s16 lb_goods_price_group_get(void *, s16);
u16 fn_802089F4(s32);
/* The owner header `lobby/lb_cmd_pressed_ck.h` (`lobby/lb_npc.cpp`) declares these with their real types; a TU that
 * includes it first takes those, and these older views stand aside. */
#ifndef MHTRI_LOBBY_LB_CMD_PRESSED_CK_H
s32 lb_cmd_pressed_ck(s32, s16);
s32 lb_cmd_repeat_ck(s32);
u16 lb_cmd_repeat_get(s32);
u16 lobby_cmd_trig_get(void);
s32 lb_yes_no_step(void *);
u8 weight_table_index(s32, s16, s32);
#endif
/* The owner's leaf header `lobby/lb_list_init.h` (`lobby/fn_80212810.cpp`) declares these with their real
 * types; a TU that includes it first takes those, and these older views stand aside. */
#ifndef MHTRI_LOBBY_LB_LIST_INIT_H
s32 lb_choice_init(void *, void*, u16, s32);
s32 lb_choice_step(void *);
s32 lb_choice_draw(u8 *, const void*, const void*, void*, s32);
s32 lb_panel_msg_draw(s32, s16);
s32 lb_help_num_put(s32, s32, u16);
s32 lb_panel_str_print(s32, s16, s32);
s32 lb_panel_line_draw(s32, s16, s32, s32);
s32 lb_panel_yes_no_draw(s32, s32);
#endif
s32 lb_cursor_prompt_draw(u8, s16 *);
s32 lb_button_prompt_draw(s32, s16 *);
#ifndef MHTRI_LOBBY_LB_LIST_INIT_H
void lb_page_arrow_draw(u16, s16, s16, u16, s32);
#endif
s32 lb_points_draw(s32);
#ifndef MHTRI_LOBBY_LB_LIST_INIT_H
void lb_list_row_draw(s8*, s32, struct _mh_ivec2_*, u32, u8);
#endif
s32 lb_item_cell_draw_layout1(u16, u16, s16 *, s32, s32, s32, s32);
s32 lb_item_cell_draw_layout10(u16, s32, s16 *, s32, s32, s32, s32);
#ifndef MHTRI_LOBBY_LB_LIST_INIT_H
void lb_panel_close(void);
#endif
s32 lb_talk_page_open(s32);
s32 lb_talk_page_mode_reset(void);
s32 getItemListSelection(void);
s32 lb_ship_cell_pos_get(s32, s16 *);
s32 lb_item_box_count_draw(void*, s32, u8);
/* `menu_hold_row_draw_by_lsp`/`menu_cursor_step_fixed_tail`/`menu_cursor_step_open_last`/`menu_cursor_step`/`toggle_word_step` (0x802A7C04-0x802A8F50) were
 * declared here while the menu band had no registered unit.  `menu/menu_message.cpp` owns that range
 * now, so its header `menu/menu_message.h` declares them and this header includes it (rule 2).
 * They stood here with `s16` returns and `void*`/`s32` tails while the owner defines `s32` - that
 * mismatch is the `(10505) illegal overloading` this move clears. */
void ainpc_page_hold_set(void);
/* `camera_talk_lock_set`/`camera_lobby_goal_clear`/`camera_lobby_manual_set` (0x802BBA64-0x802BBAF4) were declared here as `s32 (s32)`;
 * `camera/fn_802B5C58.cpp` owns that range and `camera/camera.h` - included by this header -
 * declares them `void (u8)` (rule 2). */
s32 menu_money_draw(s32);
s32 spr_anim_draw(s16 *, u16, s16 *);
s32 lb_unlock_cond_ck(u16);
u32 lb_unlock_cond_last_ck(u16 a0);
u16 lb_unlock_cond_top_get(s32);
s16 lb_deli_list_build(s32, s32);
s32 lb_deli_menu_step(void);
s32 lb_deli_menu_draw(void);
s32 eft052_item_get_open(void *, void *);
s32 eft052_item_get_step(void);
s32 eft052_box_list_draw(s32, void*, void*, s32, s32);
/* `lobby_net_busy_ck` (0x803768F8) and `lobby_net_profile_part1_send` (0x80377664) are owned by
 * `enemy/em020_ai.cpp` now that its range is registered - rule 2: their declarations moved to the
owner's header and are included here. */
#include "enemy/em020_ai.h"

/* The lobby band's unclaimed `.bss` / `.sdata2` objects this unit and its neighbours read.  An
 * `extern` for an unsplit symbol belongs in this band header (docs/plan.md 6.5 rule 2). */
extern f32 lbl_80799B18;
extern f32 lbl_80799B1C;
extern f32 lbl_80799B20;

#ifdef __cplusplus
}
#endif

/* C++-linkage callees whose map names are manglings; the front-end reproduces those names from these
 * declarations, and rule 9 forbids spelling the manglings at the call site. */
#ifdef __cplusplus

/* `GetMenuFontColor` (0x802AA3EC, the map's `GetMenuFontColor__Fbbbb`) was declared here while the
 * menu band had no registered unit; `menu/menu_message.cpp` owns the address now and the owner's header
 * `menu/menu_message.h`, included above, declares it with this same spelling (rule 2). */
/* `ItemName` (0x8029F628) and `put_menu_cursor` (0x802A2564) were declared here while the band between
 * `Pl/pl_coll.cpp` and `stage/stg_w.cpp` had no registered unit.  `menu/menu_item.cpp` now owns
 * both addresses, so the declarations live in its header `menu/menu_item.h` (rule 2) - the
 * `ItemName` one had a different return type here, which is the `(10505) illegal overloading` class. */
void* LbStr(u8, u16);
s32 chk_pointer(void);
void draw_font(const _SPR_DATA_&, s8*, u32, const _mh_ivec2_*);
void draw_font_idx(u16, s8*, u32, const _mh_ivec2_*);
void draw_itemicon_item_id(const _SPR_DATA_&, u16, const _mh_ivec2_*);
void draw_monstericon_idx(u16, u8, const _mh_ivec2_*);
void draw_sprite(const _SPR_DATA_&, const _mh_ivec2_*);
void draw_sprite_anim_ary(const u16*, u16, const _mh_ivec2_*);
void draw_sprite_anim_idx(u16, u16, const _mh_ivec2_*);
void draw_sprite_ary(const u16*, const _mh_ivec2_*);
void draw_sprite_idx(u16, const _mh_ivec2_*);
void font_set_size(s16, s16);
void* get_lsp_data(u16, _mh_ivec2_*);
/* `get_option_cfg` (0x803BEC70) is no longer declared here: the range that defines it,
 * `src/menu/get_pop_dat_ptr.cpp`, owns it and publishes it in `menu/get_pop_dat_ptr.h`,
 * which this header includes below (rule 2). */
#include "menu/get_pop_dat_ptr.h"

#endif /* __cplusplus */

#endif /* MHTRI_UNSPLIT_LOBBY_H */
