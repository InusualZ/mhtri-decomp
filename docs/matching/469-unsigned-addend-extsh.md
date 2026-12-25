---
id: 469
title: An extsh of an s16 parameter right before an addi: the constant added is unsigned
status: works
problem: Retail sign-extends an s16 parameter again (`extsh r3,r19; addi r0,r3,0x20`) before adding a constant, where ours adds straight from the parameter's register; every other sum of that parameter matches.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 469. An extsh of an s16 parameter right before an addi: the constant added is unsigned

**Problem.** One sum of an `s16` parameter re-extends the parameter (`extsh r3,r19; addi r0,r3,0x20; extsh r30,r0`).
Ours adds straight from the parameter's register (`addi r0,r19,0x20`), 4 B short. The other sums of the same
parameter (`x + width`, `x + 192`) have no `extsh` in either object.

**Why it happens.** With a signed `int` constant, MWCC knows that the promoted `s16` is already in range and skips
the extension. An unsigned operand (`32U`, a `sizeof`, an `unsigned` constant) converts `x` to `unsigned int`. That
conversion is spelled as a sign extension of the parameter, which the later `(s16)` narrowing does not remove.
Casting `x` or the sum to `s16` or `s32` changes nothing.

**How to work it.** Make the addend unsigned (`x + 32U`, or the unsigned constant or `sizeof` the original likely
used). The result is narrowed back to `s16`, so the value does not change.

**Result.** hud/layout `draw_title_window` 99.54 -> 100 % (912 -> 916 B), the unit 94/94 and flipped Matching.
`(s16)x + 32`, `(s32)x + 32`, `x + (s16)32` and `(s16)(x + 32)` all stayed at 99.54.

**Example.**

```
s16 x32 = x + 32U;    /* extsh rX,rx; addi r0,rX,32; extsh */
```
