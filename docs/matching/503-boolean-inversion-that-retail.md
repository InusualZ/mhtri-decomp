---
id: 503
title: A boolean inversion that retail keeps branched is a plain if/else under a scoped global_optimizer off
status: works
problem: Retail flips a 0/1 flag with `cmplwi r,1; bne L; li r,0; b J; L: li r,1`; a plain `else` turns branchless (`subfic`/`or`/`srwi`) and `else if` adds a test retail never makes.
tags: [source-shape, pragma]
applies: [Wii/1.3]
demo: 
related: [120, 267]
---

# 503. A boolean inversion that retail keeps branched is a plain if/else under a scoped global_optimizer off

**Problem.** Retail inverts a flag that is known to be 0 or 1 with two branches and two `li`s. Our plain
`if (down == 1) down = 0; else down = 1;` compiles to the branchless `subfic`/`or`/`srwi` sequence (20 B lower), so an
earlier pass kept `else if (down < 1)`, which branches as retail does but carries one extra `bge` (4 B over retail's
size). The extra test is a branch retail's control flow never has.

**Why it happens.** The frontend optimizer (`global_optimizer`) sees that both arms assign a constant to the same
variable and rewrites the if/else into a conditional-value sequence. Retail's function was built without that
rewrite, so the arms stay branches. The `else if` only hides the pattern from the optimizer by adding a real test.

**How to work it.** Write retail's flow (a plain `else`, no extra test) and bracket only that function with
`#pragma push` / `#pragma global_optimizer off` / `#pragma pop` (idea 120). Measure the whole unit and check that the
size equals retail's: when the pragma instead adds a `b` between the arms (a `flag = 4; if (c) flag = 0;` default
choice), it is the wrong lever and stays out.

**Result.** `hud/cockpit` `ainpc_page_select_button_ck` 98.28 % (236 B) -> 100 % (retail's 232 B), +4.0 B on the
unit, no other row changes (`mt.py tryvar`). Ruled out on the same pass for the two-constant defaults of
`hud/cockpit_quest` `quest_targets_update_a`/`_b` and `cockpit_hunt_log_draw`: an if/else under the pragma scores
higher but grows each function by 4 B (a jump between the arms).

**Example.**

```
#pragma push
#pragma global_optimizer off
u32 ainpc_page_select_button_ck(CockpitPointerPage* st, u16 trigger, u16 hold)
{
    ...
        if (down == 1) {
            down = 0;
        } else {            /* not: else if (down < 1) */
            down = 1;
        }
    ...
}
#pragma pop
```
