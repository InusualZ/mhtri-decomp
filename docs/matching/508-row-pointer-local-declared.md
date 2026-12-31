---
id: 508
title: A row-pointer local declared first is coloured after the backend temporaries: name the row read inside a table walk
status: works
problem: A nested walk of a table of row pointers swaps the volatile registers of the table cursor, the row pointer and the compared value (r5/r6/r4).
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [63, 244]
---

# 508. A row-pointer local declared first is coloured after the backend temporaries: name the row read inside a table walk

**Problem.** `if (value == tbl[t][j])` inside `for (t) for (j)` matches retail except the volatile registers of the
table cursor, the masked value and the row pointer `tbl[t]`.

**Why it happens.** Selection colours in descending virtual-register order; backend temporaries are numbered above
named locals. Retail's row pointer is coloured after the cursor and the value, which only a named local gives.

**How to work it.** Read the row into a `const T* p = tbl[t];` local (declared first so it leads the locals), then
index `p[j]`. If the unrolled inner loop then splits with a mid-row `addi`, try the inner counter's type (`u8`).

**Result.** `lobby/lb_quest_screen` (Wii/1.3, -O3): `note_value_to_slot` 98.52 -> 100 (`p` local plus `u8 j`; the
local alone moved the colours but split the row walk, 98.30).

**Example.**

```
const u16* p; s8 t; u8 index; u8 j;
for (t = 0; t < 4; t++) {
    p = note_slot_table[t];
    for (j = 0; j < 6; j++) { if (value == p[j]) return index; index++; }
}
```
