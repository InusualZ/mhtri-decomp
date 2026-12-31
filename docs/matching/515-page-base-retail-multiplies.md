---
id: 515
title: A page base retail multiplies twice (count, then stride) is a running element index advanced in the for header
status: works
problem: Retail computes a page's first element with two `mulli` (`page * 50`, then the 12-byte stride) where ours folds them into one `mulli 0x258`, and the copy loop's increments come out in another order.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
related: [452, 507]
---

# 515. A page base retail multiplies twice (count, then stride) is a running element index advanced in the for header

**Problem.** A loop copies one page of a record array: retail emits `mulli r0,r4,0x32`, `li r28,0`,
`mulli r0,r0,0xc` and then the walk, while `src = &box[page * 50]; ... &src[i]` emits a single
`mulli r0,r4,0x258` (one instruction short) and orders the walker increments differently.

**Why it happens.** A pointer base is one address expression, and constant folding turns
`(page * 50) * 12` into one multiply. A running element index is an integer induction variable: its start
`page * 50` is computed on its own, and strength reduction then scales it by the stride to start the walker.
Indexing `page * 50 + i` inside the loop keeps both multiplies but no longer reduces the address to one walker.

**How to work it.** Keep the element index in its own variable, start it at the page base and advance it
beside the counter: `idx = page * 50; for (i = 0; i < 50; i++, idx++) f(&dst[i], &box[idx]);`.
The same loop with `idx++` in the body measures 99.46.

**Result.** `userdata_util` `exportItemBoxPage`: 97.66 -> 100 % (236 B; with idea 165's direct save-block local).

**Example.**

```
idx = page * 50;
for (i = 0; i < 50; i++, idx++) {
    equip_record_copy(&rec->equip_0x000[i], &user->equip_box_0x0E00[idx]);
}
```
