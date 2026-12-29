---
id: 479
title: A load and its in-place increment share one register: load into a local and pre-increment it in the test
status: works
problem: Retail loads a byte and adds one in place (`lbz r4,0(r29) ; addi r4,r4,1`) before the test and the store; ours loads into r3 and sums into r4 (`lbz r3 ; addi r4,r3,1`).
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 479. A load and its in-place increment share one register: load into a local and pre-increment it in the test

**Problem.** A guarded step such as "move the cursor forward if it stays in range" loads the cursor, adds one, tests
the sum and stores it only when the test passes. Retail keeps the load and the sum in one register
(`lbz r4,0(r29) ; addi r4,r4,1`). Ours writes the sum to a new register (`lbz r3 ; addi r4,r3,1`), and the rest of
the stream is identical.

**Why it happens.** `if ((s8)(*p + 1) < n) *p += 1;` creates a temporary for the load and a second one for the sum
that CSE shares with the store. The two never coalesce, so the load takes the first free volatile register. A local
that receives the load and is then incremented is a single variable whose value goes from the load to the sum. Both
definitions get the same register, which the store reuses.

**How to work it.** Load into a local of the pointee's own type, increment it in the test, and store the local:
`u8 next = *cursor; if ((s8)++next < count) *cursor = next;`. `next = *cursor; next++;` and `next += 1;` produce the
same code. A local of another width (an `s8` or `s32` `next`) adds an extend and measures lower. `next = *cursor + 1`
behaves like the expression form.

**Result.** `menu/menu_row` `note_slot_cursor_step` 99.83 -> 100 % (232 B, the same size); an `s8` `next` measured
96.38 and an `s32` one 98.02.

**Example.**

```
u8 next = *cursor;
if ((s8)++next < slot.count) {
    *cursor = next;
} else {
    ainpc_entry_kill_kind(1);
    return 0;
}
```
