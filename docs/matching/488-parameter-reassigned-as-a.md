---
id: 488
title: A parameter reassigned as a loop's second induction value colours below the counter: walk it with its own local declared first
status: works
problem: A loop that steps a counter and a second value together has the two in r30/r31 where retail has them in r31/r30, the second value being a parameter the loop reassigns (`for (i = 0, index = f(index); ...; i++, index++)`), and no declaration order of the counter moves it.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [222, 397, 243]
---

# 488. A parameter reassigned as a loop's second induction value colours below the counter: walk it with its own local declared first

**Problem.** A function's parameter keeps a saved register (`mr r31,r3` in retail) and a late loop steps a counter
and a value derived from the parameter. Ours puts the parameter in r30 and the counter in r31, retail the other way
round, and every instruction of the loop that names either differs. Declaring the counter elsewhere does not help:
the parameter's node is always numbered first.

**Why it happens.** MWCC colours the nodes in descending virtual-register number and numbers the parameters below
every local. A parameter that the loop reassigns stays the parameter's node, so it is coloured after the counter
(ideas 243/244). A separate local for the stepped value is a node of its own; declared before the counter, it is
numbered above it and coloured first. The parameter then keeps its own live range up to the loop.

**How to work it.** When retail keeps the parameter in the top saved register and the loop's value in the same
register, give the stepped value its own local, declared ahead of the counter, and read the parameter only in its
initialiser. Check the increment order in the `for` header too: MWCC emits the comma operands in source order, so
match retail's `addi` order (`slot++, i++` when retail bumps the value first).

**Result.** `light/light` (Wii/1.3): `light_set_default_select` 99.62 -> 100 (736 B both). The new `slot` local
alone gave 99.89 (the two `addi`s in the wrong order); `slot++, i++` closed it. Unit 99.6814 -> 99.7023.
The same unit's `light_init` is the indexed-array form of it: `objs[i].Clear()` made the strength-reduced walker a
compiler temporary coloured below `w`; a named `obj` walker declared first and `i` second, stepped `obj++, i++`,
gives retail's colours (99.58 -> 100, 428 B; with `i++, obj++` the two `addi`s come out swapped, 99.79). Unit
99.7023 -> 99.7156. Idea 110's counter-first order is the default, not a rule: copy retail's `addi` order.

**Example.**

```
s32 slot;                                   /* declared before `i`: coloured first, r31 */
s32 i;
...
for (i = 0, slot = (index - 3) * 4 + 5; i < 4; slot++, i++) {
    set.SelectLightObj(i, slot);
}
```
