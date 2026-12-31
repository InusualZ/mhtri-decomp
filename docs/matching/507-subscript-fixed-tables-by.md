---
id: 507
title: Subscript fixed tables by the loop counter instead of walking pointer locals: strength reduction then colours the walkers in retail's order
status: works
problem: A loop over two fixed tables and a record array keeps its three induction pointers in callee-saved registers that swap pairwise against retail (r28/r30).
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [110, 244, 461]
---

# 507. Subscript fixed tables by the loop counter instead of walking pointer locals: strength reduction then colours the walkers in retail's order

**Problem.** `for (i = 0, row = tbl_a, full = tbl_b; i < n; row++, full++, i++)` plus `w->blink[i]` gives retail's
instructions, but the `tbl_a` walker and the strength-reduced `w->blink` walker swap saved registers.

**Why it happens.** Named pointer locals are numbered on the locals' tier, the strength-reduced `w->blink[i]` pointer
on the backend's, so the backend walker is coloured first. When every table is subscripted by `i`, strength reduction
creates all three walkers itself, in one tier and in retail's order.

**How to work it.** Drop the walker locals and write `tbl_a[i]`, `tbl_b[i]`; the loop still steps three pointers.
A named walker for the third table instead (a regsim-ordered declaration) costs bytes.

**Result.** `lobby/lb_quest_screen` (Wii/1.3, -O3): `note_trade_slots_draw` 99.66 -> 100, 468 B either way.

**Example.**

```
for (i = 0; i < w->slot_count_0x36; i++) {
    get_lsp_data(note_slot_row_tbl[i], &pos);    /* was get_lsp_data(*row, &pos) with row++ */
```
