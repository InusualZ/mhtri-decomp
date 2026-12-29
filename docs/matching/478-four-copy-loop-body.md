---
id: 478
title: A four-copy loop body with one stride add and a bdnz is a plain constant-count loop MWCC unrolled
status: works
problem: Retail repeats one record test four times at +0, +N, +2N, +3N, then one `addi rP,rP,4N` and a `bdnz` (CTR = count / 4); a hand-unrolled four-record body matches every instruction but colours the pointer differently.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 478. A four-copy loop body with one stride add and a bdnz is a plain constant-count loop MWCC unrolled

**Problem.** Retail walks a table with four copies of the same test at displacements 0, N, 2N and 3N, one pointer
add of 4N and a `bdnz` whose CTR is a quarter of the record count, sometimes with a dead counter beside it
(`addi r4,r4,3` in the case below). Writing the body four times (`entry[0]` .. `entry[3]`, `entry += 4`) gives the same
instructions, but the pointer is then a named local that stalls in colouring and takes r3 where retail has r5, so
every load in the loop scores as an argument mismatch.

**Why it happens.** At `-O3` MWCC unrolls a loop with a constant trip count by four: it copies the body, folds the
pointer increments into the displacements and keeps one stride add. The walked pointer becomes the unroller's own
temporary, numbered and coloured after the body's temporaries, so it lands on a later volatile register. A
hand-unrolled body keeps the source pointer as a named node, which the colouring order handles first.

**How to work it.** When the four copies differ only by a displacement that is a multiple of the record size and the
CTR count is the record count / 4, write the loop once over all records (`for (i = 0; i < 128; i++, entry++)`).
Check the trip count: CTR x 4 must be the record count. The odd leftover counter is the unroller's, not source.

**Result.** `enemy/em_common` (Wii/1.3, -O3, `-inline auto`): `em_area_vacant_wait_ck` 99.03 -> 100 % (724 B, same size;
unit +7.0 matched bytes, no row down), where the hand-unrolled form with `mode += 3` had measured the pointer set before
the `for`, an inner four-record loop and a body-end `entry += 4` as the same or lower.

**Example.**

```
/* retail: four tests at +0x00/+0x44/+0x88/+0xCC, addi r5,r5,0x110, li r0,0x20; mtctr; bdnz */
entry = &em_area_entry_tbl[0][0];          /* EmAreaEntry em_area_entry_tbl[32][4], 0x44-byte records */
for (idx = 0; idx < 128; idx++, entry++) {
    if (entry->active != 0 && entry->area_no == self->field_0x00A &&
        entry->group == self->group && entry->field_0x0C == 1) {
        return 0;
    }
}
return 1;
```
