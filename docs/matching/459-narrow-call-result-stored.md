---
id: 459
title: A narrow call result stored raw into a parameter and extended at each use: the parameter is s8, not an s32 with casts
status: works
problem: Retail stores a narrow call result raw (`mr r28,r3`) into a parameter that each later use extends; ours adds `extsb r28,r3` at the call
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 459. A narrow call result stored raw into a parameter and extended at each use: the parameter is s8, not an s32 with casts

**Problem.** A function replaces its parameter with an `s8` call result (`index = my_player_no();`). Retail copies the
result raw (`mr r28,r3`) and every later compare extends it (`extsb r0,r28`); ours extends it once at the call
(`extsb r28,r3`). It looks like a register or peephole residual.

**Why it happens.** With an `s32` parameter and `(s8)index` casts at the uses, the assignment converts `s8` to `s32`
and MWCC emits the extension there. When the parameter is itself `s8`, the assignment is a same-type copy; MWCC keeps
narrow values unextended in their register and extends them where they are compared.

**How to work it.** When every use of a parameter casts it to the same narrow type, declare the parameter with that
type and drop the casts. Read the callers' declarations: a caller's prototype that already says `s8` is evidence.
Check that the callers still match, since the caller then narrows the argument.

**Result.** `menu/menu_message` `menu_list_fill` 99.09 -> 100 % (`s32 index` with three `(s8)index` casts -> `s8 index`;
`menu/menu_item.cpp`'s prototype already declared `s8 filter`). Measured 2026-12-25 with `mt.py tryvar`.

**Example.**

```cpp
u8 menu_list_fill(MenuListWork* self, s8 index) {     /* not: s32 index ... (s8)index < 0 */
    if (index < 0) index = my_player_no();            /* mr r28,r3 */
```
