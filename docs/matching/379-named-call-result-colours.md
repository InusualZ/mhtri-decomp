---
id: 379
title: A named call result colours below retail's: pass the call directly as the argument
status: works
problem: Two saved registers are exchanged; one holds the result of a call that another call uses later
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 379. A named call result colours below retail's: pass the call directly as the argument

**Problem.** A string or pointer from one call must survive a second call, and is then the last argument of a third one. Ours keeps it in
another saved register than retail, and no declaration order changes that.

**Why it happens.** A named local is coloured with the other locals. The compiler evaluates arguments from right to left, so a call
written as the last argument also runs first, but its result is a temporary with its own place in the colouring order.

**How to work it.** Check that retail makes the call first. Then remove the local and write the call as the argument.

**Result.** lobby/fn_801E7530 `lb_farm_seed_info_draw`: 99.51 -> 100 %; all 120 declaration orders had failed. lobby/lb_pane_ui `fn_801ED464` 99.44 -> 100 % and `fn_801EDB34`
99.57 -> 100 % (a `limit = userdata_pouch_size(side)` local before `item_pair_index_find`; the `id`/`limit` pair had swapped
r30/r31, and the declaration permutations had failed).

**More cases.** `Network/NetworkSessionStable` `moveOutOfBand` 99.61 -> 100 %: the two `networkStreamWriter_size`
results named `size5C`/`size44` before the log call coloured `size44` r25 (and swapped the queue pointer and the
index multiply) against retail's r28; passing both calls as the log call's arguments matches, the right-hand one
evaluated first as in retail.

**Example.**

```cpp
unit = LbStr(1, 0x2C); sprintf(text, fmt, price_get(seed), unit);
sprintf(text, fmt, price_get(seed), LbStr(1, 0x2C));
```
