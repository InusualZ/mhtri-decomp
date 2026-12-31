---
id: 499
title: A two-load sum written as an assignment and a self add renumbers the address temporaries around it
status: works
problem: The two halfword loads of a sum and the compare after them match, but the element address and a pointer chosen just before take r4/r5 where retail has r3/r4
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [289, 18]
---

# 499. A two-load sum written as an assignment and a self add renumbers the address temporaries around it

**Problem.** `total = save->capture[m] + save->kill[m];` compiles to `add r4,r30,r0; lhz r3,..(r4); lhz r0,..(r4)`
with the table pointer picked just before in r5; retail forms the element address in r3 and the pointer in r4. Every
operand order of the one-expression sum keeps the higher numbers (the kill-first order also swaps the loads).

**Why it happens.** Not confirmed with a PCode dump; the likely cause: the one-expression sum makes the frontend number the element address and the two loads as one
expression tree; splitting it into an assignment of the first load and a second statement that adds the other load to
the variable gives the address its own earlier temporary, which the volatile colouring then puts below the pointer.

**How to work it.** Write the first operand into the destination, then `x = x + y` in a second statement. `x += y`
on a `u16` destination measured lower (98.62) than both forms; `x = y + x` gives the same bytes as `x = x + y`.

**Result.** `lobby/fn_80219260` `lb_award_rows_apply` 99.43 -> 99.83 (348 B, same size; `mt.py tryvar`, 2026-12-30). The
add's operand order still differs (retail adds the first-loaded count as the second operand).

**Example.**

```cpp
total = save->capture_count_0x3AC0[monster];
total = total + save->kill_count_0x39C0[monster];   /* not one `a + b` expression */
```
