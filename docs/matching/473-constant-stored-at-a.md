---
id: 473
title: A constant stored at a cached index loads before the index: write the subscript at each store
status: works
problem: Two stores of one constant at a byte index read from a table; retail materialises the constant (`li r5,0xff`) before it reloads the index (`lha`/`add`/`lbz r4`), ours loads the index first and the `li` after it, so the two registers swap.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [280, 293]
---

# 473. A constant stored at a cached index loads before the index: write the subscript at each store

**Problem.** After a call, retail writes one constant into two tables at an index it reloads from memory:
`li r5,0xff; lha r0,0xaa(r30); add r3,r30,r0; lbz r4,0x93(r3); add r3,r31,r4; stb r5,0x134(r3)`. Ours loads the index
first and puts the `li` after it (`lbz r5; li r4,0xff`), so the row shows one insert/delete pair and every later operand
swaps r4/r5.

**Why it happens.** A named local (`slot = work->slots[work->sel];`) is an assignment statement of its own, emitted
ahead of the stores, so the index load comes first in the block and the constant is created afterwards. Writing the
subscript expression inside each store makes the index part of the store's own expression tree; the constant node is
created first (the right-hand side) and the scheduler keeps it there. The two identical subscript reads are folded by
common-subexpression elimination, so no extra load appears.

**How to work it.** When the diff shows a constant's `li` one slot later than retail, with the index load before it, and
the source caches the index in a local used only by the stores, drop the local and repeat the subscript in each store.
Chained assignment and a local holding the constant change nothing.

**Result.** `menu/get_pop_dat_ptr` (Wii/1.3, `mt.py tryvar`): `lb_room_slot_release` 95.41 -> 100 (+9.0 B); the cached
`slot` local, a chained `a = b = 0xFF` and a `u8 empty = 0xFF` local all measure 95.41.

**Example.**

```
lobby_w.place_ids_0x134[work->slots_0x93[work->slot_sel_0xAA]] = 0xFF;          /* not: slot = ...; ...[slot] = 0xFF; */
lobby_world_block->place_0x483C[work->slots_0x93[work->slot_sel_0xAA]] = 0xFF;
```
