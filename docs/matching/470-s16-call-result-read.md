---
id: 470
title: An s16 call result read raw: seed each derived s16 with v = x; v += c
status: works
problem: Retail adds a constant to an `s16`-returning call's result with no `extsh` (`bl f; mr r19,r3; ... addi r22,r19,0x14`) and extends the sum only at each use, where ours extends the result first (`extsh r3,r3`) or extends the sum at its assignment (`addi r0; extsh r22,r0`).
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [185, 260, 469]
---

# 470. An s16 call result read raw: seed each derived s16 with v = x; v += c

**Problem.** Retail reads an `s16` call result raw and derives column positions from it with plain `addi`s, extending
each derived value only where a call argument needs it. Ours adds an `extsh` that retail does not have. With an `s32`
local, the `extsh r3,r3` follows the call. With `s16 name_x = x + 0x14;`, the `extsh` follows the add.

**Why it happens.** MWCC does not treat an `s16` return value as already extended. Converting it to `int` costs an
`extsh`. That happens when it is stored to an `s32` local or added for an `s32` destination. A fresh `s16 v = x + c`
is narrowed at the assignment. A narrow local updated by a compound assignment stays in widened form and is narrowed
at the uses (idea 185). Seeding the local with a copy and then adding in place (`v = x; v += c;`) therefore emits
only the `addi`. The copy coalesces away.

**How to work it.** Keep the result in an `s16` local. Write each derived column as `s16`, seeded and updated in
place: `name_x = x; name_x += 0x14; text_x = name_x; text_x += 10;`. Drop `(s16)` views of those locals, which are
now identity casts. When retail shares one `extsh` of the local across two sums whose results are narrowed, make the
addends unsigned (idea 469).

**Result.** Declaring `put_frame_dialog_title` (menu/menu_message.cpp) to return `s16` took lobby/fn_80212810
`lb_list_dialog_draw` 99.09 -> 100 and the three lobby/lb_server_sel_trans list draws to 100 (99.33, 99.38, 99.41).
It also cost menu/menu_placeinfo's seven callers 0.3-0.5 points each. With this shape, `draw_search_city_dialog`
(99.53) and `lb_city_filter_list_draw` (99.34) reach 100. `lb_city_list_draw`, `_ex_draw`,
`lb_city_member_list_draw` and `lb_community_list_ex_draw` return to their `s32`-return scores. So does
`lb_community_list_draw` with `name_x + 0x5AU`/`+ 0x1C0U`. `cmpaddr` worse [] (2026-12-25).

**Example.**

```
s16 x;
s16 text_x;

x = put_frame_dialog_title(0x14, 0x68, 0x12C, 0x114, 0x505070FF, 0, 0, title, 4);  /* mr r29,r3 */
text_x = x;
text_x += 0x1E;                                                                     /* addi r23,r29,0x1e */
put_frame_separator(text_x - 10, y, 0x104, 0x1A, 0);                                /* extsh r3,r23 */
```
