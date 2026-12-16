---
id: 372
title: The second float product reloads its gain after the first store: compute both products into locals before storing
status: works
problem: Retail multiplies both samples before the first store; ours stores the first, then reloads the second gain
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 372. The second float product reloads its gain after the first store: compute both products into locals before storing

**Problem.** Two outputs are each `bias + input * gain`, with the gains in globals, and go out through two pointers. Retail does both
products before the first conversion store. Ours has an extra load of the second gain between them.

**Why it happens.** A store through a pointer may change the global, so a gain read after it must be loaded again.

**How to work it.** Compute both results into locals, then do the two stores.

**Result.** PMIC/pmic `PMICFilterSamples`: 94.54 -> 96.10 %, all 195 instructions equal; only float register numbers are left.

**Example.**

```c
outL = 0.5f + inputL * gainB;
outR = 0.5f + inputR * gainA;
*left = (s16)outL;
*right = (s16)outR;
```
