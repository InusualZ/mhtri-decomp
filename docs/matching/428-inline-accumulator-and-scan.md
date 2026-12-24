---
id: 428
title: An mr after the first term or a missing induction copy: the loop is an inline helper
status: works
problem: Eight open-coded guarded adds load the first weight straight into the total where retail loads through r0 and `mr`s; an indexed scan lacks retail's `mr r6,r3`; `p = arr + i` swaps two saved registers.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 428. An mr after the first term or a missing induction copy: the loop is an inline helper

**Problem.** Eight open-coded guarded adds load the first weight straight into the total where retail loads through r0 and `mr`s; an indexed scan lacks retail's `mr r6,r3`; `p = arr + i` swaps two saved registers.

**Why it happens.** An inlined helper's accumulator is returned into the caller's variable, and its locals are temporaries coloured after the caller's.

**How to work it.** Write the sum as `static inline s32 total(const K*)` with a loop the compiler unrolls, the scan as a helper that walks a pointer, and the placement as `T* p = s->arr; p += i; return p;`.

**Result.** `em_roster_spare_draw` 97.00 -> 99.40 % with all three.

**Example.**

```
static inline T* at(S* s, s32 i) { T* p = s->arr; p += i; return p; }
```
