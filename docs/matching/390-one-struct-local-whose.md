---
id: 390
title: One struct local whose fields go to separate out-pointers is really separate locals
status: works
problem: Every stack offset around one call with several out-pointers is off by the same few bytes
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 390. One struct local whose fields go to separate out-pointers is really separate locals

**Problem.** A function passes `&rec.a`, `&rec.b` and `&rec.c` to a call that fills them, and retail's addresses do not fit that
struct's layout (here by 4 B).

**Why it happens.** The struct was chosen because the values belong together. Retail had independent locals, which are placed in
reverse declaration order and need no common layout.

**How to work it.** Replace the struct by one local per out-pointer and declare them from the highest retail slot to the lowest. Check
the size of each object the callee really writes: here the first one was a 4-byte handle, not the whole record.

**Result.** stage/stg_w `stage_area_colour_update`: 99.93 -> 100 %.

**Example.**

```cpp
u32 colour; f32 end; f32 start; s32 fog; s32 handle;
fn(&fog, 0, &colour, &end, 0, 0, &start);
```
