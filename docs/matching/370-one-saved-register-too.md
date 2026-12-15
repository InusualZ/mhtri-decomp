---
id: 370
title: One saved register too many in a loop over an object array: retail reads one fixed element, not the one at the counter
status: works
problem: A loop keeps a walking pointer in an extra saved register (`_savegpr_27`, larger frame) where retail loads the same field offset every pass
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 370. One saved register too many in a loop over an object array: retail reads one fixed element, not the one at the counter

**Problem.** Ours needs one saved register more than retail and a frame 0x10 larger. Retail loads `0x1c(rWork)` in every pass; ours
advances a pointer by 4.

**Why it happens.** The source indexes the array with the loop counter, so the compiler strength-reduces the index to a pointer.
Retail's constant offset means that the element does not depend on the counter: here one model supplies all the nodes, and only the node
number changes.

**How to work it.** Compare the offsets of the loads inside the loop. If retail's do not change between passes, use the fixed
element. This is a fix of the program's meaning, not a spelling, so check the rest of the loop for the same confusion.

**Result.** ef/eft016 `fn_8010CE80`: 84.73 -> 100 %, together with an early-return guard and the float parameter of `fn_8010D1A8` moved
before the integer (idea 178).

**Example.**

```cpp
for (i = 0; i < work->count; i++) {
    node = resMdl(work->models[0])->GetResNode(i + 1);   /* not: work->models[i] */
}
```
