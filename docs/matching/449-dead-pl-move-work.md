---
id: 449
title: A dead pl_move_work scan colours its counter and row sum differently: opt_dead_code off
status: works
problem: A counted scan over a move-work row differs only in the order of one address add and in which register holds the dead counter
tags: [pragma, source-shape]
applies: []
demo: 
---

# 449. A dead pl_move_work scan colours its counter and row sum differently: opt_dead_code off

**Problem.** Both sides are the same size; retail forms `row base + chunk offset` in one operand order and keeps the
loop's dead counter in r7, ours the other order and r6. Row-pointer and pointer-plus-index spellings measure equal.

**Why it happens.** Not established; the pragma that moves it is the backend's `opt_dead_code`.

**How to work it.** Wrap the one function in `#pragma push` / `#pragma opt_dead_code off` / `#pragma pop` and measure
the whole unit. Record the measurement under FLAGS.

**Result.** `Pl/pl_act_step` `fn_8025FF0C` 99.60 -> 100 % (652 B either way). `fn_80260198`, the same scan in the same
unit, does not move.
