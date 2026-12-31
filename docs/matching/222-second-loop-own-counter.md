---
id: 222
title: Two loops sharing one counter swap two saved registers: give the second loop its own counter
status: works
problem: A function with two loops over the same counter variable has two saved registers swapped (the counter against a parameter or a result) while every instruction is otherwise identical; declaration orders do not move it.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [165]
---

# 222. Two loops sharing one counter swap two saved registers: give the second loop its own counter

**Problem.** `for (index = 0; ...) {...} for (index = 0; ...) {...}`: the counter takes r26 and a saved parameter
r29 where retail has them the other way round; `permdecl` over the declarations finds no better order.

**Why it happens.** One variable used by both loops is one live range web spanning both, and it is coloured with the
union of both loops' interference. Two variables are two webs, each coloured on its own, so the counter of the first
loop no longer competes with values that only live in the second.

**How to work it.** Give the second (or every later) loop its own counter variable of the same type
(`s8 j;`), then re-run `permdecl`/`hill` over the declarations - the separate web often needs one more order change
to land on retail's numbers. Also try naming a slot pointer that one loop derives as a block-local of that loop.

**Result.** `Network/NetworkSessionStable` `sendStream` 99.83 -> 100.00 (second loop on `j`);
`setNetworkConnectionEvent` 99.65 -> 99.97 (relay loop on `j`, the delivery loop's slot as a block-local `frame`,
then one declaration move found by `hill`).
Also `lb_screen26_trade_list_draw` (lobby/lb_server_sel_trans): the second counter, declared first, 99.71 -> 100 %.
Block-scoped `for (u32 i ...)` counters are separate webs too, numbered in declaration order; `regsim run` names the
order. A later loop's counter declared before the earlier one's closed `ef/eft052` `eft052_place` (99.71 -> 100,
`s32 j; s32 i;` ahead of `work`) and `sound/mhchar` `mhchar_model_create` (99.89 -> 100, the material loop's `mat`
declared before the motion block). In `ef/eft_slot` `eft_slot_linked_state_change` (99.42 -> 100), one scan in a
function-wide `i` got its own counter `n`, declared first.

**Spotting it from regsim.** `regsim run` prints `note: rNN is rA xN, rB xM in retail: not used as a target` when
one of our nodes maps to two retail registers, and a plan's `declare r@NNNN as a local` whose first sight is the
counter's `li rNN,<start>` is the shared counter's second web. Both point at a loop that wants its own counter.
`lobby/lb_equip_page` `pl_rig_model_setup` (the note: `i` is retail's r25 and r28; a `u8 j` for the hair loop
declared after `mdl`) and `pl_rig_slot_bind` (`li r38,1`; a `u32 i` between `mdl` and `node`) 99.82/99.85 -> 100;
`lobby/fn_80212810` `lb_kakou_weapon_flags_get` (`li r46,0`; the room loop on `k`, then regsim's order moving `deco`
ahead of `room`) 99.81 -> 100.

**Example.**

```
for (index = 0; index < 4; index++) { selected[index] = ...; }
for (j = 0; j < 4; j++) { if (selected[j] != 0) { ... } }   /* was `index` again */
```

If a separate counter leaves the swap in place, check which other
locals both loops write. In `equip_skill_trees_list`, the bowgun loop
also shared its point total with the first loop. Declaring a separate
total and counter after the frame pointer puts the frame in r30, the
total in r29 and the counter in r28. All 1,200 bytes and 23 relocations
match.

## Check increment order in each loop

In `skill_table_body_draw`, the first loop walks eight active skills.
Declare the row pointer and active-tree pointer before the counters.
Fetch the table first, then initialize the counter, row pointer and
active-tree pointer in that order. Advance the row pointer at the end
of the body, before the counter and active-tree increments in the
`for` clause. The counter now uses r26 and the active-tree pointer r20.

The following loop instead indexes `trees[start]` and increments
`start` before `drawnRows`. This lets MWCC compute the tree address
after the row offset and restores the order of the three increments.
Together the loops match 2,176 bytes and 74 relocations.

**More evidence (a counter reused after an unrelated loop, found by shapesearch and the hill).** In
`quest/quest_entry`, the row `quest_monsters_spawn` (1296 B) reused the spawn loop's `k` for the release block's
key-row scan. That scan's result is also the element index that the block writes. Two steps took the row from
98.81 to 100 % at the same size. First, `mt.py shapes` (`decl_order:decl_front_8`, 99.38) and the hill
(99.81) moved `list` up beside `i`. Second, the release block got its own `key` counter, declared between `i`
and `list` (100). The scan's unrolled `li` run then takes retail's r30. With one shared counter, it took r31.

## Two collision grids

In `pl_coll_sweep_ck`, split the second grid's coordinates, counters,
polygon and list pointer as a group. Declare the list and polygon
before its counters. The second grid then matches all 22 affected words.
The Wii/1.3 debugger reproduced the baseline instructions. Verify the
actual candidate with this unit's pinned Wii/1.0 compiler.
