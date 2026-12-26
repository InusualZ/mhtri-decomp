---
id: 437
title: Comparing integer bounds as const void* keeps two range compares apart without a pragma
status: works
problem: two compares in the target merge into one `subis`/`subi` range check in ours
tags: [source-shape]
applies: []
demo: 
---

# 437. Comparing integer bounds as const void* keeps two range compares apart without a pragma

**Problem.** `a >= 0x10000000 && a < 0x1C000000` on a `u32` becomes a single subtract-and-compare; the target keeps both compares.

**Why it happens.** MWCC merges two integer compares of one value into one unsigned range check; it does not do so for pointer compares.

**How to work it.** Compare `(const void*)address` against `(const void*)BOUND`. It replaces a scoped `#pragma global_optimizer off`.

**Result.** `TRK/dolphin_trk`: pragma removed, `TRKTranslateAddress` stays 100, `TRKOverrideInterruptVectors` 97.12 -> 100.

**Example.**

```
if ((const void*)address >= (const void*)0x10000000 && (const void*)address < (const void*)0x1C000000) {
```
