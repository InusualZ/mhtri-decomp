---
id: 509
title: A column's label x and text x are two locals: an s32 label sum keeps a callee-saved register and the label's extsh becomes mr
status: works
problem: Retail computes a column x into a callee-saved register that dies at once (`addi r18,r3,0x5a ; extsh r26,r18`) and later passes the label `mr r3,r26`; ours puts the sum in r0 and the rest of the function's registers shift.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [185, 469, 470]
---

# 509. A column's label x and text x are two locals: an s32 label sum keeps a callee-saved register and the label's extsh becomes mr

**Problem.** A list dialog derives each column's header label x and its row-text x from the dialog title's x. Retail
computes the sum into a callee-saved register (`addi r18,r3,0x5a`) that the final code uses only once, by the next
`extsh r26,r18`. The label call then reads `mr r3,r26`. Ours computes the sum in `r0`. Every instruction matches, but
the register choice is a mystery under the colouring model, because a value that dies at once takes a volatile register.

**Why it happens.** MWCC runs a common-subexpression pass after register allocation (`backend-23` in the
`tools/mwcc-debugger` dump). In retail's source the label call narrowed the unextended `s32` sum itself (`extsh r3,r18`
after `bl LbStr`). That use kept the sum live across a call, so the allocator gave it a callee-saved register. The
pass after allocation then saw that `r26` already held the same `extsh` and rewrote the label's `extsh` to `mr r3,r26`.
That removed the only trace of the long live range. With a single `s16` local the frontend shares the narrowed value at
once, and the sum is a short temporary.

**How to work it.** When a derived sum sits in a callee-saved register whose only visible use is the next `extsh`, look
for a later `mr rA,rB` from that `extsh`'s target. Split the column into an `s32` label x (the sum, passed to the label
call) and the `s16` text x (`text = label; ... text += 8;`). Write each pair in retail's order, sum then copy. The
two registers retail picks (r18, r19 here) are lower handed-out callee-saved registers that no neighbour holds, so the
`s32` locals are declared next to the locals that share those registers. Run `mt.py regsim run` for the rest of the
order.

**Result.** menu/menu_placeinfo `lb_community_list_draw` 99.75 -> 100 (`event_label_x`/`count_label_x` declared after
`text_y`, plus `name_x` as both label and text x), `lb_community_list_ex_draw` 99.85 -> 100 (`count_label_x`, its
r16). The same pass made one variable of the name column's label x and text x (`name_x = x; name_x += 0x14; ...
name_x += 10;`). That takes `name_x` off `x`'s register, and regsim then finds an exact declaration order.
`lb_city_list_ex_draw` 99.39 -> 100 and `lb_city_member_list_draw` 99.18 -> 99.48. `cmpaddr` worse [] (2026-12-31).

**Example.**

```c
s32 event_label_x;
...
name_x = x;
name_x += 0x14;
event_label_x = name_x + 0x5A;     /* addi r18,r3,0x5a : live to the label call before allocation */
event_x = event_label_x;           /* extsh r26,r18 */
put_frame_label(event_label_x, 0x5C, 0x162, 0, 0, (s8*)LbStr(0, 0x271));   /* extsh r3,r18 -> mr r3,r26 */
name_x += 10;
event_x += 8;
```
