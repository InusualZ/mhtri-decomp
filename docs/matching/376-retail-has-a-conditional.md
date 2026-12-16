---
id: 376
title: Retail has a conditional branch over a lone b where ours has one inverted branch: write the else arm that re-reads the tested field
status: works
problem: Retail has `beq then; b end` (4 bytes more); ours has one `bne end`
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 376. Retail has a conditional branch over a lone b where ours has one inverted branch: write the else arm that re-reads the tested field

**Problem.** Retail branches over a `b` that goes to the end. Ours has one inverted branch and is 4 bytes shorter. An `if` without `else`, a
ternary and an empty arm all give the single branch.

**Why it happens.** The other arm exists in the source. It assigns the value that the test has just loaded, so the compiler removes the
assignment but keeps the arm's jump.

**How to work it.** Do not load the field into the result before the test. Test the field itself, and assign it in the arm that keeps it. When
both the pair and the end of the function are involved, the source can also be an early return on an `||` condition (ideas 255 and 284).

**Result.** 100 % from: menu/menu_message `menu_scroll_init` 96.33, `menu_entry_window_draw` 98.69, `menu_choice_window_draw` 99.02;
NCD/ncdsystem `NCDGetLinkStatus` 98.31; MSL_C/alloc `Block_link` 98.69. The `||` form: lobby/lb_screen_step `lb_smith_pl_turn_step` 96.86
and Pl/pl_act_step `pl_frame_post_step` 99.47.

**Example.**

```c
result = reply[1]; if (result < 0) result = -1;                  /* bge end */
if (reply[1] >= 0) { result = reply[1]; } else { result = -1; }  /* blt else; b end */
```
