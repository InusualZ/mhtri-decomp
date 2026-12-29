---
id: 485
title: A parameter masked in place in its own saved register: param &= mask under a scoped opt_propagation off
status: works
problem: Retail masks a saved parameter into its own register (`clrlwi r29,r29,8`) early and narrows it again at a later byte store; ours colours a separate masked local into a volatile register (`clrlwi r5,r29,8`), and the in-place `param &= mask` moves the mask down to the store (two `clrlwi` there)
tags: [pragma, allocator, source-shape]
applies: [Wii/1.3]
demo: 
related: [185, 278]
---

# 485. A parameter masked in place in its own saved register: param &= mask under a scoped opt_propagation off

**Problem.** A packed parameter is split into `hi = (param & 0xFF000000) >> 24` and a low part used once, in a byte
store on one arm. Retail writes `clrlwi r29,r29,8` straight after the split, which is the parameter's own callee-saved
register, and `clrlwi r0,r29,24` at the store. A `u32 lo = param & 0xFFFFFF` local gives the same instructions with
the mask in r5. The in-place `param &= 0xFFFFFF` makes the copy propagation pass forward the mask expression into
its single use, so the early `clrlwi` disappears and the store gets `clrlwi r0,r29,8; clrlwi r0,r0,24`.

**Why it happens.** An in-place update keeps the value on the parameter's node. That is retail's register, but copy
propagation folds a single-use redefinition into its use. Retail's build did not propagate it here.

**How to work it.** Write the in-place mask and bracket the function with `#pragma push`, `#pragma opt_propagation
off` and `#pragma pop`, as idea 278 does with `opt_lifetimes`. Neighbouring functions with the same split can share
the bracket. Measure every row inside the bracket and record the pragma on the unit's FLAGS line.

**Result.** `sound/fn_800D7F54` `se_frame_req` 99.83 -> 100 and `fn_800D9DB4` 99.84 -> 100 (size equal), unit
21618.60 -> 21619.40 matched bytes, no row lower.

**Example.**

```
#pragma push
#pragma opt_propagation off
extern "C" void se_frame_req(_se_w* work, s32 id, u32 param, s32 value) {
    ...
    u32 hi = (param & 0xFF000000) >> 24;
    param &= 0xFFFFFF;
    if (w->field_0x002 != 0) { s->kind = 2; } else { s->kind = param; }
    ...
}
#pragma pop
```
