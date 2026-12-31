---
id: 497
title: A u32 return the callers used as u16: keep the u32 count and narrow it at the compare
status: works
problem: Declaring a callee u32 (its one true view) adds or moves a clrlwi in callers that were matched against a u16 view
tags: [source-shape, measurement]
applies: []
demo: 
---

# 497. A u32 return the callers used as u16: keep the u32 count and narrow it at the compare

**Problem.** A callee's body compiles the same for a u16 or u32 return (`lhzx`), and callers matched against a
local u16 view regress once the single owner declaration returns u32: the `clrlwi` appears right after the call
or moves, and the register numbering shifts.

**Why it happens.** With a u16 return MWCC narrows where the value is used; a cast at the call
(`(u16)f(n)`) narrows immediately after the `bl`, so the narrowing sits in a different place.

**How to work it.** Per function, try three plain forms and keep the best: a `u32` local narrowed at the use
(`u32 max = f(3); ... i < (u16)max`), a `u16` local with no cast (`u16 max = f(3);`), or a `(u16)f(n)` cast at
the call (field stores). Generate the forms per site and measure each function; most loops want the first.

**Result.** `get_move_work_max` (owner ruling 2026-12-30, one u32 view): the declaration alone regressed 61
functions (99.891136 -> 99.88151 overall); per-site forms recovered all 61 to their baseline (em_common x29,
cockpit_quest x11, em018 x5, eft_res, system_core, snd_bank_loader, arenatask, em004/006/007/009/030/034,
em_kind, fn_80138074, move_work_update).

**Example.**

```
u32 max = get_move_work_max(3);
for (u16 i = 0; i < (u16)max; i++) { ... }
```
