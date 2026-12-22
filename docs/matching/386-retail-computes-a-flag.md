---
id: 386
title: Retail computes a flag without a branch where ours skips one |=: write the else arm
status: works
problem: Retail has `cntlzw`/`neg`/`and` or a similar select; ours has a branch over one `ori`
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 386. Retail computes a flag without a branch where ours skips one |=: write the else arm

**Problem.** A flag bit is set under a condition. Ours branches over the `ori`, retail computes the result with no branch.

**Why it happens.** The compiler turned the lone `if` into a branch and the `if`/`else` with two assignments to the same variable into a
select.

**How to work it.** Check which value the variable has when the condition is false. Assign that value in an `else` arm. A conditional
expression was worse here.

**Result.** enemy/em_prog_support `lb_screen16_step`: 97.07 -> 100 %.

**Example.**

```cpp
if (selection == 0) { off_mask |= 2; }                        /* branch */
if (selection == 0) { off_mask |= 2; } else { off_mask = 0; } /* select */
```

**Two float clamps.** `kpad_read_dpd` (mh3_pad, 99.63 -> 100 %) wrote `x < -1 ? -1 : (x > 1 ? 1 : x)` for both coordinates. Retail is
an if/else-if chain into a local for each, stored after the chain; `y` is declared before `x` and assigned after the declarations.
