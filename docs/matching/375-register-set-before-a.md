---
id: 375
title: A register set before a call and never used there is an argument that the local prototype dropped
status: works
problem: Retail sets or sign-extends r4..r10 just before a bl, and nothing there reads it; ours uses r0 or leaves it out
tags: [source-shape, symbols]
applies: [any]
demo: 
---

# 375. A register set before a call and never used there is an argument that the local prototype dropped

**Problem.** Retail computes a value into an argument register (`extsb r4,r0`) before a call that takes fewer arguments in our source. Ours
uses a scratch register, or does not compute the value. It looks like colouring.

**Why it happens.** The caller reaches the callee through a local declaration with too few parameters. Another declaration of the same
function, or its definition, has the full list.

**How to work it.** Compare the declaration that the caller sees with the definition. Read in the callee which of r3-r10 and f1-f8 are used
before they are written. Include the owner's header instead of the local declaration. Idea 178 is the same fault with the order of the
parameters, and idea 215 the opposite one.

**Result.** Pl/pl_act `fn_8027AF88` 99.87 -> 100 %: `cockpit_pointer_target_set(u16 id, s8 cell)` was declared with one parameter.

**More cases.** Pl/pl_act `pl_act_enter_raw` 99.92 -> 100 % (2026-12-25). Retail masks the `u16 mask` parameter
into r5 (`clrlwi r5,r31,16`) for the closing bit tests and sets no r5 before the three `Pl_net_send` calls. The mask
is the owner's third `u16` argument (`Pl_net_send(plw, 6, mask)`), which removed a two-parameter function-pointer
view.

**Example.**

```cpp
extern "C" void target_set(u16);        target_set(id);          /* extsb r0 */
extern "C" void target_set(u16, s8);    target_set(id, cell);    /* extsb r4 */
```
