---
id: 496
title: A .sdata object retail addresses with lis/addi is placed with __declspec(section ".sdata")
status: works
problem: Every function matches through unsized `extern` arrays, but the claimed `.sdata` is not emitted - defined after the users the objects move to `.data`, defined before them the uses become `@sda21`.
tags: [data, sections, source-shape]
applies: [Wii/1.3, lobby]
demo: 
related: [64, 87, 174]
---

# 496. A .sdata object retail addresses with lis/addi is placed with __declspec(section ".sdata")

**Problem.** A unit's code rows are all 100 % with its small tables declared `extern u8 tbl[];` (idea 64: the unsized
declaration gives retail's absolute `lis`/`addi`), but the tables sit in the unit's claimed `.sdata` and the object
emits no `.sdata`, so flipcheck refuses the flip.

**Why it happens.** MWCC decides an object's section at its definition. Defined *before* its users with a known size
of 8 bytes or less it goes to `.sdata` and every use is `@sda21`. Defined *after* users that already addressed it
absolutely, MWCC puts it in `.data` (it cannot be small data once a use assumed it is not). A function-local `static`
lands in `.sdata` but is addressed `@sda21` and named `@LOCAL@...`; `#pragma section RW ".sdata" ".sdata"` before the
definition leaves it in `.data`. Only an explicit placement on the definition, `__declspec(section ".sdata")`, keeps
the absolute uses and puts the object in `.sdata`.

**How to work it.** The owner approved this placement for game code on 2026-12-30 (`lobby/lb_barter.cpp`). Keep the unsized `extern` declarations the users read, and define the tables after their users,
in retail order, each with `__declspec(section ".sdata")`. Write each object at its real size; MWCC pads the run to
the next object's alignment as retail does.

**Result.** `lobby/lb_barter.cpp` (2026-12-30): the six `.sdata` tables 0x80792A38-0x80792A58 (`lb_barter_rate_pct`,
`lb_barter_rate_weights_a/_b`, `lb_barter_mood_weights`, `lb_kujira_stay_ranges`, `lb_barter_rate_weight_tbls`) emit
byte- and relocation-identical, all 32 functions stay 100 %, flipcheck READY and `main.dol` OK after the flip.

**Example.**

```
extern "C" {
extern u8 tbl[];
u8 use(int i) { return tbl[i]; }                        /* lis r4,tbl@ha ; addi r4,r4,tbl@l */
__declspec(section ".sdata") u8 tbl[3] = {80, 100, 120}; /* .sdata, 3 bytes */
}
```
