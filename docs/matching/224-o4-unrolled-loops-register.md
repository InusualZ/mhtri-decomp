---
id: 224
title: An -O4-unrolled loop's register order follows the declarations and its for-header increment order
status: works
problem: Under `#pragma optimization_level 4` a hand-unrolled loop (or a short indexed loop) matches every opcode but the counter and the walking pointer sit in each other's registers, and the per-iteration `addi`s come in another order.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 224. An -O4-unrolled loop's register order follows the declarations and its for-header increment order

**Problem.** In an -O4 unit retail's short constant-count loops are unrolled by MWCC (a body copied 4 or 8 times
inside a `mtctr`/`bdnz` loop, or straight-line). A source that spells the copies out by hand, or indexes `p[i]`, gets
the opcodes but swaps the counter's and the walking pointer's registers, and the closing `addi`s (counter, pointer,
second index) come in a different order.

**Why it happens.** The unroller copies the body of the loop the source wrote, so the copies are retail's only when
the source is the plain loop. The allocator then colours the loop's variables in declaration order (first declared
gets the higher register), and the closing increments are emitted in the order the for-header lists them.

**How to work it.** Write the loop once (`for (col = 0; col < 8; ...)`), walk a pointer instead of indexing when
retail keeps one pointer with fixed displacements, declare the counter before the pointer, and order the
for-header increments as retail's closing `addi`s read (`col++, entry++, index++`).

**Result.** `menu/menu_result` (-O4 file-wide, idea 108): `q_result_box_list_draw` 92.06 -> 100 (the hand-unrolled
two-by-four copy became one loop over `col`, then `s16 col;` above `MenuListEntry* entry;`, then the header order),
`multi_box_rem_exist_ck` 96.27 -> 100 (the dead `li r3,0`/`addi r3,r3,7` counter retail keeps appeared once the
eight hand-written tests became `for (i = 0; i < 16; i++, items++)` with `s32 i;` declared first),
`multi_box_grid_clear` 97.40 -> 99.78, `q_result_equip_sel_count` 90.99 -> 100 (declaration order alone).
The increment order also holds for a loop MWCC does not unroll: enemy/em033_prog `em033_roster_pick` (Wii/1.3, -O3)
writes `for (i = 0, p = buf; i < n; p++, i++)`, so the two `addi`s come in retail's order (99.28 -> 99.40 %).

**Example.**

```
s16 col;                 /* declared before the pointer: retail's r6 */
MenuListEntry* entry;    /* r7 */

entry = entries;
for (col = 0; col < 8; col++, entry++, index++) {
    entry->present_0x02 = enabled;
    entry->index_0x06 = index;
}
```

## An unrolled loop can use a different pointer for its remainder

In `arena_result_next`, the eight-player block advances r29 by 0xC0.
The remainder starts with `mulli` by 0x18, an `add` to the work pointer,
and `addi` by 0x14. Advancing one cursor through both parts removed
those three instructions. Direct indexing instead changed the unrolled
loads and the saved registers.

Use a small inline accessor that returns `&work->slot_0x14[player]`.
Bind its return to a local slot pointer in each of the two player loops.
MWCC keeps r29 in the unrolled block but forms a new pointer in r5 for
the remainder. This restores all 1,232 bytes and 30 relocations.
