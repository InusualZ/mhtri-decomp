---
id: 444
title: A row whose only differences are branch targets and registers can hide a misplaced block: compare the targets
status: works
problem: A high row shows ARG-only differences, among them branches whose targets are different instructions.
tags: [source-shape, measurement]
applies: []
demo: 
---

# 444. A row whose only differences are branch targets and registers can hide a misplaced block: compare the targets

**Problem.** The listing marks a branch as `ARG`, the same kind as a register swap, so a `b` that lands on a
different block reads as noise.

**Why it happens.** The score is positional: a block that belongs inside one `case` but was written after the
`switch` produces the same instructions in the same order; only the branch targets differ.

**How to work it.** Map each branch target to an aligned instruction on both sides. Where the two differ, move
the block: here the code after the `switch` belonged to the `case 1` body.

**Result.** `ef/eft041` `eft041_move`: every branch target then agrees, 98.47 -> 98.57. The old source also ran
the sound switch and `eft004_set` after `case 0` and `default`, which retail does not.
`enemy/em_kind` `fn_8013CAA0`: one `beq` on the record pointer landed on the epilogue where retail's lands on the
restore block; `if (rec && test) {...} return;` was `if (rec) { if (test) {...} return; }` (a NULL record restores),
99.94 -> 100.

**Example.**

```cpp
case 1:
    ...;
    effect_set(...);   /* inside the case: case 0's break goes to the loop step */
    break;
```
