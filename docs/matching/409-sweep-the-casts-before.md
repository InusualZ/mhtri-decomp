---
id: 409
title: Sweep the casts before the declaration orders: a narrowing cast is a colouring input
status: works
problem: A row that differs in registers or in one narrowing instruction, where regsim's best plan is the source's own order
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [156, 244]
---

# 409. Sweep the casts before the declaration orders: a narrowing cast is a colouring input

**Problem.** A row differs only in registers (or by a conversion), `mt.py regsim run` answers "the source's own order",
and permuting declarations finds nothing.

**Why it happens.** A cast that changes no value (`(u8)` on a `u8` return assigned to a `u8` local, `(u8)x` against
`(u16)(x & 0xFF)` in a product) still changes which temporary the front end creates, so it changes the web that is
coloured.

**How to work it.** Run `mt.py shapes -u <unit> -f <fn> --gens casts,stmt_order,decl_order,switch,compound` (seconds
per function) before declaration-order work. Treat a winner as a lead: rewrite it in the form a developer would write,
drop winners that add `volatile`, a widening to `s64` or a reversed constant compare, and check the function's size,
because a removed conversion can raise the score while making the code 4 B short.

**Result.** enemy/em033_prog `em033_area_roster_ck` 99.61 -> 100 (the `(u8)` cast on a `u8` return dropped);
lobby/fn_80212810 `lb_sprite_pulse_draw` 99.81 -> 100 (`(u16)(spr.color & 0xFF) * alpha` for `(u8)spr.color * alpha`).
Rejected: enemy/em025_prog `em025_head_track` and lobby/lb_pane_ui `lb_my_set_detail_draw` rose while losing 4 B.

**Example.**

```
u8 n = em_roster_kind_collect(a, buf, 0x10);   /* was (u8)em_roster_kind_collect(...) */
alpha = (u16)(spr.color & 0xFF) * alpha >> 8;  /* was (u8)spr.color * alpha >> 8 */
```

**More evidence (a widened local narrowed in its assignment).** In `hud/cockpit`, the row
`ainpc_page_cursor_in_box_ck` (504 B) swapped r7/r8 between the box's summed `y` and the `box->width` load.
The local was an `s16 y` assigned `cursor->y + box->pos.y + box->ofs_y`. Declaring it `s32 y` and assigning
`(s16)(cursor->y + box->pos.y + box->ofs_y)` keeps the value and the `extsh`, and gives retail's
colouring: 99.80 -> 100 %, at the same size. Declaration hill-climbs and statement orders could not move it.
