---
id: 396
title: The sign extension of an s8 field in a byte sum is missing: mask the sum with 0xFF instead of casting it to u8
status: works
problem: Retail has `lbz; extsb; addi; clrlwi`, ours has no `extsb`
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 396. The sign extension of an s8 field in a byte sum is missing: mask the sum with 0xFF instead of casting it to u8

**Problem.** A signed byte field plus a constant is stored as a byte. Retail extends the field's sign first, although the result does not
need it.

**Why it happens.** A cast to `u8` tells the compiler that only the low byte counts, so it drops the extension of the operand. A mask with
0xFF is an operation on the whole `int`, and the operand keeps its promotion.

**How to work it.** Replace `(u8)(field + k)` by `(field + k) & 0xFF`. Do it also inside a larger expression, for example under a shift.

**Result.** Pl/pl_act `talisman_roll`: 98.69 -> 100 %, at retail's size.

**Example.**

```cpp
level = (u8)(row->points + 10);    /* lbz; addi; clrlwi */
level = (row->points + 10) & 0xFF; /* lbz; extsb; addi; clrlwi */
```

**Narrow in a second statement.** `flfntColorPuts` (font/flfnt, 95.91 -> 99.30 %, retail's size): `(u8)` around a sum of two `char`
digits dropped both `extsb`. `color = mark[3] - '0' + (mark[2] - '0') * 10; color = (u8)color;` keeps them (idea 395).
