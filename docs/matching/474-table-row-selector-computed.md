---
id: 474
title: A table row selector computed before the loop's initialisations is a named local both table reads share
status: works
problem: retail's `li` pair initialising a loop's counters sits between a row test (`subfic/subi/or/srwi`) and its `mulli`, and the row offset register is reused by a second read of the same table; ours puts the `li` pair before the test
tags: [source-shape]
applies: [Wii/1.3]
related: [292, 381]
demo: 
---

# 474. A table row selector computed before the loop's initialisations is a named local both table reads share

**Problem.** Retail computes a row selector (`w->count != 1` as `subfic; subi; or; srwi`), then the loop's
`li sum,0; li i,0`, then `mulli r5,r0,10` for the row offset, and reuses r5 in the loop's second read of the same
table row. Ours, with the selector written inline in both table subscripts (`tbl[w->count != 1][0]` and
`tbl[w->count != 1][i][1]`), emits the `li` pair before the test.

**Why it happens.** A named local assigned by its own statement before `sum = 0` fixes the selector's evaluation
ahead of the counter initialisations; written inline in the `for` initialiser, the selector is evaluated as part of
`p`'s initialisation, after `sum`/`i`.  The local also makes the two subscripts one value, so the row offset is
formed once.

**How to work it.** When retail's counter `li`s follow a test whose result indexes a table that the loop reads twice,
hoist the test into an `s32 row = cond;` statement before the loop and index both reads with `row`.  Check that the
narrowing of the other loop operands matches first (a `u32` where retail narrows to `u16` hides the shape behind a
size change).

**Result.** `lobby/lb_quest_screen` `note_trade_open`: 96.52 % (416 B, `u32 roll`) -> 96.19 % (420 B, `u16 roll`)
-> 100 % (420 B) with the `s32 row` local; unit 99.79 -> 99.85.

**Example.**

```
row = w->slot_count_0x36 != 1;
sum = 0;
for (i = 0, p = note_bonus_kind_tbl[row][0]; i < 5; p += 2, i++) {
    sum += *p;
    if (roll < sum) {
        w->bonus_kind_0x02 = note_bonus_kind_tbl[row][i][1];
        break;
    }
}
```
