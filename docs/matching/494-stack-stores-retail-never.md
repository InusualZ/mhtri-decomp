---
id: 494
title: Stack stores retail never reads back: fill the local table through a walking pointer, not volatile
status: works
problem: retail stores a run of values to a stack array it never reads back; ours drops the stores (the function shrinks) unless the array is volatile
tags: [source-shape]
applies: []
demo: 
---

# 494. Stack stores retail never reads back: fill the local table through a walking pointer, not volatile

**Problem.** Retail writes a series of sizes or values to consecutive stack slots (`stw r3,0xc(r1)`,
`stw r0,0x10(r1)`, ...) and the function never loads them again. Our source writes `sizes[0] = ...;
sizes[1] = ...;`, and MWCC removes every one of those dead stores. The function is then 70-90 bytes short, and
the whole tail is misaligned in the diff. A `volatile` array keeps the stores, but the owner forbids volatile tricks.

**Why it happens.** MWCC treats a local array indexed only by constants like a set of scalars and drops the
assignments nobody reads. A struct, an unused alias (`u32* p = sizes;`), a variable index (`sizes[n++]`) and
`#pragma opt_dead_assignments off` all leave it free to do that. Writing through a pointer that walks the array
(`*size++ = v`) makes the stores memory writes through a pointer, which it keeps.

**How to work it.** Declare the array and a walking pointer, `u32 sizes[N]; u32* size = sizes;`, and write each
entry with `*size++ = value` (inside the expression when retail uses the stored value: `addr += (*size++ = f());`).

**Result.** `ef/system_core` `memory_layout_init` (0x800CF3E4, 568 B): the volatile array scored 98.31 %. The
same array without volatile scored 79.21 % (480 B). A struct, an unused alias, a variable index and an inline
no-op helper taking the array also scored 79.21 %, and `opt_dead_assignments off` scored 83.11 % (496 B). The
walking pointer scores 98.31 % (568 B, no volatile). The remaining residual is register colouring (r30/r31
swapped).

**Example.**

```
u32 sizes[11];
u32* size = sizes;
*size++ = 0;
addr += (*size++ = face_buf_size_get()) * 2;
```
