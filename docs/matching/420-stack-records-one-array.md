---
id: 420
title: Same-type stack records in swapped slots with a gap are one array
status: works
problem: Stack records of one type sit in swapped slots with a 4-byte gap, and declaration order does not fix it.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 420. Same-type stack records in swapped slots with a gap are one array

**Problem.** Stack records of one type sit in swapped slots with a 4-byte gap, and declaration order does not fix it.

**Why it happens.** Array elements are laid out contiguously in index order; separate locals are placed by the allocator.

**How to work it.** Declare the records that sit together as one array (`_EQUIP parts[2]; _EQUIP part_a;`).

**Result.** lobby/lb_screen_step `lb_smith_make_preview_set` 99.93 -> 100 %. lobby/fn_801E0ADC `lb_eqshop_goods_draw`
99.98 -> 100 %: the two part records sat 4 B below retail's (no swap, only the gap above the record before them); as
one `_EQUIP parts[2]` the array starts 8-aligned and retail's gap appears.

**Example.**

```
_EQUIP parts[2]; _EQUIP part_a;
```
