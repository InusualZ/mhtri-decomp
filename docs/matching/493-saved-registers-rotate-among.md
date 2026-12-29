---
id: 493
title: Saved registers rotate among a function's cursors: reuse one local for two roles, as the original reuses its pivot cursors for the partition
status: works
problem: Three or more pointer cursors of the same type rotate through the same saved registers (r26..r28 for retail's r28/r29/r26) and declaration orders do not fix it.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 493. Saved registers rotate among a function's cursors: reuse one local for two roles, as the original reuses its pivot cursors for the partition

**Problem.** A quicksort written with one local per role (`pA`, `pB`, `pivot`, `i`, `j`) has retail's instructions, but its cursors rotate through the saved registers r26..r28 against retail's. Declaration orders, a reloaded `j` and a separate pivot local do not move them.

**Why it happens.** MWCC colours each named local as one web. When the original source reuses a local for two roles, here the two median-of-three cursors `m`/`i1` reassigned as the partition cursors (`m = first; i1 = j;`), the two roles join one web. That changes the interference graph and the colouring order. Splitting the roles into separate locals gives the allocator more nodes, and it numbers them differently.

**How to work it.** When a function has several same-typed cursors with disjoint lifetimes and the colouring rotates, look for a reference whose variables play more than one role. For MSL's `std::sort` this is ogws' `include/MSL/algorithm`. Reuse the locals as it does and keep the other measured shapes, here the `3 * n / 4` offset as its own local.

**Result.** g3d/g3d_scnroot `scnroot_sort` (both comparator instances) 97.45 -> 100 %. The unit has 48 of 49 functions at 100 % and no row fell. Without the separate `offsetB` local the same shape scores 95.56. The same reuse in `src/MSL/algorithm.h` leaves g3d_draw's `std::sort<MdlZ>` unchanged at 97.78, because its 12-byte element swap colours differently.

**Example.**

```
Iterator m = first + (len / 4 + pivotState % 5);
...
long offsetB = (len * 3) / 4;
Iterator i1 = first + (offsetB + pivotState % 5);
...
Iterator j = last - 1;
median3(m, i1, j, comp);
m = first;
i1 = j;
while (comp(*m, *j)) { m++; }
do { i1--; if (m == i1) break; } while (!comp(*i1, *j));
```
