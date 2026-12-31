---
id: 120
title: Scope `#pragma global_optimizer off` to one function
status: works
problem: A function's residual is a frontend-optimizer move - an `else` value computed above the branch, a loop-invariant hoisted, a load reused by CSE instead of reloaded, two loads scheduled in the other order - and turning the optimizer off for the whole file fixes it but breaks other functions.
tags: [pragma, source-shape]
applies: [Wii/1.3]
demo: 
related: [16, 32, 33, 61]
---

# 120. Scope `#pragma global_optimizer off` to one function

**Problem.** A function's residual is a frontend-optimizer move - an `else` value computed above the branch, a
loop-invariant hoisted, a load reused by CSE instead of reloaded, two loads scheduled in the other order - and
turning the optimizer off for the whole file fixes it but breaks other functions.

**Why it happens.** `global_optimizer` is MWCC's frontend (IR) optimizer: hoisting, common-subexpression
elimination and code motion happen there, before the backend's scheduler and allocator. Retail built some
functions without those moves while the same unit's other functions need them, so it is a per-function
setting, not a unit flag (the unit's flags stay as they are, idea 33).

**How to work it.**

* Bracket only the one function: `#pragma push` / `#pragma global_optimizer off` above it, `#pragma pop` after
  it (idea 32: a region leaks to everything after it until it is reset).
* Re-measure the **whole unit**, not the function: a wider region is the failure mode.
* **When NOT to apply.** A pure register-allocation residual (same instructions, other register numbers) is
  not this idea: `RVLGX/GXAttr`'s `__GXSetVCD` got worse under the pragma.

**Result.** Measured on two RVLGX units; the evidence is each unit header's SHAPES line (`src/RVLGX/GXTransform.c`,
`src/RVLGX/GXAttr.c`).

* `RVLGX/GXTransform` `GXLoadTexMtxImm`: with the optimizer the `else` values are hoisted above the branches;
  the scoped pragma keeps both arms. The whole file off broke `GXLoadNrmMtxIndx3x3` and `GXSetClipMode`.
* `RVLGX/GXAttr` `__GXCalculateVLim` 87.47 -> 100 % (the VLim schedule loaded `tbl3[position]` before
  `tbl3[normal]`) and `GXSetVtxAttrFmtv` 96.70 -> 100 % (the format loop reused the loop test's `list->attr`
  instead of reloading it). The whole file off loses five other functions.
* `RVLGX/GXAttr` `__GXSetVCD` (a register-allocation residual) is worse under the pragma and stays outside it.

**Example.**

```c
#pragma push
#pragma global_optimizer off
void GXLoadTexMtxImm(const f32 mtx[][4], u32 id, s32 type)
{
    ...                 /* both if/else arms keep their own values */
}
#pragma pop
```

**More evidence.** `TRK/dolphin_trk` `TRKTranslateAddress` (Wii/1.3): with the optimizer on, the two MEM2
compares (`>= 0x10000000 && < 0x1C000000`) are merged into one `subis`/`subi` range test; the scoped
`global_optimizer off` keeps retail's two compares (unit header SHAPES line; the row's before/after was not
recorded). Idea 148 is a `todo` to try the same pragma on a switch lowered to a compare chain.

### Pairing state machine with the global optimizer disabled

In `WUDiSyncFiber`, 44 instructions differed even though the switch layout and
function size already matched. The first mismatch at +0x37C was the device
address in r25 instead of r29. Reordering that pointer alone gave no gain.

The free-device search in case 0x13 affects register assignments in earlier
cases. Keep its pool pointer, interrupt state, index and result at function
scope in that order. The device in cases 0x10 and 0x11 then uses r29.
Pass the same output local to the guarded count reads for registration,
search cancellation and retry. This keeps the count in r25 across
`OSRestoreInterrupts`. Preserve short-circuit evaluation so the second
read still takes its own interrupt guard only when the first count is four.
The retry state takes a separate local in r26. All 2,788 bytes and 111
relocations match with the unit's existing optimization settings.

### Saved-register swaps between a global's base and a call result

The "not for pure register allocation" caution above has exceptions. In `draw_shape` (`cflags_main`,
`peephole off`), `drawshape_gx_begin_setup` (552 B) swapped r30/r31 between the `drawshape_work` base and
the matrix pointer that `mtx34_get_ptr` returned, and `drawshape_set_rot_scale` (328 B) swapped the work base
with a frontend temporary. Instructions and size were the same. The scoped `global_optimizer off` moved
`gx_begin_setup` from 99.82 to 100 % and `set_rot_scale` from 99.33 to 100 %. Both sizes stayed the same.
In five neighbouring setters, the same pragma had already shown this effect. With the optimizer off, the base
is not a CSE temporary that gets coloured first. Run a scoped-pragma sweep over a register-swap row before you
give up on it. `drawshape_tex_obj_get` in the same unit, and `face_tex_bind`, `cockpit_ammo_gauge_draw` and
about thirty other register-only rows in the same pass, did not improve (equal or lower).

### A sweep with no gain in the enemy, AI and stage units

The same sweep (`global_optimizer`, `opt_propagation`, `opt_lifetimes`, `opt_common_subs`,
`opt_dead_assignments`, `opt_loop_invariants`, `opt_strength_reduction` and `scheduling` off, and
`optimization_level` 2, 3 and 4, each scoped to one function) found no gain on 45 open rows under 2000 B in
`enemy/`, `ai/` and `stage/` (2026-12-31). These rows include register swaps, a missing `clrlwi` and
shared tails that retail reaches by cross-case jumps. `global_optimizer off` lowered every row it was tried on,
for example `em007_action_select` from 99.90 to 90.81 and `em_set_field_setup` from 98.50 to 64.44. A
saved-register swap between two parameters (`em015_rest`, `em024_act7_sub2`) did not respond, nor did one
between a parameter and a loop web. The draw_shape exceptions above swapped a global's base with a call
result. Each unit header's RESIDUALS line records the sweep.
