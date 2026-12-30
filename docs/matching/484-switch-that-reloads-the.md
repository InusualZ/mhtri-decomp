---
id: 484
title: A switch that reloads the byte it just stored, with r0 hook stores: peephole off and u8 parameters, not a cast u32
status: works
problem: Retail's switch reads back a byte field it stored from a parameter (`lbz r3,2(r3)`) and stores function addresses through r0, where ours narrows the parameter again (`clrlwi r3,r29,24`) and stores through the `lis` register; peephole off alone adds a `clrlwi` before each byte store
tags: [source-shape, pragma]
applies: [Wii/1.3]
demo: 
related: [39, 106, 210, 423]
---

# 484. A switch that reloads the byte it just stored, with r0 hook stores: peephole off and u8 parameters, not a cast u32

**Problem.** Two symptoms in one row. The `switch (e->type)` after `e->type = (u8)a;` narrows the argument again
where retail reloads the field, and the `lis`/`addi` pair of each function-pointer store writes `addi r3` where
retail writes `addi r0`. The second one points to peephole off (idea 106). Putting peephole off over the function
fixes both, but it adds a `clrlwi` before every byte store of a `(u8)` cast parameter (+8 B), so the earlier passes
kept peephole on.

**Why it happens.** With peephole on, the pass forwards the narrowed argument into the switch and folds the hook's
`addi` into its store. Retail had peephole off, and its byte parameters were declared `u8`. A `u8` parameter is
stored as it is, while a `(u8)` cast of a `u32` parameter keeps its `clrlwi` when the peephole is off.

**How to work it.** If peephole off fixes everything except a `clrlwi` before the stores of cast parameters,
declare those parameters `u8` (an `extern "C"` signature has no mangling to contradict it) and drop the casts.
Callers that already pass `(u8)x` keep their code. Measure every caller.

**Result.** `ef/eft013_fx` `fn_80107640` 99.01 -> 100 (324 B, size equal), no row of the unit lower.
`lobby/fn_801E7530` `lb_talk_screen_open` 98.8 -> 100 (200 B): a `u8 kind` under peephole off reloads the stored byte for its test.

**Example.**

```
extern "C" _EFT013* fn_80107640(void* self, u8 a, f32 scale, u8 areano) {   /* file-wide peephole off */
    ...
    e->area_0x44 = areano;
    e->type_0x02 = a;
    switch (e->type_0x02) { ... }
```
