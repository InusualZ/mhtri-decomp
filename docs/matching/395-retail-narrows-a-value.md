---
id: 395
title: Retail narrows a value and masks it again: give the cast and the mask a statement each
status: works
problem: Retail has `clrlwi r0,r3,16` and then `rlwinm`; ours has only the `rlwinm`, or an `extsh`
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 395. Retail narrows a value and masks it again: give the cast and the mask a statement each

**Problem.** The result of a call is cut to 16 bits and one bit of it is kept. The second step alone would give the same value, and ours
emits only that one.

**Why it happens.** Within one expression the compiler joins the cast and the mask. A value assigned to a local by one statement and masked
by the next keeps both steps.

**How to work it.** Assign the narrowed value to the local, then mask the local in a second statement. `clrlwi` asks for an unsigned cast,
`extsh` for a signed one.

**Result.** ai/ai_npc `ai_npc_m3_step5_arm`: 99.65 -> 100 %.

**More cases.** `em016_strafe_point_get` 96.46 -> 100 % (`angle = (u16)(yaw + angle); rotVecY(&v, angle);`: add into the selected local before passing it).

**Example.**

```cpp
spin = (u16)ran_suu(0) & 0x4000;              /* rlwinm */
spin = (u16)ran_suu(0); spin = spin & 0x4000; /* clrlwi; rlwinm */
```
