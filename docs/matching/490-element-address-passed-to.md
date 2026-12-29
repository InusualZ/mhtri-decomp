---
id: 490
title: An element address passed to two calls in a loop is a block-local pointer: the CSE temporary colours after the named locals
status: works
problem: A loop passes `&buf[i].field` to two calls and the saved registers of the named locals around it are permuted (the element address, the index and a work pointer each one register off retail).
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 490. An element address passed to two calls in a loop is a block-local pointer: the CSE temporary colours after the named locals

**Problem.** A loop body calls two functions with the same element address, `f(&buf[0][idx].core); g(&buf[0][idx].core);`.
The code is otherwise identical, but the callee-saved registers of the work pointer, the index and the element address are
permuted against retail.

**Why it happens.** Written twice, the address is a common subexpression. The CSE temporary the backend makes for it
is coloured among the backend temporaries, after the named locals, so it takes the register a named local takes in
retail. A named block-local pointer is a source variable and is coloured in declaration order with the others.

**How to work it.** Name the element once in the loop body, `WPADStatus* sample = &buf[0][idx].core;`, and pass
`sample` to both calls. Keep the declaration in the block. A single pointer declared at function scope for two such
loops measures lower, because the two loops then share one live range.

**Result.** In `mh3_pad`, `kpad_pointer_read` rises from 98.84 to 99.18 % at the same size (+1.8 B; the unit goes from
99.796 to 99.803 %). The remaining difference is that the work pointer and the multiply-by-reciprocal constant are one
register off. Declaration permutations do not change it.

**Example.**

```
while (idx != wpad_latest_index) {
    WPADStatus* sample = &wpad_sampling_buf_fmt8[0][idx].core;
    kpad_read_acc(sample);
    kpad_read_dpd(sample);
    idx = (idx + 101) % 100;
}
```
