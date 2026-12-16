---
id: 374
title: Same size and same instructions, only branch displacements differ: a statement sits on the wrong side of the branch
status: works
problem: 99.8 %+, equal size, every instruction equal, but one or two branches show another displacement
tags: [source-shape, measurement]
applies: [any]
demo: 
---

# 374. Same size and same instructions, only branch displacements differ: a statement sits on the wrong side of the branch

**Problem.** The row reads 99.8 % or more and the listing looks equal. One or two branches have another displacement. It is easy to take
this for a side effect of something elsewhere in the unit, and to leave it as a residual.

**Why it happens.** A displacement inside a function does not depend on the rest of the unit. If the instruction lists are equal, another
displacement means that the branch goes to another instruction: the program does something else.

**How to work it.** Map both targets to instruction indexes. The instructions between the two targets are the ones that one version skips and
the other runs. Move that statement in or out of the guarded block.

**Result.** ef/eft016 `fn_8010C7B8` 99.88 -> 100 %: the timer reset runs for every mode, not only in the last case. sound/fn_800D7F54
`se_req_pos_ps` 99.88 -> 100 %: the bank test belongs inside the positional block.

ef/fn_8010BDE4 `fn_8010C0E0` 99.95 -> 100 %: the model update runs every frame, and only the timer reset and the state step are under
`if (timer <= 0)`; ours had the whole body inside the test.

**Example.**

```cpp
switch (mode) { case 1: a(); break; case 2: b(); timer = 0; break; }   /* ours: case 1 skips the reset */
switch (mode) { case 1: a(); break; case 2: b(); break; } timer = 0;   /* retail's branch lands on the reset */
```
