---
id: 416
title: A signed counter compared unsigned colours above the outer variables
status: works
problem: Gap, pair count and counter rotate across saved registers in a shell sort.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 416. A signed counter compared unsigned colours above the outer variables

**Problem.** Gap, pair count and counter rotate across saved registers in a shell sort.

**Why it happens.** Not traced; the counter's declared type and the compare's signedness change its place in the colouring.

**How to work it.** Declare `s32 i` first and write the test as `(u32)i < count`.

**Result.** `item_pairs_shell_sort` 98.06 -> 100 %.

**Example.**

```
s32 i; ... for (i = gap; (u32)i < count; i++)
```
