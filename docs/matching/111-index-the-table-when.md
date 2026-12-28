---
id: 111
title: Index the table when retail initialises the counter before the pointers
status: works
problem: a loop's set-up is reordered (retail `li rI,0` first, then the table bases) and every induction register is renamed, though the bodies are the same
tags: [source-shape, allocator]
applies: []
demo: 
---

# 111. Index the table when retail initialises the counter before the pointers

**Problem.** A draw loop over one or more constant tables (layout ids, labels) diffs only in its set-up and its
registers: retail emits `li rI,0` before the `li rP,table@sda21` / `addi rP,rP,table@l` of each walked table,
ours materialises the table pointers first, and every register of the loop is renamed (the row sits at
96-99.8 % with nothing but `ARG` and two-line `INSERT`/`DELETE` pairs at the top and bottom of the loop).

**Why it happens.** A pointer the source steps itself (`lsp = tbl; ... lsp++;`) is a plain variable,
initialised where the source writes it. An indexed access (`tbl[i]`) is strength-reduced by MWCC into an
induction pointer that is created *after* the counter and in the order of first use inside the loop, and the
allocator colours those inductions in creation order. This is the mirror image of idea 110: there retail
walked the pointer in the source; here it indexed.

**How to work it.**
1. Read the loop's set-up in the target: counter first, then the table bases -> rewrite each stepped pointer
   as `tbl[i]` and drop the pointer local; table bases first -> keep (or move into the `for` header) the
   stepped pointers. Several pointers that retail initialises in one order: write them in the `for` header in
   that order (`for (i = 0, pick = work->picks, label = ids, lsp = lsps; ...)`).
2. **Then re-try the declaration order** (idea 63) - after every other change, not once: removing a local or
   reshaping a loop renumbers the virtual registers, and an order that measured worse before can match now.
   Locals retail colours low (`active`, `cursor`, `str`, `filling`) go last; the first declared takes r31.

**Result.** `lobby/lb_quest_ui`, measured on the unit's object: `lb_kitchen_special_list_draw` 96.47 -> 100,
`lb_kitchen_list_draw` 98.40 -> 100, `lb_kitchen_confirm_draw` 97.19 -> 100, `lb_kitchen_course_draw`
99.30 -> 100, `lb_kitchen_special_pick_draw` 99.13 -> 100 (header form), `lb_trade_cost_draw` 99.15 -> 100,
`lb_trade_list_draw` 96.65 -> 98.62, `lb_kitchen_pick_draw` 98.05 -> 99.92; `lb_scene_eft_spawn` and
`lb_quest_board_model_spawn` (`work->models[i]` in place of a stepped `MHchar**`) -> 100. In most of these the
index form alone left a register rename that only the re-tried declaration order closed. `menu/menu_placeinfo`:
`placeinfo_page12_draw` 98.19 -> 100 (`placeinfo_award_icons[i]`, `cells[offset + i]`), `lb_city_member_page_set`
93.86 -> 100 (`&work->members[index]` per iteration), `placeinfo_world_draw` 99.10 -> 99.78 (`rows[i]`); the
same rewrite measured *worse* on `lb_city_list_draw`/`_ex_draw` (96.7 -> 95.7), whose target walks the pointer. `menu/menu_item_page`: `item_page_draw_rows` 97.73 -> 99.63 and
`item_page_draw_blank_rows` 98.18 -> 99.70 (-> 100 with idea 110 for the loop tail) - here the indexed base is a *call
result* plus an `s8` offset, `row_tbl = get_menu_lsp_tbl(0x52); ... row_tbl[first + i]`, in place of
`row_id = &tbl[first]; ... *row_id; row_id++`. The compiler debugger pins where the order is decided: in the first
complete PCode dump (before any backend pass) the stepped pointer reads `mr row_id,r3; li i,0`, while the indexed form
reads `mr row_tbl,r3; li i,0; mr iv,row_tbl` - the induction pointer is created by the front-end optimiser after the
counter's init, and `loop-code-motion`/`loop-strength-reduction`/the scheduler never reorder it. A statement-order or
declaration-order search around a stepped pointer therefore cannot reach retail's `li` slot.
The same holds when a record pointer walks beside the table: retail sets the record walkers first and the table's last.
lobby/lb_server_sel_trans `lb_screen26_picks_draw` 99.29 -> 100 %, `lb_screen26_trade_list_draw` 95.37 -> 99.71 %,
`lb_screen26_combo_list_draw` 97.37 -> 99.29 %; light/light `light_point_nearest_get` 98.32 -> 99.15 % (three local arrays).
Records too: `userdata_worn_refresh` (userdata_util, 98.90 -> 100 %), `lb_player_menu_area_return` (lobby/lb_npc, 97.50 -> 100 %) and
`pig_name_set` (menu/menu_placeinfo, 99.15 -> 100 %) index their records. `lb_screen26_combo_list_draw` takes `row = &work->rows[i]`
in the loop body, after the first use of `i` (-> 100 %). `place_list_overlap_find` and `lb_city_member_list_draw` walk the pointer
in retail and measure worse with an index.
`menu/menu_friendlist` (`tryvar`): `friend_card_confirm_draw` 98.69 -> 100 (`anchors[i]` in a `do`/`while`),
`movie_page04_split_draw` 98.70 -> 100 and `movie_page04_draw` 98.27 -> 99.09 (`values[i]`, the `row` walker kept).

