---
id: 360
title: Same-size code with a float converted from another register: the call passes its arguments in the wrong order
status: works
problem: The code has retail's size and instructions, but the `xoris`/`lfd` integer-to-float conversion reads a different argument register
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 360. Same-size code with a float converted from another register: the call passes its arguments in the wrong order

**Problem.** A function that forwards its parameters to another one scores in the high nineties with a few registers exchanged. It
looks like register colouring, but the value that retail converts to float is not the one ours converts.

**Why it happens.** When the callee takes both integers and floats, C converts silently, so two exchanged arguments still compile
and cost the same instructions.

**How to work it.** In retail, find the register that feeds the conversion and trace it back to the incoming parameter: that parameter
belongs in the callee's float slot. Check the other arguments against the prototype in the same way before trying declaration orders.

**Result.** Pl/pl_act `fn_8026A178`: 97.21 -> 100 %. Its residual had been recorded as scheduling. The call is also
corrected in meaning: the motion id had been passed as the float.

**Example.**

```cpp
/* (..., s32 c, f32 d, s32 e, u32 f, f32 g) */
mhchar_motion_layer_set(chr, layer, 0, ofs, motion, a, b, id, d, one);   /* not: a, id, d, b, one */
```
