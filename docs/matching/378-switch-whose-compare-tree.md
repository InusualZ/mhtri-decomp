---
id: 378
title: A switch whose compare tree has one blt more than ours: list the cases that do nothing
status: works
problem: Retail's switch tree tests a bound with an extra `blt` (4 bytes more); the bodies are equal
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 378. A switch whose compare tree has one blt more than ours: list the cases that do nothing

**Problem.** Every body of the switch matches, but retail's compare tree has one more branch. Ours is 4 bytes shorter.

**Why it happens.** The source lists values that do nothing, with an empty `break`. They widen a run of neighbouring cases, so the
compiler tests the run's lower bound too. A value left to the missing `default` has no such effect.

**How to work it.** Read the bounds in retail's tree. Look for neighbours of the handled values that another handler, such as the base
class, deals with. Add them as empty cases beside the handled one.

**Result.** homebutton/hbm_anim_record `HbmAnimPanel::onPaneEvent`: 98.77 -> 99.75 %, 404 -> 408 bytes, which is retail's size. The base
class handles the keys 25 and 26.

**Example.**

```cpp
switch (key) { case 24: close(); break; }                        /* one value */
switch (key) { case 26: case 25: break; case 24: close(); break; }  /* a run, with its bound test */
```
