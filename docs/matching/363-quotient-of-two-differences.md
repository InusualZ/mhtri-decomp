---
id: 363
title: A quotient of two differences loads the wrong object first: write both through the type's inline accessor
status: works
problem: `(a.right - a.left) / (b.right - b.left)` loads the fields of `a` first where retail loads those of `b`
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 363. A quotient of two differences loads the wrong object first: write both through the type's inline accessor

**Problem.** An aspect ratio is the quotient of two rectangle widths. The first difference is which rectangle's edges are loaded
first: ours loads the numerator's, retail the denominator's. It can be mistaken for two exchanged stack slots.

**Why it happens.** Measured on Wii/1.3: with the subtractions written out, the numerator is loaded first; with both widths coming from
an inline member function, the denominator is.

**How to work it.** When the type has an accessor for the value (`GetWidth()`, `GetHeight()`), use it instead of the field
arithmetic. Width locals are not equivalent: they cost about 51 B in either order.

**Result.** homebutton/hbm_value `HbmPaneManager::setWideScreen`: 99.55 -> 100 %.

**Example.**

```cpp
scale.x = wide.GetWidth() / standard.GetWidth();
/* not: (wide.right - wide.left) / (standard.right - standard.left) */
```
