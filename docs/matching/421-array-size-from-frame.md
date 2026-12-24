---
id: 421
title: Identical code with a larger frame: the stack array is declared bigger in retail
status: works
problem: Code is identical but retail's frame is larger than ours by a multiple of an array element, and the conversion slots start that far higher.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 421. Identical code with a larger frame: the stack array is declared bigger in retail

**Problem.** Code is identical but retail's frame is larger than ours by a multiple of an array element, and the conversion slots start that far higher.

**Why it happens.** The frame follows the declared size; a separate unused array would be dropped.

**How to work it.** Enlarge the array itself until the conversion slots line up with retail's offsets.

**Result.** hud/layout `window_frame_tex_draw` 99.92 -> 100 % (`verts[16]` -> `verts[40]`).

**Example.**

```
Vertex verts[40];
```
