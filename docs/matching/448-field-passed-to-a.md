---
id: 448
title: A field passed to a call is loaded before the other arguments: copy it into a named local first
status: works
problem: Retail loads a float field before it sets up the integer arguments of a call, ours loads it last, and the callee's parameter order is already right
tags: [source-shape, allocator]
applies: []
demo: 
---

# 448. A field passed to a call is loaded before the other arguments: copy it into a named local first

**Problem.** Retail reads the field that fills a float argument before the `li`/`mr`/address setup of the other
arguments; ours reads it just before the `bl`.

**Why it happens.** A field read written in the argument list is materialised in parameter order. A read in its own
statement happens first.

**How to work it.** Check the callee's declaration first (idea 178). If it is right, copy the field into a named local
in the statement before the call, and reuse the local for the sibling call.

**Result.** `stage/stg_w` `stage_part_break`: `degrees` for the two koware points, 94.80 -> 97.03 % (696 B against 700 B,
unchanged).

**Example.**

```c
f32 degrees = p[0].degrees;
eft028_set_koware(1, &kpos, w->areano, degrees);
```
