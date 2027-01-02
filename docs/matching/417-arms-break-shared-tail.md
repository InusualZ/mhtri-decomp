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

In updateMessagePool, step 2 has two failure paths that free the same pool
entry. Keep the breaks in the two arms that advance to steps 5 and 6.
Let the failures reach one freePoolEntry call and one break. This removes
eight bytes. Retest any scoped optimizer settings after merging the paths.
Restoring the default lifetimes pass raised the score from 94.3292% to
94.4637% at 5,704 bytes. The step 1 dispatch still has a duplicate check.

On the success path, inspect the callee before allowing fall-through.
`freePoolEntry` clears the entire 32-byte entry, including the state
tested by the following arms. Breaking at that call keeps the same
call sequence and raises the score to 94.5472% at 5,708 bytes.
