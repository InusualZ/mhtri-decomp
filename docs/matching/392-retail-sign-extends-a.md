---
id: 392
title: Retail sign-extends a byte whose definitions are all constants: keep it as u8 and read it through (s8) casts
status: works
problem: Retail has `extsb` before a compare and before a call; ours has neither, and the function is 4 to 8 bytes short
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 392. Retail sign-extends a byte whose definitions are all constants: keep it as u8 and read it through (s8) casts

**Problem.** A signed byte is set to one of a few constants and then compared and passed on. Retail extends its sign at each use, ours does
not.

**Why it happens.** The compiler sees that each constant already fits an `s8`, so it drops the extension. An unsigned byte that is read as a
signed one still needs it.

**How to work it.** Declare the local as `u8`, with 0xFF for "none", and cast it to `s8` at each use. Casts on an `s8`, `s16` or `s32` local
change nothing.

**Result.** menu/menu_combo `menu_equip_panel_draw`: 96.18 -> 97.22 %, 588 -> 592 bytes, which is retail's size. One difference remains:
retail loads -1 where this form loads 0xFF.

**Example.**

```cpp
s8 prompt = -1;   if (prompt >= 0) { show(prompt); }           /* no extsb */
u8 prompt = 0xFF; if ((s8)prompt >= 0) { show((s8)prompt); }   /* extsb at both uses */
```
