---
id: 371
title: A field stored with a constant and then incremented by a random value: seed it, then add in place with an unsigned modulus
status: works
problem: Retail keeps constants in saved registers, stores them, then reloads and adds; ours folds constant and value into one addi
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 371. A field stored with a constant and then incremented by a random value: seed it, then add in place with an unsigned modulus

**Problem.** Retail has three more saved registers and a larger frame. It stores a constant to a field, calls the random function, then
loads the field, adds the masked result and stores again. Ours makes one `addi` and one store after the call.

**Why it happens.** `field = base + rand() % 512` is one expression, so the constant folds into the add. Two statements keep the first
store. The modulus is unsigned in retail (`clrlwi 23`); a signed `% 512` adds the sign correction.

**How to work it.** Look for a store of the same field on both sides of the call. Write the seed as its own statement, then `+=` with an
unsigned divisor.

**Result.** ef/fn_8010BDE4 `fn_8010BDE4`: 90.35 -> 99.29 %, and 99.58 % with `i` declared first.

**Example.**

```cpp
e->step = base;                              /* not: e->step = base + (u16)ran_suu(0) % 512 */
e->step += (u16)ran_suu(0) % 512u;
```
