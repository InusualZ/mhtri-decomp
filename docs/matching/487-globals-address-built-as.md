---
id: 487
title: A global's address built as lis rScratch; addi rDest,rScratch where ours coalesces both into rDest means the peephole was off
status: works
problem: Two ARG rows on one address pair - retail `lis r3,g@ha; addi r31,r3,g@l`, ours `lis r31,g@ha; addi r31,r31,g@l` - and regsim shows one node where retail has two; no declaration order or pointer local moves it.
tags: [pragma, allocator]
applies: [Wii/1.3]
demo: 
related: [39, 32, 210]
---

# 487. A global's address built as lis rScratch; addi rDest,rScratch where ours coalesces both into rDest means the peephole was off

**Problem.** The only residual of a function is one `lis`/`addi` pair: retail forms the high half in a scratch
register (`lis r3,g@ha`) and the address in another (`addi r31,r3,g@l`, or `addi r4,r3,g@l` before an indexed
`lwzx`/`stwx`), ours writes both into the destination. `regsim run` reproduces our colouring exactly and reports
the node as "r3 x2, r31 x9 in retail": the high half is a separate value in retail and the same node in ours, so no
declaration order, pointer local (idea 214) or spelling of the access (`a[i]++`, `+= 1`, `*(a + i)`) reaches it.

**Why it happens.** With the peephole on, MWCC folds the `lis` temporary into the `addi` destination; with it
off, the temporary keeps its own node and takes the lowest free volatile register. What decides it is the
peephole state at the function's closing brace: an off/reset pair inside the body leaves the pair coalesced,
while the same pair around the whole function splits it.

**How to work it.** Put `#pragma push` / `#pragma peephole off` before the function and `#pragma pop` after it.
The peephole then no longer removes the redundant extensions it used to fold, so re-measure and fix what
appears from the source: a `clrlwi` before a halfword store of an explicit `(s32)` float conversion goes away with
the implicit conversion (`dst->u16_field = f;`), and a `clrlwi` on a byte parameter passed to a variadic call
goes away with an `int`-sized parameter (idea 210's reading: under peephole off retail's missing extension is
the type).

**Result.** `main` (Wii/1.3, `-O3 -inline noauto`): `main` 99.94 -> 100 (704 B both) with the pragma pair and
`sw->visible_width = fb;` (with the pragma alone: 98.86, two `clrlwi r0,r0,16` inserted); `fn_8003FC64` 99.58 ->
100 (96 B both) with the pragma pair and an `s32` first parameter (with the pragma alone: 97.50, a
`clrlwi r4,r0,24`). Unit 99.9831 -> 100.0 fuzzy, 47/47 functions.

**Example.**

```
#pragma push
#pragma peephole off
extern "C" void fn_8003FC64(s32 arg, u32 id, u32 value)
{
    OSReport(lbl_8057C860, arg, id, value);
    warning_counts[id]++;          /* lis r3,warning_counts@ha; addi r4,r3,warning_counts@l */
}
#pragma pop
```
