---
id: 471
title: Two slwi 2 after the table base: a flat f32 run stepped p = table; p += i * 4
status: works
problem: Retail scales a row index with two `slwi 2` after materialising the table base; ours uses one `slwi 4` and is 4 B short
tags: [source-shape, data]
applies: [Wii/1.3]
demo: 
---

# 471. Two slwi 2 after the table base: a flat f32 run stepped p = table; p += i * 4

**Problem.** Retail reaches row `i` of a 16-byte table with `lis/addi base; slwi r0,i,2; slwi r0,r0,2; add p,base,r0`.
Ours, with an array of 16-byte structs and `&table[i]`, emits a single `slwi 4` and the function is 4 B short.

**Why it happens.** MWCC does not fold `(i * 4) << 2` into one shift: a flat element table indexed with `i * 4`
scales twice (the source multiply, then the element size). Writing the pointer in two statements (`p = table;
p += i * 4;`) also puts the base load before the shifts, as retail does; `&table[i * 4]` emits the shifts first.

**How to work it.** Declare the table as a flat array of its element type (same bytes), take the base into the
pointer first, then advance it by `i * K`; read the fields as `p[0]`..`p[K-1]`. Related: idea 381 (flat tables
with `i * K + k`).

**Result.** stage/stg_w `stage_part_break`: 97.03 -> 98.77 %, 696 -> 700 B (= retail); `&table[index * 4]` in one
statement gets the two shifts but schedules them before the base (96.46).

**Example.**

```cpp
f32 stg_koware_points[8] = { x0, y0, z0, deg0, x1, y1, z1, deg1 };
f32* p = stg_koware_points;
p += index * 4;
kpos.x = p[0];
```
