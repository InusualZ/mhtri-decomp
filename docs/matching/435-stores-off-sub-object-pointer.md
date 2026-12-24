---
id: 435
title: Later members stored at small offsets from the pointer passed to a call are one member struct
status: works
problem: Retail stores later values at small offsets from the pointer it passed to a call; ours stores through `self`.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 435. Later members stored at small offsets from the pointer passed to a call are one member struct

**Problem.** Retail stores later values at small offsets from the pointer it passed to a call; ours stores through `self`.

**Why it happens.** The source held a pointer to a member struct.

**How to work it.** Declare the struct and take `T* p = &self->member;`.

**Result.** `fn_8020623C` (three fields, `LbNpcOrbit`) 98.71 -> 100 %.

**Example.**

```
LbNpcOrbit* orbit = &self->orbit; get_centre(&orbit->centre); orbit->angle = a;
```
