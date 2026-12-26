---
id: 450
title: A u8 index assigned from a u8 field takes the other registers: assign through an (s32) cast
status: works
problem: A u8 local index loaded from a u8 field and used to address a table takes swapped scratch registers
tags: [source-shape, allocator]
applies: []
demo: 
---

# 450. A u8 index assigned from a u8 field takes the other registers: assign through an (s32) cast

**Problem.** `index = self->chunk_ofs;` with both `u8` gives retail's instructions with the pointer and index
registers swapped; declaration orders and local types do not move it.

**Why it happens.** The cast makes the frontend treat the read as a converted value, which changes the order the two
values are numbered.

**How to work it.** Write `index = (s32)self->chunk_ofs;`. The destination stays `u8`.

**Result.** `Pl/player_control` `pl_net_slot_ready_ck` 98.79 -> 100 %.

**Example.**

```c
u8 index;
index = (s32)self->chunk_ofs;
```
