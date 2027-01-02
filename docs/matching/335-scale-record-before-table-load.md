---
id: 335
title: Compute a record's byte offset before loading its table
status: works
problem: Retail scales a signed index before loading the table pointer, while an equivalent typed subscript loads the table first.
tags: [source-shape, pragma]
applies: [Wii/1.3]
demo:
related: [227, 333]
---

# 335. Compute a record's byte offset before loading its table

**Problem.** In case 10, mode 1 of `lb_menu_info_update`, retail sign-extends an icon index
and multiplies it by 12. It then loads the lobby world pointer, adds the table displacement
and adds the scaled index. The direct subscript added the index before the displacement.

**Why it happens.** A local for the unscaled index moves the signed load, but the multiplication
still belongs to the later subscript. With an explicit byte offset and propagation enabled,
MWCC still combined the two address calculations. The measured function needs both the earlier
scale and scoped `opt_propagation off`.

**How to work it.** Compare the order of the index load, scale and table load. When retail
computes a byte offset first, name it using the signed index and the record's actual size.
Take the table address through its owning field. Verify the placement of the table relocation
as well as the order and registers of the resulting instructions.

**Result.** Naming the unscaled index and table, disabling propagation, and correcting a
separate final guard left three instructions reordered. Moving the multiplication into the
offset initializer matched all 1,928 bytes and 43 relocations. The 524-byte sibling stayed exact.

**A row of a two-dimensional member array.** `pl_part_load_request` (Pl/player_control, Wii/1.3, scoped
`optimization_level 4`): retail reads `global->part_mem[owner][part]` as `add row,global,owner*0x2C; addi row,row,0x1C;
lwzx mem,row,part*4`, ours folded the member offset into the load (`add; add; lwz 0x1C`). A `row` local
(`row = global->part_mem[owner]; mem = row[part];`) together with a scoped `#pragma opt_propagation off` gives retail's
`addi`+`lwzx` (99.25 -> 99.55 %); the row local alone stays at 99.25 % and the pragma alone measures 98.83 %.

**Example.**

```cpp
s32 offset = self->icon_index_0x3C2 * (s32)sizeof(LbIconRec);
u8* entries = (u8*)lobby_world_block->entries_0x0E00;
rec = (LbIconRec*)&entries[offset];
```

For a two-dimensional table, check which index retail scales first. In
`pl_act_weapon_follow_up`, compute the signed column displacement with
`sizeof(s16)` before multiplying the weapon kind by the size of one row.
Scoped `opt_propagation off` keeps those two byte displacements separate.
The column shift precedes the kind load and the final access is
`lhax r5,r3,r4`. All 832 bytes and 37 relocations match.

In `lb_box_grid_draw`, two tables share a starting index. Keep the item
pointer typed and track the byte offset into the slot array separately.
Declare the item pointer, column table and offset in that order. Advance
the item pointer before adding `sizeof(IdValue)` to the offset. This puts
the two walks in r31 and r29 respectively and restores both increments.
All 2,356 bytes and 61 relocations match.
