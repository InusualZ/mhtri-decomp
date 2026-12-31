---
id: 502
title: Saved registers re-extended at every read are one-element s16 arrays promoted at -O4, read in place, not through an s16-parameter helper
status: works
problem: Retail keeps two s16 values in saved registers with no stack slot and emits an `extsh` before each use (compare, call argument, multiply); ours spills the values to the stack or extends them once.
tags: [source-shape, pragma, allocator]
applies: [Wii/1.3]
demo: 
related: [120, 223]
---

# 502. Saved registers re-extended at every read are one-element s16 arrays promoted at -O4, read in place, not through an s16-parameter helper

**Problem.** Retail stores `extsh r26, x` / `extsh r27, y` once and then writes `extsh r4, r26`, `extsh r0, r27`,
`extsh r3, r27` and two more `extsh` before the `mullw`s: every read of the value re-extends it, and the frame has
no slot for it (0x60 against our 0x70). Our `s32 x[1]` arrays live on the stack; `s16` scalars hoist `x * x + y * y`
and drop the re-extensions; `s16 x[1]` at the unit's -O3 keeps two dead stack stores.

**Why it happens.** Each `x[i]` of an `s16` array is an `lha`, a load that extends. At `optimization_level 4` the
optimizer promotes a one-element array whose address does not escape into a register and turns each `lha` into an
`extsh` of that register, which is retail's pattern. Passing the elements to an inline helper with `s16` parameters
converts them once at the call, so the reads inside the helper are plain register uses.

**How to work it.** Keep the one-element `s16` arrays, read them as `x[i]`/`y[i]` at every use in the loop body (no
helper between), and bracket the function with `#pragma push` / `#pragma optimization_level 4` / `#pragma pop`.
Measure without the pragma and with `s32` arrays too; both lose.

**Result.** `mh3_pad` `pad_fs_stick_read` 95.05 % (600 B) -> 100 % (604 B as retail), +24.4 B and then the rest on
the unit, no other row changes. Steps: `s16` arrays under -O4 with the helper 95.96 %; the body in the loop
100 %; the same loop without the pragma 91.19 %, with `s32` arrays 95.10 %.

**Example.**

```
#pragma push
#pragma optimization_level 4
void pad_fs_stick_read(s32 chan, PlayerPad* pad)
{
    s16 y[1];
    s16 x[1];
    ...
    for (i = 0; i < 1; i++) {
        if (x[i] == 0 && y[i] == 0) {
            ...
        fsb->btn.dist[i] = pad_sqrt(x[i] * x[i] + y[i] * y[i]);   /* not: helper(blk, i, x[i], y[i]) */
        ...
    }
}
#pragma pop
```
