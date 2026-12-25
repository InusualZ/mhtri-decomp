---
id: 446
title: A second int-to-float conversion that reuses the first one's stack slots is one inline helper holding the conversion
status: works
problem: retail has a smaller frame than ours and two `0.001f * (f32)(int)` conversions share one pair of stack slots, while ours allocates a second pair for the later one
tags: [source-shape, allocator]
applies: []
demo: 
---

# 446. A second int-to-float conversion that reuses the first one's stack slots is one inline helper holding the conversion

**Problem.** `stwu r1,-0x60(r1)` in retail against `-0x70` ours; the conversion in a later block stores to fresh
slots (`0x40`/`0x48`) where retail reuses the first conversion's (`0x30`/`0x38`).

**Why it happens.** Each conversion written in the body gets its own temporaries. Conversions that come from the
same inline helper reuse them.

**How to work it.** Put the repeated conversion in a `static inline` helper taking the integer operands, and call it
at every site. Passing the two factors measured better than passing their product.

**Result.** `lobby/fn_8030121C` (Wii/1.3): `lb_barter_gauge_draw` 99.80 -> 100.

**Example.**

```
static inline s16 lb_barter_gauge_width_get(u16 points, s16 width)
{
    return 0.001f * (f32)(points * width);
}
```
