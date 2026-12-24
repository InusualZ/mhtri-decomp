---
id: 414
title: A __sinit that loads the second colour before the array address: give the globals the GXColor type
status: works
problem: A `__sinit` copying two colour words into an array loads the second word before the array address is formed; retail loads it after.
tags: [source-shape, sections]
applies: [Wii/1.3]
demo: 
---

# 414. A __sinit that loads the second colour before the array address: give the globals the GXColor type

**Problem.** A `__sinit` copying two colour words into an array loads the second word before the array address is formed; retail loads it after.

**Why it happens.** A struct copy of a `GXColor` is not hoisted the way a scalar `u32` load is.

**How to work it.** Give the owner's colour globals and the array the struct type instead of `u32`.

**Result.** menu/get_pop_dat_ptr `__sinit` 66.67 -> 100 % (constructor and struct-wrapper forms did not move it).

**Example.**

```
extern const GXColor colour_a, colour_b; static GXColor table[2] = { colour_a, colour_b };
```
