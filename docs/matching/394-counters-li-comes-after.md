---
id: 394
title: The counter's li comes after the bound's load: read the bound into a local before the for
status: works
problem: `li i,0` stands before the load of the loop bound in ours and after it in retail
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 394. The counter's li comes after the bound's load: read the bound into a local before the for

**Problem.** A loop runs to a count that is read from a record. Retail loads the count first and then sets the counter to zero.

**Why it happens.** `for (i = 0; i < rec->count; i++)` sets the counter before the first test reads the count. A local that holds the count
is set in an earlier statement.

**How to work it.** Read the bound into a local before the `for`. Do this only when the loop does not read the bound again in retail.

**Result.** menu/menu_row `place_list_overlap_find`: 94.17 -> 97.50 %. enemy/em_common `em_nearest_area_get` (`s8 count = set->count;` before the parts pointer, the shape of its sibling `em_special_part_get`; retail loads the byte early and sign-extends it just before the loop, which an `s32` local in the `for` header does not give): 96.89 -> 100 %.

**Example.**

```cpp
for (i = 0; i < slot->count; i++, rec++) { }
count = slot->count; for (i = 0; i < count; i++, rec++) { }
```
