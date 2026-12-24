---
id: 426
title: Retail forms address A first and loads B first: opt_propagation off
status: works
problem: Retail forms the address of the previous record first and loads the current one first; ours does both in one order.
tags: [pragma, source-shape]
applies: [Wii/1.3]
demo: 
---

# 426. Retail forms address A first and loads B first: opt_propagation off

**Problem.** Retail forms the address of the previous record first and loads the current one first; ours does both in one order.

**Why it happens.** With propagation on, the pointer locals dissolve into the loads.

**How to work it.** `prev = ...; cur = ...; d = cur->y - prev->y;` under a scoped `#pragma opt_propagation off`.

**Result.** mh3_pad `pad_acc_y_delta` and `pad_fs_acc_y_delta` 99.6 -> 100 %.

**Example.**

```
#pragma opt_propagation off
```
