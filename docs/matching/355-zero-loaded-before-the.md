---
id: 355
title: A zero loaded before the index shift of a store: form the element's address first
status: works
problem: `li rN,0` for a store sits right after a call, before the index shift, where retail loads the zero after it
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 355. A zero loaded before the index shift of a store: form the element's address first

**Problem.** `rows[index].kind = 0` on a table returned by a call differs only in where the zero is loaded: ours right after the call, retail
after the index has been scaled.

**Why it happens.** Written as one store, the value and the address are evaluated in the same statement and the constant is placed first. A
separate statement for the address puts its shift ahead of the constant.

**How to work it.** Name the element, not the table: `T* e = &table()[index]; e->field = 0;`. A local for the table base alone does not change the order.

**Result.** menu/menu_row `menu_row_clear`: 85.67 -> 100 % (60 B), after five other spellings, scheduling off and lower optimisation levels
had given the same stream.

**Example.**

```cpp
MenuRowData* row = &userdata_item_rows_get()[index];
row->kind = 0;
```
