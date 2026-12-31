---
id: 510
title: A switch range run lowers to subi + cmplwi only when the selector is a variable, not a cast expression
status: works
problem: Retail tests a `case 6: case 7:` run with `subi r0,rN,6; cmplwi r0,1; ble` and the single cases with `cmpwi rN`, ours emits `cmpwi 6; blt; cmpwi 7; ble` (or a separate `if` that repeats the `return 0`), whatever the optimisation level
tags: [source-shape]
applies: [Wii/1.3]
related: [108, 263, 459, 66]
demo: 
---

# 510. A switch range run lowers to subi + cmplwi only when the selector is a variable, not a cast expression

**Problem.** Retail's dispatch is `clrlwi r3,r31,24; subi r0,r3,6; cmplwi r0,1; ble X; cmpwi r3,1; beq ...` and
the `ble` lands on another case's block (`case 10: return 0`). A `switch ((s32)(u8)m)` with `case 6: case 7: case 10:`
gives the signed pair `cmpwi r0,6; blt; cmpwi r0,7; ble` and re-extends the selector for the single cases; an explicit
`if ((u32)((u8)m - 6) <= 1) return 0;` before the switch gives retail's compare but repeats the `li r3,0; b` exit
(+8 B), and `#pragma optimization_level 4` (idea 108) changes neither.

**Why it happens.** The range-run lowering to one unsigned compare is chosen only when the selector is a plain
variable. A cast expression (`(s32)(u8)m`, `(u8)m`, `m & 0xFF`) is lowered as the signed two-compare pair at level 3
and level 4 alike, and a copy local (`u8 k = m;`) is propagated back into the expression. The variable that retail
switched on was the call result itself: a `u8` local holding an `u8`-returning callee's result is a same-type copy, so
MWCC keeps it raw in its saved register (`mr r31,r3`) and extends it at each use (idea 459), which is also the
`clrlwi r3,r31,24` before the dispatch.

**How to work it.** When a range test reads `subi`/`cmplwi` and the single cases `cmpwi` on the same freshly
extended register, look for a cast in the `switch`. Declare the selector local with the callee's own narrow return
type (fix a local prototype that declares the callee wider than its owner header does), drop the casts, and fold the
range into the switch as `case 6: case 7: case 10:`.

**Result.** `Pl/pl_act` (2026-12-31): `fn_80278144` 97.74 -> 100 % and `pl_area_spot_valid_ck` 97.38 -> 100 %
(372/320 B): the section's local `extern "C" u32 stage_map_kind_get(u8)` was declared `u8` as in
`stage/stg_w.h`, `u32 m` became `u8 m`, and the early `if ((u32)((u8)m - 6) <= 1) return 0;` became `case 6:
case 7:` beside `case 10:`. No other row of the unit moved.

**Example.**

```cpp
u8 stage_map_kind_get(u8);
u8 m = stage_map_kind_get(get_now_mapno());   /* mr r31,r3 */
switch (m) {                                  /* clrlwi r3,r31,24; subi r0,r3,6; cmplwi r0,1; ble; cmpwi r3,1 ... */
case 1: ... break;
case 6: case 7: case 10: return 0;
}
/* not: u32 m = ...; switch ((s32)(u8)m)  ->  cmpwi r0,6; blt; cmpwi r0,7; ble */
```
