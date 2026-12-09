---
id: 333
title: Separate a declaration from its assignment to order loads and registers
status: works
problem: Reordering initialized locals moves entry loads toward retail or improves register allocation, and the same order cannot produce both.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo:
related: [63, 244]
---

# 333. Separate a declaration from its assignment to order loads and registers

**Problem.** Reordering a block of initialized locals changes both their evaluation order and the register
allocator's candidate order. The best declaration order can still interleave two loads that retail groups
together.

**Why it happens.** The declaration makes the local available to the allocator in source order. Its assignment
sets an independent evaluation point. Keeping the two operations in a single declaration ties their ordering
together.

**How to work it.** Hold initializer dependencies and side effects fixed. Compare promising declaration orders
and, separately, the order of the independent assignments. When a split wins, put the initializers back on the
declarations that can keep them and re-measure the smaller edit.

**Result.** `updateNetworkPatControl` went from 98.35785 to 98.42611 with a reorder of its initialized locals.
The winning split raised it to 98.46376 with the compiled size still 11,404 B. Retail loads the menu and dialog
from the work record in that order before forming the `Psw` address. The candidate now emits those two loads in
retail order, puts the menu in r26 and puts the combined button mask in r27. All 224 sibling scores stayed stable.

**Example.**

```cpp
u16 held;
NetListMenu* menu = work->list_0xBF34;
NetDialog* dialog = work->dialog_0xBF30;
u16 pressed = Psw[0].button_0x2C0.pressed_0x04;

held = Psw[0].button_0x2C0.held_0x14 | pressed;
```
