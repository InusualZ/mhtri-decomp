---
id: 465
title: A 0/1 flag whose srwi temporary colours ahead of the other locals is a bool local
status: works
problem: Two 0/1 flags computed up front (`x == 2`, `y != 0`) swap their saved registers; regsim's only exact plan declares the flag's `srwi` temporary as a local of its own
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 465. A 0/1 flag whose srwi temporary colours ahead of the other locals is a bool local

**Problem.** A function computes two flags at its top (`u32 pad_ok = slot->mode == 2; u32 any = log->count != 0;`) and
tests them after several calls. Retail keeps them in r29/r28, ours in r28/r29; nothing else differs. `mt.py regsim run`
reproduces the dump and its only exact plans add a declaration for a backend temporary first seen as
`rlwinm rN,rM,1,0x1f,0x1f` (the `srwi 31` of `x != 0`).

**Why it happens.** With an integer flag the `!= 0` value is a backend temporary that the flag's copy coalesces into, so
the flag colours where the temporary sits in the select order rather than in declaration order. A `bool` local is
written by the comparison directly and is coloured as the named local it is.

**How to work it.** When regsim asks for a local in place of a comparison's `srwi`/`cntlzw` temporary, type that flag
`bool` (only for a flag that holds the comparison's 0/1; the later `== 1` tests read the same). A one-use copy local is
not the answer.

**Result.** enemy/em_prog_support `chat_log_page_draw` 99.81 -> 100 % (`bool any`),
no other row of the unit moved.

**Example.**

```cpp
u32 pad_ok = slot->field_0x00F == 2;
bool any = log->count_0x05 != 0;      /* u32: the srwi temporary takes pad_ok's register */
```
