---
id: 252
title: A backward branch into another case's code: a for (;;) headed by that code, with the jumping case's label inside the loop
status: works
problem: Retail places a case after other cases and ends it with a `b` back to the start of an earlier case's code (or a step's `state = 0` re-entry lands on step 0's code, not on the dispatch); the fall-through or re-dispatch spelling puts the case in the wrong place and re-tests the state.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
related: [203, 213, 241]
---

# 252. A backward branch into another case's code: a for (;;) headed by that code, with the jumping case's label inside the loop

**Problem.** Retail's outer `switch` lays out case X's code (a shared body), then other cases, then case Y, whose
code ends with a `b` *backwards* to the first instruction of X's body. The fall-through spelling (`case Y: ...;
/* fallthrough */ case X:`) puts Y in front of X; the re-dispatch spelling (idea 203: `state = X; continue;` in a
`for (;;)` around the switch) re-tests the state. Both shift everything after them, and the register allocator
then colours the whole function differently.

**Why it happens.** A backward branch to the first instruction of a block is a loop back edge, and that block is
the loop's head. Idea 213's wall is a target in the *middle* of another case's code; a target at the *start* of
it can be a loop head. A `case` label may sit inside a nested block of the switch body (idea 241), including a
loop body, so the cases laid out between X and the back edge can live inside the loop.

**How to work it.** Make X's code the body of a `for (;;)` placed at X's case labels; move the cases that retail
lays out after X (up to and including Y) inside the loop, keeping their `case` labels at the switch's indentation;
close the loop after Y and follow it with `break;`. Every path of X's body must leave (`return`), Y's end falls to
the loop's back edge, and a `break` inside the loop leaves the loop, then the `break;` after it leaves the switch,
which is what each moved case's `break` did before. The same shape covers a nested step machine whose step N does
`step = 0; continue;`: put `for (;;)` right after `case 0:` so `continue` lands on step 0's code. Keep a one-line
comment above each such loop.

**Result.** `Network/network_pat_control` (Wii/1.3, -O4 by pragma, nopeephole): `updateNetworkPatControl`
92.69 -> 96.77 % (+464 B) with case 0x1F moved after 0x3/0xD inside a loop headed by the 0x19..0x1E body, then
96.77 -> 97.00 % (+26 B) with case 0x7's step 0 heading its step loop. `menu/menu_placeinfo` (Wii/1.3 -O3):
`lb_city_select_draw` 95.48 -> 99.08 % (case 5's search body heads the loop, cases 6 and 8 inside it, case 8's
fall-through is the back edge); `lb_community_select_step` 96.31 -> 97.75 % with the head deep inside nested `if`s
of an inner switch's case 2 and the next case label inside the loop, the jumping site a `continue;` from a third,
nested switch. `fn_80059550` (now `strap_screen_draw`) `strap_task` (Wii/1.3 -O3, nopeephole): 83.38 -> 95.40 % (3568 -> 3472 B of 3464)
with a head that is *not* a case's first code - the save-error entry retail lays out inside case 1, after its
prefix: the loop opens with `if (0) { case 1: ... }` (the loop entry's skip of it is dead, and `continue` chains
past it to the entry), the entry then runs into `case 2:`, and eleven failing steps in cases 1-6 `continue`; the
`for (;;)` around the whole switch it replaced hoisted the loop's constants into r22-r31. **Limit:** the loop lives inside the switch that owns the head, so a jump from a case of an
*outer* switch (both `menu_placeinfo` step machines' remaining sites) cannot reach it.

**Example.**

```
case 0x19: case 0x1A:
    for (;;) {                  /* the shared body heads the loop */
        if (...) { return; }
        update();
        return;
case 0x3:
        ...
        return;
case 0x1F:
        stepSubMachine();       /* falls to the back edge: re-enters the 0x19 body */
    }
    break;
```
