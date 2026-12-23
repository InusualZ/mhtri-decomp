---
id: 398
title: Retail masks a u8 local again before a late test: read the u8 field through an explicit (u8) cast
status: works
problem: Retail has a `clrlwi` of a local that came from a `u8` field, just before a compare or a loop; ours uses the local directly
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 398. Retail masks a u8 local again before a late test: read the u8 field through an explicit (u8) cast

**Problem.** A local is loaded from a `u8` field. Much later retail clears its upper bits once more before a compare or a loop. Ours knows
that the value fits and leaves the mask out. Other types for the local do not bring it back.

**Why it happens.** Not established. Measured: with a plain read the compiler drops the late mask, with a cast on the read it keeps it,
although the cast changes neither the type nor the value.

**How to work it.** Write the cast on the read of the field, at each place that assigns the local. Try it before any change of the
local's type.

**Result.** enemy/em020_prog `lobby_net_state_send` 99.11 -> 100 %, enemy/fn_8011D448 `em_parts_refresh` 99.26 -> 100 %, Pl/pl_act
`fn_8027FB84` 98.22 -> 100 % (here with `cap = cap - 1` instead of `cap--`).

**Example.**

```cpp
kind = plw->kind;     /* ... cmpwi r30,0 */
kind = (u8)plw->kind; /* ... clrlwi r0,r30,24; cmpwi r0,0 */
```
