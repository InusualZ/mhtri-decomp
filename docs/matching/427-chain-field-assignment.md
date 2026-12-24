---
id: 427
title: A value stored to a field and kept in a saved register: chain the assignment
status: works
problem: Retail stores a computed value to a field and keeps the same register for later uses.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 427. A value stored to a field and kept in a saved register: chain the assignment

**Problem.** Retail stores a computed value to a field and keeps the same register for later uses.

**Why it happens.** A chained assignment gives the local and the field one value web.

**How to work it.** `u32 file = sys.field = a + b - K;`.

**Result.** ef/system_core `resident_file_load` 98.62 -> 100 % (parenthesising `(size - K)` measured 92.4 %).

**Example.**

```
u32 file = sys.field_0x880 = base + size - 0x40;
```
