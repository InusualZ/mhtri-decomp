---
id: 445
title: Sweep every scoped pragma over each partial row, peephole in both directions and optimize_for_size included
status: works
problem: A partial row whose residual is recorded as colouring or scheduling, never measured under every scoped pragma.
tags: [pragma, tooling]
applies: []
demo: 
---

# 445. Sweep every scoped pragma over each partial row, peephole in both directions and optimize_for_size included

**Problem.** Rows recorded as register or scheduling residuals close under one scoped pragma nobody measured,
often in the direction opposite to the file's setting (`peephole on` in a `peephole off` file).

**Why it happens.** A file-level `#pragma peephole off` is chosen for the rows that need it; a few functions in
the same range were matched against the other setting.

**How to work it.** For each partial row wrap the function in `#pragma push` / one pragma / `#pragma pop`,
compile to a probe object and compare the row: `peephole on|off`, `optimize_for_size on`,
`opt_propagation off`, `opt_common_subs off`, the optimization levels. Verify a hit on the real object and on
the whole report: the pragma can change a neighbour's inlining (scope `dont_inline` on the caller), and a
`u8` parameter may have to widen when the peephole pass goes off. Reject a hit whose size moves
away from retail's: `eft_slot_arena_state_change` (98.15 -> 99.05) and `sendNtcCircleUserValue`
(96.11 -> 96.94) score higher under `peephole on` and each loses a `clrlwi` retail keeps.

**Result.** `ef/eft_slot` `eft_slot_counters_step` 94.12 -> 100 (`peephole on`); `main` `fn_8003F58C`
94.05 -> 100 (`peephole off`, `s32` parameter); `Network/net_session_close` `sendProfileHead` 98.40 -> 100
(`opt_propagation off`); `draw_shape` `drawshape_set_scale` 99.00 -> 100 (`optimize_for_size on`);
`equip_record_wear` 97.88 -> 100 (`peephole off`, `u16` parameter). `ef/eft013_fx` `fn_8010B198` 97.48 -> 97.57
(`opt_loop_invariants off`, size unchanged); the 2026-12-31 sweep of eight pragmas over 53 ef/Network/sound rows
found no other gain. `NHTTP/NHTTP_bgnend` `NHTTP_AddPostDataAscii` 99.55 -> 100 (`opt_propagation off`: the digit index and the digit
swap back to r24/r25 at 396 B; the unit's `.text` reaches 100 %).

**Example.**

```cpp
#pragma push
#pragma peephole on
void counters_step(Slot* slot) { ... }
#pragma pop
```
