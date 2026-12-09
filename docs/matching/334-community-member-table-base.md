---
id: 334
title: Identify a nested table from its loop displacements
status: works
problem: The loop stride and fields agree with retail, but the displacements for several fields differ by the same amount.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo:
related: [332]
---

# 334. Identify a nested table from its loop displacements

**Problem.** In the community reply of `NetworkLayerPat::reflect`, the compiled member loop used
`+0x120` for the first friend record and `+0x155` for its valid byte. Retail used `+4` and `+0x39`.

**Why it happens.** Both pairs differ by `0x11C`, the offset of `NetFriendTable` inside
`NetCommunityRec`. Retail also stores the member count at offset zero from its base. All three
accesses identify the address the compiler kept in a register.

**How to work it.** Compare displacements from the same base in the final trace and the original split
object. Look up the common difference in the owner type. Give the loop a pointer to that subobject,
use it for the related accesses and verify the surrounding constructors and destructors before
changing a member type. In this case embedding the combined roster also reproduced the session
displacement but lowered the community destructor from 100% to 91.666664%.

**Result.** The member-table pointer restored the entry, valid-byte and count displacements.
Reordering six loop increments into retail order raised the function from 99.18539% to 99.20053%.
Adding the pointer raised it to 99.20588%. Keeping the community batch length in the existing
local `n` raised it to 99.27273%. The function stayed at 8,964 bytes and the 157 sibling scores
were unchanged. The session base and three city-row instructions remain residuals.

**Example.**

```cpp
members = &community->members_0x011C;
// After importing the returned members, clear the remaining slots.
for (; j < 100; j++) {
    members->entries_0x004[j].valid_0x35 = 0;
}
members->count_0x000 = row->memberCount_000;
```
