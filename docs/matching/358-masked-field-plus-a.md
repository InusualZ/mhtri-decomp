---
id: 358
title: A masked field plus a value scaled from its own low byte: compute the value first, then clear and add in place
status: works
problem: `x = (x & MASK) + f((u8)x)` masks the high part first, where retail takes the low byte first and masks after the multiply
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 358. A masked field plus a value scaled from its own low byte: compute the value first, then clear and add in place

**Problem.** A packed colour keeps its high bytes and gets a scaled low byte. Retail loads the word once, narrows the low byte and
multiplies it, and only then clears the low byte of the word. Ours clears it before the multiply.

**Why it happens.** In a single expression the left operand of the `+` (the masked word) is evaluated first. Separate statements fix
the order, and the compiler still loads and stores the field once.

**How to work it.** Put the scaled byte in a `u16` local, then `x &= MASK;` and `x += scaled;`.

**Result.** menu/menu_message `draw_sprite_blink`: 94.05 -> 99.76 %. What is left is the operand order of the `mullw`; swapping the
product, a `u32` local and an `s32` factor measure equal or worse.

**Example.**

```cpp
u16 scaled = ((u8)spr->color * alpha) >> 8;
spr->color &= 0xFFFFFF00;
spr->color += scaled;
```
