---
id: 454
title: A converted value times a constant with the operands swapped is a small static inline scale(value, rate)
status: works
problem: Retail has fmuls f0,f1,f0 (converted value first, constant second) and ours swaps them whatever the source operand order is
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 454. A converted value times a constant with the operands swapped is a small static inline scale(value, rate)

**Problem.** Retail has fmuls f0,f1,f0 (converted value first, constant second) and ours swaps them whatever the source operand order is.

**Why it happens.** MWCC orders a constant times a converted integer by its own rule; a parameter of an inline helper is an ordinary value on both sides.

**How to work it.** Write the product as `static inline f32 scaled(f32 value, f32 rate) { return value * rate; }` and pass the constant as an argument.

**Result.** enemy/em_common `em_max_hp_set` 99.80 -> 100 %.

**Example.**

```cpp
self->hp = (s32)em_hp_scaled((s32)self->hp, 0.55f);
```
