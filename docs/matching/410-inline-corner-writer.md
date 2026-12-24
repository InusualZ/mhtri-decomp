---
id: 410
title: A small converter whose product swaps two volatile registers is an inline helper taking both outputs
status: works
problem: An open-coded converter writes a pair of outputs and its value and its mulhw product swap r6 and r7 against retail.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 410. A small converter whose product swaps two volatile registers is an inline helper taking both outputs

**Problem.** An open-coded converter writes a pair of outputs and its value and its mulhw product swap r6 and r7 against retail.

**Why it happens.** The arguments of an inlined helper are temporaries of their own, numbered apart from the caller's locals.

**How to work it.** Move the body into a `static inline` helper taking `(dst0, dst1, u, v, size)` with `s16` parameters and call it once per cell shape. Where `v` continues from a stored value, pass the row count and add `row * size` inside.

**Result.** `atlas_digit_uv_get`, `atlas_cell20_uv_get`, `atlas_cell28_uv_get` and `atlas_cell64_uv_get` 98.3 -> 100 %.

**Example.**

```
static inline void uv_set(Vec2* uv0, Vec2* uv1, s16 u, s16 v, s16 size);
```
