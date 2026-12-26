---
id: 455
title: A float negated in place (fneg f1,f1) is the ternary form v = v > 0 ? -v : v
status: works
problem: Retail negates a loaded float into its own register (fneg f1,f1; stfs f1) where `if (v > 0) v = -v;` negates into another one
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 455. A float negated in place (fneg f1,f1) is the ternary form v = v > 0 ? -v : v

**Problem.** Retail negates a loaded float into its own register (fneg f1,f1; stfs f1) where `if (v > 0) v = -v;` negates into another one.

**Why it happens.** The ternary makes the old and the new value one expression value.

**How to work it.** Write `v = v > 0.0f ? -v : v;`.

**Result.** enemy/fn_802F5138 `em032_act5_leap` 99.90 -> 100 %.

**Example.**

```cpp
dir.y = dir.y > 0.0f ? -dir.y : dir.y;
```
