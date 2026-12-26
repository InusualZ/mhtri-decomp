---
id: 467
title: A flag plus a constant whose sum colours ahead of a CSE temporary is a ternary between the two constants
status: works
problem: `kind = (f() == 1) + 4` emits retail's `subi; cntlzw; srwi; addi 4`, but the saved registers of the sum, a pointer and a CSE'd index product are permuted (r27..r29)
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [240, 459]
---

# 467. A flag plus a constant whose sum colours ahead of a CSE temporary is a ternary between the two constants

**Problem.** A local initialised from a comparison plus a constant (`s32 kind = (ck(w) == 1) + 4;`) emits the same
instructions as retail, but three saved registers are permuted: the sum, the pointer returned by the call before it and
a frontend CSE temporary (`body * 64`, `@NNNN` in the regsim dump). No declaration order reaches retail: regsim's
plans all ask for an extra local.

**Why it happens.** In the sum form the `+ 4` is folded into the comparison's backend temporary and the named local is
coalesced into it, so it is coloured where that temporary sits. A ternary between the two constants lowers to the same
`cntlzw`/`srwi`/`addi` sequence but is assigned to the named local, which then colours in declaration order.

**How to work it.** Write `cond ? K + 1 : K` for a flag that selects between consecutive constants and is assigned to a
local (idea 240 decodes which constants a `subfc`/`subfe` form means; idea 465 is the `bool` spelling of a plain flag).

**Result.** stage/stg_w `stage_part_bodies_set` 99.57 -> 100 % (`s32 kind = stage_map_kind_loadable_ck(w) == 1 ? 5 : 4;`);
`u8`/`u32` kinds, split initialisations and declaration orders measured equal or lower; no other row of the unit moved.

**Example.**

```cpp
s32 kind = stage_map_kind_loadable_ck(w) == 1 ? 5 : 4;   /* not: (stage_map_kind_loadable_ck(w) == 1) + 4 */
```
