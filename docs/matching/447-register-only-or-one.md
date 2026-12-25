---
id: 447
title: A register-only or one-instruction residual closes when a local takes another integer type
status: works
problem: a row differs only in registers or in one missing or extra move while every statement order has been tried; the local that holds a flag, counter or edge has another integer type in retail
tags: [source-shape, allocator]
applies: []
demo: 
---

# 447. A register-only or one-instruction residual closes when a local takes another integer type

**Problem.** The diff is register names (or one copy) and no declaration order moves it.

**Why it happens.** The local's type decides which conversions the frontend inserts and how its web is built, and with
it the colouring order.

**How to work it.** For each integer local of the function, try `bool`, `s8`, `u8`, `s16`, `u16`, `s32` and `u32` one
at a time (`mt.py tryvar`, one trial per type). Keep a type only where it holds every value the variable takes, and
check that the function's size still equals retail's: a wider fuzzy score with another size is not a win.

**Result.** (Wii/1.3) `lobby/fn_801E7530` `lb_farm_edit_draw` 99.93 -> 100 (`u32 open` -> `bool`);
`lobby/lb_quest_ui` `lb_kitchen_open` 97.49 -> 98.54 (`s32 base` -> `s8`, 620 -> 624 B); `menu/menu_row`
`place_list_overlap_find` 97.50 -> 98.06 (`s16` edges -> `s32`); `hud/cockpit_quest` `cockpit_item_list_entry_draw`
98.46 -> 98.75 (`u32 selected` -> `bool`); `lobby/lb_pane_ui` `lb_my_set_detail_draw` 99.41 -> 99.62 (`s32 rows` ->
`s8`).

**Example.**

```
bool open;   /* was u32: the row's two-register difference goes */
```
