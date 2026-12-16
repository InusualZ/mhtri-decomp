---
id: 383
title: Retail tests both the bound and one value of a range: leave through two separate early returns
status: works
problem: Retail has `cmplwi 3; bgt; beq`, ours has the single test `cmplwi 2; bgt`
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 383. Retail tests both the bound and one value of a range: leave through two separate early returns

**Problem.** A value must be below the last one of its range. Retail compares it with that last value and branches twice, ours compares
once with the value below.

**Why it happens.** `x <= 3 && x != 3` is one condition, and the compiler reduces it to `x <= 2`. Two statements that each leave the
function are not joined, but they share one compare.

**How to work it.** Write one early return for each branch. A constant-first bound (ideas 100 and 117), `x < 4`, nested tests and a switch
are all reduced like the single condition.

**Result.** lobby/lb_quest_screen `quest_net_kill_apply`: 99.35 -> 100 %.

**Example.**

```cpp
if (element <= 3 && element != 3) { body(); }                     /* cmplwi 2; bgt */
if (element > 3) { return; } if (element == 3) { return; } body(); /* cmplwi 3; bgt; beq */
```