**More cases.** `friend_card_equip_page_draw` 98.65 -> 100 % (`anchors[i]` for `*anchors++`), `emc_event_hold_release` 99.46 -> 100 % (no `hold` local, `rec[n].x` on every access), `eft_slot_work_update` 99.78 -> 100 % (`work[next].` on every access), `lb_ship_box_grid_draw` 99.8 -> 100 % (`list[first + i]` for a walked cell pointer).

**Example.**

```
/* retail: li r29,0 ; li r28,lb_kitchen_row_lsp@sda21 ... */
for (i = 0; i < work->row_count; i++) {
    get_lsp_data(lb_kitchen_row_lsp[i], &pos);   /* not: lsp = lb_kitchen_row_lsp; ... *lsp ... lsp++ */
    ...
}
```

Two further examples show how to choose the index when a draw loop walks multiple tables.

- In `lb_box_top_draw`, index both panel tables by `i` and the submenu string bases by the selected row. Walking the submenu panels with a pointer swaps r29 and r30 across 20 instructions.
- In `hud_key_table_draw`, the card pointer advances on every iteration. A separate `active_row` indexes `hud_key_row_lsp_ids` and advances only after drawing an active card. MWCC puts the row table walk in r28 and the `cockpit_state` walk in r27.

`q_result_time_page_draw` (menu/menu_result, 99.50 -> 100 %): `box = &q_result_time_rows[i]` in the loop body, after 119 declaration
orders had failed.

`pl_input_button_hold_count` (Pl/pl_act, 98.84 -> 100 %): `mask = &pl_input_button_masks[i]` in the body. Retail colours the pointer
after a `base + i` temporary, which a stepped pointer never gives.

**Large functions too.** `wpadAccCalibrationReadDone` (WPAD/WPADHIDParser, 93.90 -> 100 %): `data[offset + N]` instead of a
`raw = &data[offset]` local, which hid that retail keeps `offset` live across a call. `g3d_calc_view_lc_dma` (g3d/g3d_calcview,
98.43 -> 99.03 %): each batch is stored at `&pViewPosMtxArray[base]` instead of through pointers stepped by 40.

**A scan for element-pointer locals (waves w70/w71, 63 functions).** A local `p = &a[i]` or `p = a + i` in a function
that makes calls, replaced by `a[i].x` on every access, closed seven: `lb_ship_box_grid_draw` (99.8), `eft_slot_work_update`
(99.78), `friend_card_equip_page_draw` (98.65, retail `bl; li i,0; mr`), `emc_event_hold_release` (99.46),
`place_model_load`/`place_model_release` (with a scoped `optimization_level 4`), and improved `pl_rig_model_move`. Where retail
really keeps the pointer the rewrite loses badly (77-93 %), so keep it only when it measures; most of the 63 did not move.
