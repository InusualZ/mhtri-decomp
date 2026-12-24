---
id: 424
title: beq; add; blr; li 0; blr where ours hoists the add: a pointer base and a return in both arms
status: works
problem: Retail has `beq; add; blr; li r3,0; blr`; ours hoists the add above the null test and returns conditionally (`add; bnelr`).
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 424. beq; add; blr; li 0; blr where ours hoists the add: a pointer base and a return in both arms

**Problem.** Retail has `beq; add; blr; li r3,0; blr`; ours hoists the add above the null test and returns conditionally (`add; bnelr`).

**Why it happens.** An integer base lets the sum be hoisted; a pointer base with a return in each arm keeps it in its arm.

**How to work it.** `u8* addr = (u8*)*base; if (offset != 0) return addr + offset; else return 0;`.

**Result.** lobby/lb_equip_page `res_ofs_ptr_get` 85 -> 100 %.

**Example.**

```
u8* addr = (u8*)*base; if (offset != 0) return addr + offset; else return 0;
```
