---
id: 441
title: Retail's addi onto the second element of a fixed array is one counted loop over all elements
status: works
problem: retail reads element 0 of a fixed array through the object pointer, then materializes `addi` onto element 1 and reads the rest from that pointer; writing the elements out by hand keeps every displacement on the object pointer
tags: [source-shape]
applies: []
demo: 
---

# 441. Retail's addi onto the second element of a fixed array is one counted loop over all elements

**Problem.** Retail tests `page[0]` as `lhz r4,0x44c(r3)`, then `addi r3,r3,0x454` and reads the next four entries at
`0(r3)`, `0xc(r3)`, ... . Writing the five tests out (element 0 through the object, `page = &self->page[1]` for the
rest) keeps the displacements on the object pointer: no `addi`, 4 bytes short.

**Why it happens.** The pointer is the strength-reduced induction variable of a counted loop that the compiler then
unrolls completely.

**How to work it.** Write the single loop over every element: `for (j = 0, p = self->page; j < 5; j++, p++)`. An
indexed loop (`self->page[j]`) measured lower than the pointer walk here.

**Result.** `lobby/fn_802FA9A0` (Wii/1.3): `lb_barter_stock_add` 97.92 -> 100 (204 -> 208 B).

**Example.**

```
for (j = 0, page = work->page_0x448; j < 5; j++, page++) {
    if (page->item_0x00 == stock->item_0x00) {
        page->count_0x04 = stock->count_0x04;
    }
}
```
