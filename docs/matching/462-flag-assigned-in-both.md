---
id: 462
title: A flag assigned in both arms of an if colours as one web: declare it in each arm
status: works
problem: A bool set in both arms of an if swaps callee-saved registers with a neighbouring local, and regsim's only exact plan names a constant temp as a separate local
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 462. A flag assigned in both arms of an if colours as one web: declare it in each arm

**Problem.** A `bool marked` is set to 1 or 0 in both arms of `if (i == 0) { ... } else { ... }` and read only inside
each arm. Retail gives the flag r24 and the neighbouring `current` r25; ours has them the other way round. regsim's
declaration-order plans stop at 6/9. Its exact plan needs a frontend temp (`li r39,1`) declared as a local between two
named ones.

**Why it happens.** One function-scope variable whose live ranges never meet across the two arms is still one named
web, numbered at its declaration. Retail's source declared the flag inside each arm, so the arms have two block locals
numbered at their own scope. The first arm's local is the temp the plan names.

**How to work it.** When regsim asks for a constant temp as a local and that constant is a flag one arm sets, move
the flag's declaration into each arm that uses it. Then re-measure the function.

**Result.** `menu/menu_item_sub` `menu_item_sub_page15_draw` 99.77 -> 100 %, which closed the unit (flipped to
Matching, `main.dol` OK). Measured 2026-12-25 with `mt.py tryvar`.

**Example.**

```cpp
if (i == 0) {
    bool marked;                 /* not one function-scope `bool marked;` */
    ...
} else {
    bool marked;
    ...
}
```
