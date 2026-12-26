---
id: 456
title: fmuls const,call-result with the operands swapped: call inside the expression instead of through a local
status: works
problem: Retail has fmuls f0,f31 and ours fmuls f31,f0 where one factor is a call result kept in a local
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 456. fmuls const,call-result with the operands swapped: call inside the expression instead of through a local

**Problem.** Retail has fmuls f0,f31 and ours fmuls f31,f0 where one factor is a call result kept in a local.

**Why it happens.** A local holding the call result changes which operand MWCC numbers first.

**How to work it.** Drop the local and write the call inside the expression.

**Result.** enemy/em001_prog `em001_act7_25` 99.95 -> 100 %.

**More cases.** `menu/menu_item_effect` `eft027_move` 99.93 -> 99.95 % (2026-12-25): an enemy radius squared as
`get(e)->r * get(e)->r`, two reads and no local, gives retail's `fmuls f28,f0,f28`. Both `radius * get(e)->r` and
`get(e)->r * radius` keep the local first.

**Example.**

```cpp
(em_fall_height_get(self) - base) * get_em_chg_scale(self)   // not: s = get_em_chg_scale(self); ... * s
```
