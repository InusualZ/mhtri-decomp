---
id: 406
title: A field of a looked-up record passed to a call: hand the record to an inline helper so the result stays in r4
status: works
problem: Retail keeps a lookup's record pointer in r4 (`mr r4,r3; mr r3,rX; lbz r4,0x14(r4)`), ours loads the field off r3 first (`lbz r0,0x14(r3); mr r3,rX; extsh r4,r0`).
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 406. A field of a looked-up record passed to a call: hand the record to an inline helper so the result stays in r4

**Problem.** `check(user, find(kind, id)->field)`: retail moves the lookup's result into r4, sets r3, then loads the
field through r4. Ours loads the field into r0 off r3, then sets r3 and copies (or extends) r0 into r4.

**Why it happens.** Written in the argument list the load is evaluated with the result still in r3. A `static inline`
helper that takes the record pointer as its second parameter binds the result to the parameter's register first, and
the load happens inside the body.

**How to work it.** Add a one-line helper `check_field(user, const Record* r) { return check(user, r->field); }` and
call it with the lookup as the argument. A comma assignment to a local inside the `&&` chain is not needed.

**Result.** `lobby/fn_80212810` `lb_kakou_icon_build` 96.98 -> 98.74 with the helper, 98.92 with the clearing loop
indexed (`out[i]`, `prices[i]`) instead of walking two named pointers.

**Note on the member-address shape.** The same sweep (game code, rows under 2000 B) tried the member-address local of
`src/WUD/wud.cpp` (`T** nextp = &node->next`) and its relatives (element pointer, reference, pointer-to-row, inline
helper taking `&base->field`) on `lb_barter_stock_add`, `updatePlayerRecord`, `pl_part_load_request`,
`SetNrmMapMtx`, `hit_life_update`, `equip_record_wear` and `arena_result_next`: each compiled to the same object or a
lower score, so a retail `addi rX,rY,off` + `0(rX)` in these rows is not reached by naming the address alone.
