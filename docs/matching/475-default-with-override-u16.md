---
id: 475
title: A default-with-override u16 local whose test reads the halfword raw is an if/else on the field, not an assign-then-test
status: works
problem: retail compares a loaded halfword raw (`lhz r0; cmplwi r0,0xffff`) and re-extends only at the call (`clrlwi r4,r0,16`); ours inserts `clrlwi` before the compare, and a scoped optimization level only hides part of it
tags: [source-shape, pragma]
applies: [Wii/1.3]
related: [323, 357, 188]
demo: 
---

# 475. A default-with-override u16 local whose test reads the halfword raw is an if/else on the field, not an assign-then-test

**Problem.** Retail loads a `u16` field and compares it with `cmplwi r0,0xffff` straight after the `lhz`, then
passes the chosen value with a `clrlwi r4,r0,16` at the call (and `li r4,0; clrlwi r4,r4,16` on a constant arm).
Written `joint = rule->joint; if (joint == 0xFFFF) joint = other;`, ours masks the `u16` local before the compare
(`clrlwi r0,r4,16; cmplwi r0,0xffff`), 4 B per test.

**Why it happens.** The compare of the `u16` local re-extends it (peephole off keeps the `clrlwi`); a compare of the
field itself compares the zero-extended load directly.  Writing the test on the field and the assignment in both
arms keeps the local's only extension at the call.  Spelling the test on the field while keeping the assign-first form
(`joint = rule->joint; if (rule->joint == 0xFFFF)`) is CSE'd back to the local and changes nothing.

**How to work it.** Rewrite `x = field; if (x == K || c) x = v;` as `if (field == K || c) x = v; else x = field;`.
Re-measure the function's scoped `#pragma optimization_level`: one that only existed to soften the masked compare
can go.

**Result.** `lobby/lb_equip_page` `LbEquipModelCallbackA::ExecCallbackB`: 97.65 % (484 B, scoped `optimization_level
2`) -> 100 % (476 B) at the unit's -O3, both branches rewritten; the pragma is gone.

**Example.**

```
if (rule->joint_0x02 == 0xFFFF || kind_0x10 == 7) {
    joint = 0;
} else {
    joint = rule->joint_0x02;
}
mhchar_joint_mtx_get(&models_0x04->model, joint, &joint_mtx);
```
