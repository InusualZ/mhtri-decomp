---
id: 168
title: Hold a narrow call result in an s32 local so it is narrowed at the use
status: works
problem: A call's result passed on to a `u16` parameter is copied first (`mr r0,r3 ... clrlwi r5,r0,16`, +4 bytes) where retail narrows it straight out of r3 (`bl ; clrlwi r5,r3,16`).
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [57, 66, 72]
---

# 168. Hold a narrow call result in an s32 local so it is narrowed at the use

**Problem.** A count returned by one call and passed to a `u16` parameter of the next is moved to r0 and narrowed
later in ours; retail narrows it directly from r3 into the argument register, one instruction shorter.

**Why it happens.** A `u16` local is narrowed at its assignment and kept in its own register until the call. An
`s32` local keeps the full return value, and the narrowing to the parameter's type is done once, at the call, from
r3 (the parameter type decides the mask, idea 57).

**How to work it.** Declare the local holding the result `s32` (or the callee's own return type), not the type of the
parameter it is passed to.

**Result.** `ef/ef_emitter` (Wii/1.3): fn_800A6350, fn_800A6420 (now `DestroyFunc__Q34nw4r2ef7EmitterFv`), fn_800A6938 and fn_800A8D30 (now `CalcParticle__Q34nw4r2ef7EmitterFv`) 96.6-97.9 -> 100.
`ef/ef_cube` 99.80 -> 99.87 from `ef_random_u16` returning `s32`.

**More cases.** `fn_801ED184` 99.03 -> 100 % (pass the callee result straight in as the last argument, no `count` local); `fn_802D7F10` 98.89 -> 100 % (`u32 slot = slots[i];` before the compare gives `clrlwi` and `lbz` retail's r0/r4; the same spelling did not move `note_slot_find`).

**Example.**

```
s32 size = UtlistSize(list);       /* bl UtlistSize ; clrlwi r5,r3,16 - retail */
GetArray(list, buf, size);         /* u16 parameter; a `u16 size` local gives mr r0,r3 ... clrlwi r5,r0,16 */
```

**Narrowed once, at the call.** `fn_8024676C` (Pl/pl_act_step, 98.64 -> 100 %): retail clears the upper half right after the call and
passes the value on raw. `angle = (u16)stage_entry_angle_get(...)` into an `s32 angle` matches; a `u16` local gives the same
instructions but other registers (98.19 %).

**Two conversions split by a load.** `fn_802050AC` (lobby/lb_npc, 98.24 -> 100 %): retail narrows the turn angle
`clrlwi r0,r3,16`, loads the field the quotient is added to, and only then sign-extends (`extsh`) for the divide.
`angle = (u16)fn_801FDE3C(...); self->field_0x02C += (s16)angle / 5;` with an `s32 angle` matches; the whole
`(s16)(u16)call / 5` in one local, or inline in the `+=`, sign-extends before the field load.

**A u16 that retail never narrows.** `pl_input_refresh` (Pl/pl_act, 99.95 -> 100 %): four button locals declared `u16` were masked
at each use; retail never masks them, and `u32` matches.
