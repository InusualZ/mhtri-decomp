---
id: 506
title: A composite inner index puts the index first in a 2-D row add: a table at an odd offset is a 1-based [k - 1] row
status: works
problem: A `t[i][k]` element address differs only in the second add - retail `add rD,rK,rRow`, ours `add rD,rRow,rK` - and the table sits at an odd field offset.
tags: [source-shape, data]
applies: [Wii/1.3]
demo: 
related: [167, 433]
---

# 506. A composite inner index puts the index first in a 2-D row add: a table at an odd offset is a 1-based [k - 1] row

**Problem.** `work->counts[id][value]++` compiles to retail's instructions except `add r5,r0,r4` (row, value) where
retail has `add r5,r4,r0` (value, row). The field sat at `+0x6803`, one byte before a 4-aligned run.

**Why it happens.** MWCC emits `ptr + leaf` with the pointer first, but an integer sum with the simpler operand first.
A plain register index (`[value]`, any cast of it, `value[row]`, a row pointer or reference, a row struct) stays a leaf
and the pointer leads; an index expression such as `value - 1` is an integer node, so the index leads and the constant
folds into the displacement (`lbz r3,0x6803(r5)` either way).

**How to work it.** When retail adds the inner index first and the table starts at an odd offset, check whether the
table really starts one (or a few) bytes later and is indexed `[k - 1]`: its end should meet the next field exactly and
its users should skip index 0. Move the field, re-index every user (constant indices drop by one) and measure every
unit that includes the header.

**Result.** `lobby/lb_quest_screen` (Wii/1.3, -O3): `quest_arena_need_add` 99.70 -> 100. The part table moved from
`+0x6803` to `+0x6804` (41 rows of 8 end at `key_bits_0x694C`; `quest_arena_need_get` skips kind 0), which also
raised `quest/quest_entry`'s `quest_arena_need_get` 99.00 -> 99.17, everything else unchanged.

**Example.**

```
work->part_counts_0x6804[id][value - 1]++;   /* add r5,value,row - retail */
work->part_counts_0x6803[id][value]++;       /* add r5,row,value */
```
