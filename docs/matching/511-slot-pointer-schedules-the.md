---
id: 511
title: A slot pointer schedules the base addis before the index mulli: reach the fields through member pointers
status: works
problem: Retail computes `extsb; mulli; addis; add` for an element of a large member array and ours `addis; extsb; mulli; add` (the base register then differs too), whatever the statement order.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
related: [233, 359]
---

# 511. A slot pointer schedules the base addis before the index mulli: reach the fields through member pointers

**Problem.** A function reads and writes many fields of one element of a large member array
(`this->slots[index]`, beyond 0x10000). Retail starts with `extsb r0,r4; mulli r0,r0,0x924; addis r4,r3,0x1;
add r30,r4,r0`; ours schedules the `addis` first (into another register, since `r4` is still live), and every
use of the shared base register differs. Moving the other statements around, indexing the array directly or an
inline `getSlot(index)` does not move it.

**Why it happens.** With a single `Slot* slot = &slots[index];` the front end builds the base `this + 0x10000`
first and the scheduler keeps it ahead of the index chain. When the fields are reached through pointers to two
embedded members of the element (`&slots[index].governor`, `&slots[index].queues`), the index product is the
common part both addresses are built from; it is computed first, and the shared `this + 0x10000` is added after.
Both member pointers still fold into one base register with the members' offsets as displacements.

**How to work it.** When the element's fields belong to embedded member structs, declare one pointer per member,
assign them from `&array[index].member`, and write `governor->field` / `queues->field` instead of
`slot->member.field`. Measure the assignment order (here governor first, then queues).

**Result.** `Network/NetworkSessionStable` (Wii/1.3): `downPerformance` 97.53 -> 99.89 % (100 % with idea 151's
`/ 2.0f`) and `upPerformance` 97.29 -> 98.98 % at the same sizes; no other row of the unit moved.

**Example.**

```
NetworkSlotQueues* queues;
NetworkRateGovernor* governor;

governor = &slots_14828[index].governor_D4;
queues = &slots_14828[index].queues_54;
if (time_16CDC < networkRateMax + governor->lastLower_14) {
    return;
}
```
