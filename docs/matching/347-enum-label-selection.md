---
id: 347
title: Use an enum to keep a branch between consecutive label IDs or a zero and a constant
status: works
problem: An integer ternary or if/else produces subfc/subfe, neg/or/srawi/andc or cntlzw while retail loads the default between the compare and its branch.
tags: [source-shape]
applies: [Wii/1.3]
demo:
related: [240, 261, 267]
---

# 347. Use an enum to keep a branch between consecutive label IDs or a zero and a constant

In `cockpit_take_menu_draw`, the item count selects one of two sprite
labels. Retail compares the count to ten, loads the two-digit label,
then branches over the single-digit label when the count is at least ten.

Initializing the default before the test moves its load ahead of the
count load. A ternary with plain integer IDs makes MWCC compute the
selection with carry instructions. The resulting function is 12 bytes
too large. Even the two-arm `if` from entry 267 takes that path here.

Give the labels a common enum type and keep both arms in that type.

```cpp
enum TakeCountLabel { SingleDigit = 0xE7A, DoubleDigit = 0xE7B };
TakeCountLabel id;
id = pair.count < 10 ? SingleDigit : DoubleDigit;
```

Wii/1.3 checks for adjacent integer constants when lowering a conditional.
The enum arms avoid that rewrite. Test the direction of the comparison
as well. Swapping the arms and using `>=` left three words different.
The form above matched all 1,600 bytes and 79 relocations.

**A zero arm.** The same holds when one arm is zero. An integer `c ? 0 : 4` (or an if/else, a `switch`, early returns, a
`u8`/`s8`/`s32` local, an inline helper's `return`) is lowered to `neg`/`or`/`srawi`/`andc` (test against zero) or
`subi`/`subfic`/`nor`/`srawi`/`andc` (test against a constant); the default-then-`if` form keeps the branch but loads the
default before the compare. Enum-typed arms keep retail's `cmpwi r3,0; li r0,4; beq; li r0,0`. The enum can be the
return type of the inline helper:

```cpp
enum HudNoticeFlag { HUD_NOTICE_FLAG_NONE = 0, HUD_NOTICE_FLAG_HIDE = 4 };
static inline HudNoticeFlag quest_mark_notice_flag_get(s32 visible) {
    return visible != 0 ? HUD_NOTICE_FLAG_NONE : HUD_NOTICE_FLAG_HIDE;
}
```

`hud/cockpit_quest` (Wii/1.3, `mt.py tryvar`): `quest_targets_update_a` 96.55 -> 100, `quest_targets_update_b` 96.67 -> 100,
`quest_gauge_update` 99.12 -> 100 (`hidden == 1 ? NONE : HIDE`, `cmplwi r3,1; li; bne; li`), `cockpit_item_list_entry_draw`
98.75 -> 100 (`count < 10 ? ONE_DIGIT : TWO_DIGITS` as the helper's return), and `cockpit_hunt_log_draw` 97.53 -> 100 (the
ternary in the call argument: `entry->count > 99 ? THREE_DIGITS : TWO_DIGITS`). A probe of the same shapes under Wii/1.0,
1.1, 1.5, 1.6, 1.7 and 0x4201_127 lowers the integer forms branchless too, so the version is not the cause, and none of
`optimize_for_size`, `opt_rebuildconditionals off`, `optimization_level 1`-`4` or the `opt_*` switches keeps the branch
(`scheduling on` does, but it reschedules the rest of the function). The enum does not help a pointer select: its
result is still a backend temporary.
