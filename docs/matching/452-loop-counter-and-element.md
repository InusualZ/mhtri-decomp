---
id: 452
title: Loop counter and element pointer swap registers: index the array and let the compiler strength-reduce it
status: works
problem: A loop's counter and element pointer take each other's saved registers when the source walks the pointer by hand
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 452. Loop counter and element pointer swap registers: index the array and let the compiler strength-reduce it

**Problem.** A search or removal loop compiles to the right instructions, but the counter and the element pointer are in
swapped registers.

**Why it happens.** A hand-walked pointer is a named variable coloured with the other locals. An indexed element makes
the pointer an induction temporary the compiler creates after the counter.

**How to work it.** Replace `p = &a[n - 1]; for (i = n - 1; i >= 0; i--, p--)` with
`for (i = n - 1; i >= 0; i--) { p = &a[i]; ... }`. Keep it only when it scores higher: in other loops the hand walk is
retail's form.

**Result.** `userdata_item` `item_box_take` 98.95 -> 100 %. menu/menu_placeinfo `lb_city_list_draw` 99.59 -> 100
(`city = &work->cities_0x024[i];` at the loop top in place of `city++` in the `for` header, 2026-12-31).

**More cases.** `Network/NetworkSessionStable` `move` (Wii/1.3): the first slot loop's `slot++` cursor coloured r19
against retail's r24; `slot = &slots_14828[index];` at the loop top makes it the strength-reduced cursor, coloured
first (r24), 99.41 -> 99.43 % at the same 4968 B.

**Example.**

```
for (i = cap - 1; i >= 0; i--) {
    slot = &user->box_0x180[i];
    ...
}
```
