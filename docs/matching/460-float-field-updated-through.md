---
id: 460
title: A float field updated through locals swaps registers and stores: write the update in place on the field
status: works
problem: Retail's float sum and the two field stores use other registers and the opposite store order from ours, where the source runs the update through named locals
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 460. A float field updated through locals swaps registers and stores: write the update in place on the field

**Problem.** A pair of float fields is initialised, adjusted and clamped. Retail keeps the conversion bias in one FPR
and the two values in others, stores the second field before clearing the first, and adds `second + first`. Ours,
with locals `t`, `u`, `x`, `y` that hold each step, has the bias and the values in swapped registers, the stores
reversed and the sum's operands the other way round.

**Why it happens.** Each named local is its own web, numbered and coloured in declaration order, and the statement
order of the locals fixes the store order. Retail's source updated the fields in place (`field += d`), so MWCC
forwards each stored value from the field. That gives different webs and the compound assignment's operand order
(playbook 200).

**How to work it.** When a value is stored to a field and the next statements keep reading it, write the update on
the field: `a = x; b = y; if (...) { a += d; if (a < 0) { b += a; a = 0; ... } }`. Keep the statement order that
gives retail's store order.

**Result.** `Pl/pl_act` `pl_hit_attack_build` 99.25 -> 100 % (the +0x38/+0x3C words of the hit record; the locals
version had stayed at 99.25 through every declaration order). Measured 2026-12-25 with `mt.py tryvar`.

**Example.**

```cpp
hit->a = d->a; hit->b = d->b;
if (d->a != 0) {
    hit->a += f - g;
    if (hit->a < 0.0f) { hit->b += hit->a; hit->a = 0.0f; if (hit->b <= 0.0f) { ... } }
}
```
