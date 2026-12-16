---
id: 362
title: Only one of two loops re-reads its value: turn common subexpressions off and hold the other loop's value in a local
status: works
problem: Retail loads `*p` again in the body of one loop, but not in another loop of the same function; ours loads it once in both
tags: [pragma, source-shape]
applies: [Wii/1.3]
demo: 
---

# 362. Only one of two loops re-reads its value: turn common subexpressions off and hold the other loop's value in a local

**Problem.** A loop tests `*row` and then uses it. Retail loads it twice in the second loop of the function and once in the first.
By default both loops load once, and with `#pragma opt_common_subs off` both load twice.

**Why it happens.** The pragma covers the whole function, so it cannot separate the two loops.

**How to work it.** Scope `#pragma opt_common_subs off` to the function and, in the loop that must load once, assign the value to a
local in the loop condition.

**Result.** ai/ai_npc `fn_802D3398`: 98.09 -> 100 %. The pragma alone was 4 B too long, and the local alone changed nothing.

**Example.**

```cpp
while ((weight = *walk) != 0xFFFF) {    /* one load */
    total += weight;
    walk += 2;
}
```
