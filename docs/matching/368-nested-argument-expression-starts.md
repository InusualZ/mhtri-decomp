---
id: 368
title: A nested argument expression starts after the other arguments' narrowing: do its first step in a statement
status: works
problem: `f(id, -(-x))`-like arguments: retail has the first `neg`/`extsh` ahead of the `clrlwi` of another argument, ours after it
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 368. A nested argument expression starts after the other arguments' narrowing: do its first step in a statement

**Problem.** An argument needs two steps. Retail computes the first one before it narrows the other argument; ours
keeps both steps together, after the narrowing.

**Why it happens.** Everything inside the call belongs to the argument setup, which goes by parameter order. A separate statement is
finished before the setup starts.

**How to work it.** Assign the first step to the parameter itself and leave the second step in the call. A new named local compiles
the same as the nested form here.

**Result.** userdata_item `userdata_item_consume`: 96.88 -> 100 %.

**Example.**

```cpp
delta = -delta;
rest = item_box_take(id, -delta);      /* not: item_box_take(id, -(s16)-delta) */
```
