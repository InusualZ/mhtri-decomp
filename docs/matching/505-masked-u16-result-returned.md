---
id: 505
title: A masked u16 result returned without clrlwi is a u16 parameter updated in an if/else
status: works
problem: Retail returns a branchless `(id + off) & mask` with `and r31,r0,r3; mr r3,r31`; ours ends `clrlwi r3,r31,16` (or an `s32` return moves the `clrlwi` into the caller).
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [301, 357]
---

# 505. A masked u16 result returned without clrlwi is a u16 parameter updated in an if/else

**Problem.** A `u16` function computes `off != 0 ? (u16)(id + off) : 0`, which MWCC lowers to
`neg`/`or`/`srawi` and `add; clrlwi; and`. Retail returns the `and` result as it stands (`and r31,r0,r3; mr r3,r31`); ours
adds `clrlwi r3,r31,16` on the return. An `s32` return type closes the row but makes the caller narrow the result before
its `sth`, so one byte-identical function costs another.

**Why it happens.** With an `s32` parameter assigned the ternary, the value returned is an `int`, and the `u16`
return conversion emits a mask. When the parameter is itself `u16` and the arms are a compound `id += off` and
`id = 0`, the if/else is if-converted to the same `and` and the value is already the parameter's own `u16`: no conversion
is left, and the result stays in the parameter's saved register (the `mr r3,r31`).

**How to work it.** Make the parameter the function's own `u16` and write the update as an if/else on it (Example).

**Result.** `hud/cockpit_quest` (Wii/1.3, `mt.py tryvar`): `quest_bar_b_next_id` 99.27 -> 100, its caller
`quest_gauge_blend_update` stays 100. A `u16` parameter with the ternary kept (`id = off != 0 ? (u16)(id + off) : 0`)
measured 98.72; in a probe with the unit's flags the `s32` parameter with the same if/else keeps the `clrlwi`.

**Example.**

```
u16 quest_bar_b_next_id(u16 id, u8 kind, _PLW* plw) {
    ...
    if (off != 0) {
        id += off;
    } else {
        id = 0;
    }
    return id;
}
```
