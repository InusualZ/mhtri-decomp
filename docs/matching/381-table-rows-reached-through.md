---
id: 381
title: Table rows reached through separate sums: index a flat element table with i*K+k, not an array of structs
status: works
problem: A loop reads K values of each table row; the address arithmetic for the values after the first differs
tags: [source-shape, data]
applies: [Wii/1.3]
demo: 
---

# 381. Table rows reached through separate sums: index a flat element table with i*K+k, not an array of structs

**Problem.** A loop draws or copies the K values of row `i`. Retail works out the index of each value, ours works out the row's address and
uses constant offsets.

**Why it happens.** With an array of structs, the compiler scales `i` by the row size once and puts the member's offset in the load. With
a flat table, `i * K + k` is an index of its own for each value.

**How to work it.** Declare the table as an array of its element type and write `table[i * K + k]`. Declare it `const` when it lies in a
read-only section.

**Result.** ef/eft050 `lb_s13_status_skills_draw`: 95.64 -> 100 %, together with the hold counts read as `(rows + slot)[4]`.

**Example.**

```cpp
draw(rows[i].icons[1], pos);   /* array of structs */
draw(icons[i * 3 + 1], pos);   /* flat table */
```
