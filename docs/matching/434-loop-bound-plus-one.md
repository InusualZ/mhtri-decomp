---
id: 434
title: Retail adds 1 in the loop compare: write i < count + 1
status: works
problem: Retail adds 1 to the bound inside the loop compare; ours precomputes an end value.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 434. Retail adds 1 in the loop compare: write i < count + 1

**Problem.** Retail adds 1 to the bound inside the loop compare; ours precomputes an end value.

**Why it happens.** The expression written in the condition is evaluated there.

**How to work it.** `s32 count = n; for (i = 1; i < count + 1; i++)`.

**Result.** `equip_defense_get` 95.75 -> 100 %.

**Example.**

```
for (i = 1; i < count + 1; i++)
```
