---
id: 354
title: A default value returned by li and a conditional blr: nest the not-equal arm and return the first case last
status: works
problem: Retail returns a default with `li r3,N; bnelr` where a switch or if-chain emits a branch and a `blr` per case, 8 B longer
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 354. A default value returned by li and a conditional blr: nest the not-equal arm and return the first case last

**Problem.** A three-way value lookup on a `u8` is 40 B in retail: signed compares, the default folded into `li; bnelr`, and the first
case's return at the end. A `switch` or a flat if-chain gives 48 B with a separate return block per case.

**Why it happens.** Measured on Wii/1.3: the layout follows the nesting and order of the returns. When the not-equal arm holds both other results, its
default sits directly before the inner test and becomes the conditional return. The signed compares come from the `s32` local.

**How to work it.** Copy the `u8` into an `s32`, test `!= first` with the other two results inside, and return the first case's value last.

**Result.** ai/ai_npc `fn_802D77DC`: 78.8 -> 100 %. menu/menu_message `GetMenuFontColor` gained only 0.15 points from the same order: there
retail keeps the unconditional `blr`, which this does not give.

**Example.**

```cpp
s32 k = slot;
if (k != 1) {
    if (k == 2) return 0x46;
    return 0x1E;          /* li r3,0x1e; bnelr */
}
return 0x32;
```
