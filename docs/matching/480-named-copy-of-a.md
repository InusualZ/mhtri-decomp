---
id: 480
title: A named copy of a field coloured after a temporary: read the field at each use so CSE makes it the temporary
status: works
problem: Two volatile values in a loop body swap registers (retail `lhz r5,0x304(r3) ; add r6,...` and `mr r3,r5`, ours r6/r5); the value is a field held in a named local that is used as an index and as the return value.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [280, 327]
---

# 480. A named copy of a field coloured after a temporary: read the field at each use so CSE makes it the temporary

**Problem.** A scan loop loads a field into a local (`slot = self->field_0x304;`). It then indexes a table with the
local and returns it on a hit. Retail holds the slot in r5 and the element address in r6, and ours has them the other
way round. A declaration order cannot change this: regsim reports no order that reaches both registers.

**Why it happens.** A named local is a lower-numbered node than the compiler's temporaries, so the element-address
temporary is coloured around it differently. When the source reads the field at each use, CSE merges the loads, since
no store lies between them. The slot then becomes a temporary as well, and it is numbered and coloured in retail's
order.

**How to work it.** Drop the local. Spell the field read at each use (`self->slot_id[self->field_0x304]` and
`return self->field_0x304;`), but only when no store or call lies between the reads, so the merged load is the only
one. This is the converse of idea 280, which names a repeated expression to move it later. Check the diff for a
second `lhz`: a reload means CSE did not merge the reads.

**Result.** `Pl/pl_act` `pl_kind_item_equip_find` 99.21 -> 100 % (152 B, the same size). A `u32` slot, a swapped
compare and an element pointer local (98.82) did not close it.
`Pl/pl_act` `pl_parts_refresh` 99.21 -> 100 % (404 B): `1 << i` written at each use in place of a `mask` local puts
the mask after the two call-spanning address temporaries (retail r24/r25/r26, ours had mask/base/pending).
`lobby/lb_companion_ui` `lb_dance_list_step` 99.73 -> 100 % (740 B): reading `work->list_0x070.cursor_0x00` at each
use in place of an `s16 cursor` local lets the cursor colour r4 ahead of the two dance-byte CSE temporaries (retail
r4/r5/r6, ours r6/r4/r5).

**Example.**

```
while (*table != 0xFFFF) {
    if (*table == self->slot_id[self->field_0x304].item_id && self->slot_id[self->field_0x304].value > 0) {
        return self->field_0x304;
    }
    table++;
}
```
