---
id: 461
title: A strength-reduced pointer steps just before the induction variable that indexes it: index by the counter retail steps after the pointer
status: works
problem: Two counters stepped in a for header: retail steps the strength-reduced store pointer, then counter B, then counter A; ours puts the pointer beside the other counter
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 461. A strength-reduced pointer steps just before the induction variable that indexes it: index by the counter retail steps after the pointer

**Problem.** A loop keeps two counters that always hold the same value (`i` and `rows`) and stores through
`items[i]`. Retail's latch is `addi ptr,ptr,2 ; addi rows,rows,1 ; addi i,i,1`. Ours steps the pointer next to `i`
in either header order (`ptr, i, rows`, or `rows, ptr, i`). It looks like a scheduling difference.

**Why it happens.** MWCC strength-reduces `items[k]` into a pointer that it steps immediately before the step of
the induction variable `k`, where `k` is the counter that indexes the array. The array index therefore decides where
the pointer step goes. The header order decides the order of the two counters.

**How to work it.** Read which counter's step follows the pointer step in retail, and index the array with that
counter. Then order the header so that the counters step in retail's order.

**Result.** `menu/get_pop_dat_ptr` `lb_room_box_list_set` 99.78 -> 100 % (`items_0xAC[i]` -> `items_0xAC[rows]` with
`rows++, i++`). Measured 2026-12-25 with `mt.py tryvar`.

**Example.**

```cpp
for (i = 0; i < count; rows++, i++) {      /* addi ptr ; addi rows ; addi i */
    work->items[rows] = value(i);           /* not items[i]: the pointer steps beside i */
}
```
