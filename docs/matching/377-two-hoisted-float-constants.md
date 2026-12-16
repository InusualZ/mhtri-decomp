---
id: 377
title: Two hoisted float constants swap registers: compare against the literal, not a local that holds it
status: works
problem: f30 and f31 are exchanged: a loop limit of 0.0f and the int-to-float constant are loaded in the other order
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 377. Two hoisted float constants swap registers: compare against the literal, not a local that holds it

**Problem.** A loop compares a float with zero and also converts an integer to float. Both constants live in saved float registers. Ours
loads them in the other order, so every use of f30 and f31 differs.

**Why it happens.** `limit = 0.0f;` is a statement before the loop, so its load comes before the constants that the compiler hoists out of
the loop by itself. A literal in the condition is hoisted with the others, in order of use.

**How to work it.** Remove the local and write the literal at the compare. Do the opposite when retail loads the limit first.

**Result.** stage/stg_w `stage_eft_strips_spawn`: 97.25 -> 100 %.

**Example.**

```cpp
limit = 0.0f; for (; strip[0] > limit; strip += 3) { ... }   /* limit f30, conversion constant f31 */
for (; strip[0] > 0.0f; strip += 3) { ... }                  /* exchanged */
```
