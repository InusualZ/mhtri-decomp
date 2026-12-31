---
id: 476
title: An unsigned compare tree with 8 or more values is an if/else chain on a u8, not a switch
status: works
problem: Retail's binary compare tree on one byte uses `cmplwi` throughout, ours (a `switch` of 8 or more case labels) uses `cmpwi` whatever the selector type.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 476. An unsigned compare tree with 8 or more values is an if/else chain on a u8, not a switch

**Problem.** A marker or lead-byte dispatch is a binary compare tree (`cmplwi r0,0xdb; beq; bge; cmplwi r0,0xc4 ...`) in
retail; our `switch` produces the same tree with `cmpwi`. Casting the selector, `U` labels and switch pragmas change nothing.

**Why it happens.** Every GC and Wii MWCC build (GC/1.0 to Wii/1.7, measured) lowers a `switch` with 8 or more case labels
to a *signed* tree even on an `unsigned int` selector, and a `switch` on a `u8` or `u16` compares signed at any size; only
an `unsigned int` selector with 7 or fewer labels keeps `cmplwi`. But MWCC also rebuilds an if/else chain of equality and
range tests on one variable into a compare tree, and that tree keeps the variable's signedness: a chain on a `u8` gives
`cmplwi` everywhere.

**How to work it.** Write the dispatch as nested if/else range tests on a `u8` (`if (m <= 0xD7) { if (m == 0xC4) ...
else if (m == 0xC0) ... } else if (0xD8 <= m && m <= 0xDF) { ... } else if (0xE0 <= m) { ... }`). The tree's split points
follow the values, not the source order, so the chain can follow the SDK's own grouping.

**Result.** `THP/THPDec` `THPVideoDecode` (712 B): 89.44 -> 92.45 with the chain of yannicksuter/mscharged-decomp's
THPDec.c (the goto form of that file reaches 100 %, the rest is its shared error tails). Probe: the chain on a `u8`
compiles to 9 `cmplwi`; the same 8 values as `switch` cases give 8 `cmpwi` on `u8`, `u16`, `int` and `unsigned int`.
Open: `VF/vf` `VFcodeSjisToUtf16`'s lead-byte tree is `cmplwi` in retail too, but four chain spellings (range
groups first or last, equality list for the bad leads) score 2-6 points below its switch: a `lead >= 0xA1 && lead <=
0xDF` range is folded into `(u8)(lead + 0x5F) <= 0x3E` instead of joining the tree, and the chain does not share the
bad-lead block with the double-byte test.

A shared body takes one `||` chain of equalities: `ef/eft029_fx` `eft029_move_charge2` (920 B) tests 15 act numbers
(`act == 7 || act == 8 || ... || act == 56` on the `u16` field) where a 15-label `switch` gave `cmpwi`; the chain gives
retail's `cmplwi` tree with the same branches, 97.65 -> 100 %.

**Example.**

```c
u8 m = *p;
switch (m) { case 0xC4: ...; case 0xC0: ...; case 0xDD: ...; /* 8+ labels */ }   /* cmpwi tree */
if (m <= 0xD7) { if (m == 0xC4) ...; else if (m == 0xC0) ...; }
else if (0xD8 <= m && m <= 0xDF) { if (m == 0xDD) ...; }                         /* cmplwi tree */
```
