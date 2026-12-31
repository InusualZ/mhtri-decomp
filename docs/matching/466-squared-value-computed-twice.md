---
id: 466
title: A squared value computed twice from a call is one expression, not a local per factor
status: works
problem: A distance compared against a scaled reach squared (the scale call made twice) swaps two saved FPRs (f30/f31) with the reach local; every declaration order measures the same
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 466. A squared value computed twice from a call is one expression, not a local per factor

**Problem.** Retail compares a squared distance against `k * scale(self)` squared and calls `scale` twice (the source
squared the product in one expression, probably through a square macro). Written with a local for the first factor
(`limit = k * scale(self); other = k * scale(self); if (dist < other * limit)`), the instructions match but the
distance and the first factor swap f30 and f31, and no order of the locals moves them.

**Why it happens.** A named local is coloured as a user variable ahead of the expression temporaries; in retail the
first factor is an expression temporary that lives across the second call, so `dist` (the named local) takes the
higher-numbered register first.

**How to work it.** Write the comparison as one expression with both calls,
`dist < (k * scale(self)) * (k * scale(self))`, and drop the factor locals.

**Result.** enemy/em001_prog `em001_target_range_ck` 99.76 -> 100 %; no other row of the unit moved.

**Example.**

```cpp
dist = calcDistanceSqXZ(&a, &target->pos);
if (dist < (lbl_8079709C * get_em_chg_scale(self)) * (lbl_8079709C * get_em_chg_scale(self))) {
    return 1;
}
```

## Two inline helpers can separate live floating-point values

In `ef_billboard_normal_quad`, the rolled position and both diagonals
use the same scaled basis. Changing scalar declaration order in the
caller left nine different words. Computing the position in its own
inline helper gives the y offset f31. A second helper for both diagonals
restores the later products, but passing the first product from the
caller still swaps f22 and f23.

Keep all eight products in the diagonal helper. Declare the temporaries
from h through b, then initialize a at its multiplication. This puts
the first two products in f22 and f23 respectively. Verify the other
branch as well because the paired-single operations share registers
with this code. All 1,288 bytes and 36 relocations match.
