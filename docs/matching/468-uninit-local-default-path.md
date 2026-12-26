---
id: 468
title: A path that reads a scratch register for a local no case sets: the original left the local uninitialised there
status: works
problem: A local that the cases set lives in a volatile register in retail (`li r3,5`), and one path (a switch default) reaches its use with that register still holding an unrelated value; ours keeps the local in a saved register.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 468. A path that reads a scratch register for a local no case sets: the original left the local uninitialised there

**Problem.** Retail sets a local in a volatile register (`li r3,5`) in the cases that assign it. One path, often a
switch's default edge, reaches the compare that reads it without any assignment: the register still holds an
earlier value, such as a call's raw result. Ours gives the local an initial value, which makes it live across calls,
so it takes a saved register. Every other instruction is identical.

**Why it happens.** With no definition on that path the local is live only from its assignments to its use. The
allocator can then give it r3, even across the jump table's own use of r3. An initialiser, even one copied from
another local, makes the local live from the top of the function. A function call lies inside that range, so the
local takes a callee-saved register.

**How to work it.** Read the edge that reaches the use without an assignment. If what the register holds there is
not a value the source could name, such as `abs`'s unextended result or a table address, declare the local without
an initialiser. Check that the path either never runs (the switch's cases cover every value the callers pass) or
reads the same register value that retail reads. The object is then byte-identical, so the behaviour matches retail.

**Result.** lobby/lb_quest_ui `lb_kitchen_skill_text` 99.86 -> 100 %: `s32 limit;` (the default edge, for kinds
above 10, which no case covers, compares against `abs`'s raw r3). With `limit = size` the local stayed in r31, and
`limit = abs(value); size = limit;` moved the jump table base to r4.

**Example.**

```
s16 size = abs(value);
s32 limit;              /* not `= size`: the default path leaves it unset in retail */
switch (kind) { ... case 4: limit = 5; break; ... }
if (value >= limit) { ... }
```
