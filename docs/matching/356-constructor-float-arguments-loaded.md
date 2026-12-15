---
id: 356
title: Constructor float arguments loaded before the object's address: write the global in the argument list
status: works
problem: An `lfs` comes before `addi r3,r1,N` (the `this` argument) at a constructor call, where retail forms the address first
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 356. Constructor float arguments loaded before the object's address: write the global in the argument list

**Problem.** A local vector is built from one constant repeated three times. Ours loads the constant before it forms the object's address.

**Why it happens.** A named `f32` local is a statement of its own, so its load comes before the call's arguments. A global named in the argument list
is loaded as part of the call, after the object's address.

**How to work it.** Drop the local and pass the global for each argument. The compiler still loads it once.

**Result.** sound/fn_800D7F54 `se_torch_slot_req`: 90.48 -> 100 %.

**Example.**

```cpp
nw4r::math::VEC3 v(lbl, lbl, lbl);   /* not: f32 c = lbl; VEC3 v(c, c, c); */
```
