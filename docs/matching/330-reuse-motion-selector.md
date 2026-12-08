---
id: 330
title: Reuse the switch selector in a combined case
status: works
problem: A combined case reloads the motion field immediately after the jump table dispatches on a getter for that field.
tags: [source-shape]
applies: [Wii/1.3]
demo:
related: [213]
---

# 330. Reuse the switch selector in a combined case

**Problem.** Retail dispatches motions 0x55 and 0x56 to separate heads that share a water-effect tail.
The combined source case reads the motion field again to choose its head.

**Why it happens.** MWCC sees a call to an out-of-line getter and a separate halfword load. Saving
the getter result lets the dispatch and the case test use the same register value.

**How to work it.** Verify that the getter returns the tested field and that no intervening call or
write can change it. Keep the selector in a local of the getter's return type.

**Result.** In `enemy/em018_prog`, `em018_motion_events` went from 12,348 to 12,344 bytes against
12,336 retail bytes (99.902725% to 99.93028%). The extra compare and branch remain. All 127 sibling
function scores held.

The MWCC debugger shows the remaining choice in backend dump 03 and final dump 25. Giving both
motions separate entries and falling through with a guarded selector produces block B327 with two
predecessors (the jump table and the first head). Its mask, compare and conditional branch survive
to dump 25. This form scored 99.87030% (12,348 bytes). Moving the water tail after the switch
instead scored 97.34306% (12,340 bytes). An inline helper taking a constant head selector duplicated
the tail and scored 98.69812% (12,496 bytes). The final PCode dumps for the cached selector,
guarded fallthrough and tail-after-switch forms were checked against their emitted objects.

Splitting the low and high motion IDs into adjacent switches placed the water code in retail
order, but MWCC emitted two indirect branches. Both `bctr` instructions were present in dumps
03 and 25; the final dump matched the object. Guarding the ranges before dispatch still produced
two tables (99.66407%, 12,376 bytes). An inner switch with one explicit head and a default for
the other tied the cached `if`. Re-dispatching through a signed internal water state kept separate
heads but emitted `li r3,-1` and a branch back to dispatch (99.795074%, 12,352 bytes).

**Example.** After `em018_drip_effect(self)`, assign `u16 motion = em_get_mot_no(self);`. Dispatch
with `switch (motion)` and select the first head with `if (motion == 0x55)`.
