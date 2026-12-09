---
id: 331
title: An explicit mask can recolor a narrowed angle
status: works
problem: A yaw sum cast to u16 and the pitch computed later occupy each other's saved registers.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo:
related: [95, 301]
---

# 331. An explicit mask can recolor a narrowed angle

**Problem.** A wrapped yaw in a `u16` local and the pitch computed afterward occupy each other's
saved registers. Both values survive calls before they reach the rotation functions.

**Why it happens.** The source narrowing and the arithmetic mask both generate a `clrlwi`. The
two expressions give MWCC different register allocations. In this function the allocation after a
cast leaves yaw in r29 and pitch in r30. After the mask, yaw lives in r30 and pitch in r29.

**How to work it.** For a value that wraps modulo 65536, express the wrapping in the calculation
with `& 0xFFFF`. Compare the register assignments at the mask and at every subsequent use.
Confirm the literal arithmetic and the function length before keeping the rewrite.

**Result.** `ef/eft018` builds `eft_light_lantern_update` at 99.99207%, up from 99.97821%, with
10,096 bytes on both sides. Nine instruction differences fell to three. The remaining `addis`,
`subi` and `clrlwi` still use r3 as scratch where retail computes the entire chain in r30. The
other function scores stayed the same.

**Example.**

```cpp
u16 angle;
// ...
angle = (source->field_0x058 + 0xC000) & 0xFFFF;
rotVecY(&offset, angle);
```
