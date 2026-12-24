---
id: 425
title: slwi where retail has clrlslwi under an O1 scope: the scope is scheduling 603
status: works
problem: A scoped `optimization_level 1` gives retail's load order but drops the zero extension of a `u8` index (`slwi` against `clrlslwi`).
tags: [pragma]
applies: [Wii/1.3]
demo: 
---

# 425. slwi where retail has clrlslwi under an O1 scope: the scope is scheduling 603

**Problem.** A scoped `optimization_level 1` gives retail's load order but drops the zero extension of a `u8` index (`slwi` against `clrlslwi`).

**Why it happens.** Level 1 changes more than the schedule.

**How to work it.** Scope `#pragma scheduling 603` (push/pop) instead of the optimisation level.

**Result.** WPAD `wpadReportButtons` 97.39 -> 100 %. `wpadReportButtonsAccel` measured 89.97 % and stays on O1.

**Example.**

```
#pragma push
#pragma scheduling 603
...
#pragma pop
```
