---
id: 472
title: A record address built in place in a saved register: test the element through the array, bind the pointer in the hit branch
status: works
problem: Retail forms an element address in place (`add r31,rB,r0; addi r31,r31,K`), ours through a volatile temporary (`add r3,rB,r0; addi r31,r3,K`).
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [221, 355]
---

# 472. A record address built in place in a saved register: test the element through the array, bind the pointer in the hit branch

**Problem.** In a search loop, retail computes `&base->array[i]` straight into the saved register that holds the
record pointer (`add r31,r28,r0; addi r31,r31,0xe00`). Ours puts the `base + i * size` sum in r3 and only the final
`addi` in r31. Same instructions, two register fields differ.

**Why it happens.** With `rec = &base->array[i]; if (rec->field == 0) { ... }` the pointer is the loop's only
address expression, and the allocator colours the intermediate sum as its own volatile node. When the test reads the
element through the array (`base->array[i].field`) and the pointer is bound in the hit branch, the two address
expressions share one computation and the sum is coloured with the pointer, in place.

**How to work it.** Where a loop binds a pointer to an element and then tests one of its fields, test the field
through the array and take the address inside the branch that uses it. A block-local pointer declared before the test
does not do it.

**Result.** `userdata_item` (Wii/1.3): `userdata_equip_box_add` 99.76 -> 100 (164 B, same size).

**Example.**

```
for (i = 0; i < cap; i++) {
    if (user->equip_box_0x0E00[i].kind == 0) {     /* not: rec = &...[i]; if (rec->kind == 0) */
        rec = &user->equip_box_0x0E00[i];
        equip_record_copy(rec, equip);
        equip_record_register(rec);
        return i;
    }
}
```
