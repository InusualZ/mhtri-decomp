---
id: 457
title: A leftover li of the loop bound after a run of per-index statements: write the plain loop
status: works
problem: Retail has a run of identical per-index statements and a `li rN,<count>` nothing reads (or a paired `lbz`/`cmp` walk); source written as the unrolled statements, a pointer walk or a second counter does not reproduce it.
tags: [source-shape]
applies: [Wii/1.0, Wii/1.3]
demo: 457-leftover-li-of-the.cpp
---

# 457. A leftover li of the loop bound after a run of per-index statements: write the plain loop

**Problem.** Retail has a run of identical per-index statements and a `li rN,<count>` nothing reads (or a paired `lbz`/`cmp` walk); source written as the unrolled statements, a pointer walk or a second counter does not reproduce it.

**Why it happens.** MWCC fully unrolls a short constant-bound loop (or pairs its iterations) and the counter keeps its final value as a dead `li`.

**How to work it.** Write `for (i = 0; i < N; i++)` over the array, typing adjacent same-width fields as an array. A m2c-shaped `i = N;` assignment in the source is the tell.

**Result.** `Pl/pl_act` `pl_area_buff_apply` 97.44 -> 99.82 (100 with a `u16` loop bound), `Pl_cat_skill_ck` 99.875 -> 100; `menu/menu_message` `menu_list_fill` 94.96 -> 99.09 (with the walk pointer in the for header).

**Example.**

```
for (i = 0; i < 5; i++) {
    p->status_timer[i] = 0;
    if (p->resist_timer[i] < 0x1518) p->resist_timer[i] = 0x1518;
}
```
