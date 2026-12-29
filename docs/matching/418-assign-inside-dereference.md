---
id: 418
title: lwz r0,0(rBase) where ours folds the symbol: assign the table pointer inside the dereference
status: works
problem: Retail loads through a base register it keeps (`lwz r0,0(r3)`); ours folds `table@l` into the displacement.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 418. lwz r0,0(rBase) where ours folds the symbol: assign the table pointer inside the dereference

**Problem.** Retail loads through a base register it keeps (`lwz r0,0(r3)`); ours folds `table@l` into the displacement.

**Why it happens.** `p = table; x = p[0];` lets the address constant propagate; the assignment inside the dereference keeps the base.

**How to work it.** Write `x = *(p = table);`.

**Result.** quest/arenatask `arena_light_init` 99.88 -> 100 %. enemy/em_common `em_hate_update` (four default gains, `g0 = *(def = em_hate_bands_default.band); g1 = def[1]; ...` in index order): 98.88 -> 100 %.

**Example.**

```
first = *(p = light_table);
```
