---
id: 365
title: The loads of a three-term sum follow the grouping of its terms: try the parenthesisations, not only the order
status: works
problem: `a + (b + c)` with two memory operands loads them in another order than retail, and swapping operands inside one grouping does not help
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 365. The loads of a three-term sum follow the grouping of its terms: try the parenthesisations, not only the order

**Problem.** A centre coordinate is the sum of a halved width, an offset and a position. The only differences are the order of the three
loads and the registers that follow from it.

**Why it happens.** Operands are loaded in the order of the expression tree, so `a + (b + c)`, `(a + b) + c` and `c + (a + b)` give
different orders even though the adds are the same.

**How to work it.** Read retail's load order and write the terms in that order, then try the groupings (`tryvar` takes them as one
spec). Locals for the terms are worse here.

**Result.** lobby/fn_80212810 `lb_text_center_print`: 93.06 -> 100 %.

**Example.**

```cpp
y = (spr.height >> 1) + (ofs->y + spr.pos.y);   /* not: spr.pos.y + ((spr.height >> 1) + ofs->y) */
```
