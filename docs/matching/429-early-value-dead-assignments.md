---
id: 429
title: A value retail computes before a run of constant stores: keep it in a local and turn dead-assignment elimination off
status: works
problem: Retail has `lbz; slwi r4` ahead of several constant stores; ours computes it next to its own store.
tags: [pragma]
applies: [Wii/1.3]
demo: 
---

# 429. A value retail computes before a run of constant stores: keep it in a local and turn dead-assignment elimination off

**Problem.** Retail has `lbz; slwi r4` ahead of several constant stores; ours computes it next to its own store.

**Why it happens.** The dead-assignment pass folds the single-use local into the store.

**How to work it.** Assign the local before the stores (`area = p->x << 24;`) under a scoped `#pragma opt_dead_assignments off`.

**Result.** `installCommunityCallback` 95.40 -> 100 %, `sendProfileHead` 93.52 -> 98.40 % (the rest is register numbering).

**Example.**

```
#pragma opt_dead_assignments off
```
