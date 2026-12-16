---
id: 357
title: A u16 parameter masked after the u16 call result it is compared with: name the result in a u16 local
status: works
problem: The two `clrlwi` of a bounds test come in the opposite order: ours narrows the call's result before the parameter
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 357. A u16 parameter masked after the u16 call result it is compared with: name the result in a u16 local

**Problem.** `if (index >= capacity())` with a `u16` parameter and a `u16` call result: retail masks the index first, ours the result.

**Why it happens.** With the call inside the test, its result is narrowed as the last step of evaluating that operand, before the parameter is read for
the compare. Stored in a `u16` local first, both are narrowed at the compare, in operand order.

**How to work it.** Assign the call to a `u16` local and compare with that. Idea 168 is the opposite case, where the result must stay wide in an `s32`.

**Result.** userdata_item `userdata_equip_box_rec_get`: 98.64 -> 100 %. `userdata_equip_box_set` in the same unit already used the local;
swapping the operands of the test makes the row worse.

**Example.**

```cpp
u16 cap = userdata_box_capacity(userdata_block());
if (index >= cap) return NULL;
```
