---
id: 200
title: A compound assignment keeps a float product's operand order: x *= c is fmuls x,c
status: works
problem: Retail's `fmuls fD,fX,fC` (value first, constant or factor second) comes out as `fmuls fD,fC,fX` from both `x = x * c` and `x = c * x`, or the two loads of an `fadds` swap registers, and no operand order in the expression moves it.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [18, 151]
---

# 200. A compound assignment keeps a float product's operand order: x *= c is fmuls x,c

**Problem.** The first divergence is a float multiply (or add) whose two source registers are swapped against
retail - `fmuls f0,f1,f0` where retail has `fmuls f0,f0,f1` - often with the loads before it in the other order
too. Writing the operands the other way round changes nothing: `x = x * c`, `x = c * x` and `(a - b) * t` and
`t * (a - b)` all compile to the same instruction.

**Why it happens.** MWCC puts a binary float expression's operands in its own canonical order, so the source order
of `a * b` is not observable. A compound assignment (`x *= c`, `d *= t`) is lowered as an update of `x`, which keeps
`x` as the first operand. A value the expression reads through a local is likewise loaded before the constant it is
combined with (`f32 ground = p->y; ... 300.0f + ground` loads `p->y` first).

**How to work it.** When the residual is only the operand order (or the load order) of one `fmuls`/`fadds`, rewrite
the expression as an update: `y *= k;` for `y = y * k`, or a local `d = a - b; d *= t; r = d + b;` for
`r = (a - b) * t + b`. For an add whose field load comes first in retail, read the field into a local. Measure each
statement on its own; a rewrite that turns an expression into a store and a reload is a regression.

**Result.** `camera/camera_main`: `camera_lobby_viewport_fit` 98.03 -> 100 % (`y *= 0.93333334f;` for
`y = (f32)y * 0.93333334f;`), `camera_dcm_step` 99.63 -> 100 % (`d = key->roll - key[-1].roll; d *= t;
cam->roll = d + key[-1].roll;`), `camera_follow_dive_ck` 98.54 -> 100 % (the ground height through a local before
`300.0f + ground`). `.sdata2` byte-identical before and after.

The same holds for an integer `mullw`: hud/cockpit_quest `quest_mark_draw` 99.80 -> 100 % with `u32 scaled = (u8)rec.color;
scaled *= alpha;`. In menu/menu_message `draw_sprite_blink` the update fixes the `mullw` but moves the 16-bit narrowing (94.88 against
99.76 %), so it is not kept there.

**More cases.** `lb_barter_price_scale` 98.57 -> 100 % (`f32 value = price; f32 scale = rate; scale *= 0.01f; value *= scale;`, the single expression kept both products in f0); `fn_8010BDE4` 99.58 -> 100 % (`x *= -1.0f` for `x = -1.0f * x`); lobby/lb_equip_page `lb_ship_order_commit` 99.71 -> 100 % (integer: `cost = price; cost *= n; pay(-cost);` keeps the negate in the argument register); `calc_dpd_variable` 99.97 -> 100 % (`m = half * (a + b);` in one statement, where `m = a + b; m *= half;` reverses the `fmuls`); menu/menu_item_effect `eft027_move` 99.89 -> 99.93 % (`r = a->x; if (d < r * a->x)` for a factor read twice); `put_menu_cursor` 99.79 -> 100 % and `draw_sprite_blink` 99.76 -> 100 % (`u16 v = (u8)color; v = (v * scale) >> 8;` puts the byte first in the `mullw`).

**Example.**

```
s16 h;  h = (f32)h * 0.93333334f;   /* lfs f1,k ; fmuls f0,f1,f0 */
s16 h;  h *= 0.93333334f;           /* lfs f1,k ; fmuls f0,f0,f1   (retail) */
```

**The other direction.** PMIC/pmic `PMICFilterSamples` 99.59 -> 99.69 %: the two absolute values `magL *= -1.0f;` were
the wrong spelling and `magL = magL * -1.0f;` colours as retail. Try both forms per statement.
