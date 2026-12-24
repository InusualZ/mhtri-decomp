---
id: 417
title: Both range tests before either block: if/else whose inner arms break ahead of a shared tail
status: works
problem: Retail tests two ranges before either block, or lays the default arm after the range arm; if/else-if and switch spellings reorder or lengthen the code.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 417. Both range tests before either block: if/else whose inner arms break ahead of a shared tail

**Problem.** Retail tests two ranges before either block, or lays the default arm after the range arm; if/else-if and switch spellings reorder or lengthen the code.

**Why it happens.** The block layout follows the source order of the arms; a `break` inside each arm lets one last arm sit after both.

**How to work it.** Inside the case write `if (!range) { if (a) { X; break; } } else { Y; break; } Z; break;`.

**Result.** enemy/em032 `em032_act10_se_play` 99.93 -> 100 %, `em032_act11_se_play` 99.87 -> 100 %, `em032_act0_idle` 97.42 -> 100 %, `em032_act0_idle_swim` 97.57 -> 100 %. A switch on the byte measured 89-91 %.

**Example.**

```
if (!in_range) { if (flag) { x(); break; } } else { y(); break; } z(); break;
```
