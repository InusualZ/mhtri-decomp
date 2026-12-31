---
id: 267
title: A two-valued constant is an if/else: retail schedules the default li between the compare and its branch
status: works
problem: Retail's `li rX,default` sits between a `cmplwi`/`cmpwi` and its branch; ours loads it before the compared field.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
related: [18, 347]
---

# 267. A two-valued constant is an if/else: retail schedules the default li between the compare and its branch

**Problem.** Retail reads `lbz r0,F(r31); cmplwi r0,2; li r30,15; bne L; li r30,12`, ours
`li r30,15; lbz r0,F(r31); cmplwi r0,2; bne L; li r30,12`: one instruction moved, so objdiff scores an insert and a
delete although both objects have the same instructions.

**Why it happens.** `x = 15; if (c) x = 12;` gives the default its own statement ahead of the test, and the scheduler
keeps it above the load. An `if (c) x = 12; else x = 15;` puts the default in the fall-through block, and the scheduler
then fills the compare-to-branch slot with it, which is retail's order.

**How to work it.** Where the default `li` of a two-valued local is one slot early, rewrite the
default-then-override pair as an `if`/`else` (keep the branch order the target's `bne`/`beq` shows). It does not apply
when the default is also the value of a third path (`pl_act_status_step`'s `step = 1` measured -24.6 B), so measure.

**Result.** `Pl/pl_act_step` (Wii/1.3, `mt.py tryvar`): `fn_8025A7FC` +12.6 B, `pl_act_fishing`'s `limit` +12.6 B,
`pl_act_slinger_aim` 98.65 -> 100 (+8.0 B), `pl_act_turn_toward_target`'s yaw rate +7.8 B.
The same holds for a three-way choice and for a pointer: `em030_act7_0` (enemy/em030_prog, 98.38 -> 100 %) picks its motion
with an if / else-if / else chain, and `lb_screen24_step` (menu/get_pop_dat_ptr, 98.61 -> 100 %) picks its table with if/else.
Also `lb_eqshop_armor_page_build` (lobby/fn_801E0ADC, 98.35 -> 100 %).

**Limit.** When the two values are one apart and the test is against zero, the if/else becomes `neg`/`or`/`srwi`/`addi` and no measured
form gives `cmpwi; li; beq; li`. Measured on Network/PatInterface `sendNtcLayerUserTransfer` (96.23 %): preset, if/else, ternary, switch
and negated tests, with byte and word locals, under `opt_rebuildconditionals off` (two compares), `opt_generateconditionalassignments off`
(a jump between the arms), both together, and 19 other optimizer settings. Enum-typed arms kept the branch for the same shape in `hud/cockpit_quest` (idea 347).

**Example.**

```
if (self->field_0x128 == 2) {     /* not: threshold = 15; if (...) threshold = 12; */
    threshold = 12;
} else {
    threshold = 15;
}
```

**A two-constant argument.** `lb_city_filter_list_draw` (menu/menu_placeinfo, 98.25 -> 99.20 %, retail's size): a ternary passed to a
`u16` parameter loses retail's `clrlwi`. An if/else into a `u16` local keeps it.
