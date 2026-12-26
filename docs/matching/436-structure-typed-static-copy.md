---
id: 436
title: A structure-typed static copy buffer lets MWCC fold a ring count to a subtraction; a byte array keeps (0 - b) + a
status: works
problem: a target `subfic`+`add` where ours has `subf` in an inlined ring-full check
tags: [source-shape, data]
applies: []
demo: 
---

# 436. A structure-typed static copy buffer lets MWCC fold a ring count to a subtraction; a byte array keeps (0 - b) + a

**Problem.** The target forms `queued - issued` in the wrapped branch as `(0 - issued) + queued` (`subfic`+`add`); ours emits one `subf`, four bytes short per check.

**Why it happens.** The wrapped branch is written `0xffffffff - issued + queued + 1`. Whether MWCC reassociates it to `queued - issued` depends on what else the function stores through: with a `memcpy` into a structure-typed file static it folds, with the same memory declared as an aligned byte array (the pointer cast to the structure) it does not.

**How to work it.** Compile a public reconstruction that matches, cut the file down to the one function, then move its declarations toward ours one at a time. Declare the copy buffer as `static u8 buf[0x40] __attribute__((aligned(32)));` and write the count as an expression macro tested directly.

**Result.** `IPC/ipcclt`: `IOS_IoctlvReboot` 97.46 -> 100 with both changes, unit 25/25, flipped, main.dol OK.

**Example.**

```
#define IPC_RING_COUNT(a, b) ((a) < (b)) ? ((u32)0xffffffff - (b) + (a) + 1) : ((a) - (b))
static u8 __rebootBuffer[0x40] __attribute__((aligned(32)));
```
