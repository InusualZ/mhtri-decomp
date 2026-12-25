---
id: 453
title: A constructor result copied into a field is a temporary assigned directly: field = VEC3(x, y, z)
status: works
problem: Retail passes a constructor's result straight on (mr r4,r3 before the copy assignment) where ours rebuilds the address of a named local (addi r4,r1,N)
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 453. A constructor result copied into a field is a temporary assigned directly: field = VEC3(x, y, z)

**Problem.** Retail passes a constructor's result straight on (mr r4,r3 before the copy assignment) where ours rebuilds the address of a named local (addi r4,r1,N).

**Why it happens.** A named local is addressed from the stack; a temporary's address is the constructor's return value.

**How to work it.** Assign the temporary directly to the destination; do the same for difference vectors retail passes by named address the other way round.

**Result.** enemy/em_act_step `em_act_face_away` 98.17 -> 100 % (with the yaw read from the second `calcVecAngXY` output), unit flipped.

**Example.**

```cpp
grip->offset = nw4r::math::VEC3(0.0f, 0.0f, 10.0f);   // not: VEC3 seed(...); grip->offset = seed;
```
