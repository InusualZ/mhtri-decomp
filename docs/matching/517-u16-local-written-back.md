---
id: 517
title: A u16 local written back one lower is --local: retail masks the local before the subtract
status: works
problem: Retail stores a u16 local minus one as `clrlwi r3,r4,16; subi r0,r3,1; sth`; ours subtracts first and masks the result (`subi r0,r4,1; clrlwi r0,r0,16; sth`).
tags: [source-shape]
applies: [Wii/1.3]
demo: 
related: [505, 188]
---

# 517. A u16 local written back one lower is --local: retail masks the local before the subtract

**Problem.** A `u16` local holds an unmasked sum (`u16 line = ++state->width;` leaves `addi r4,r3,1` in a register).
Writing `state->width = line - 1;` gives `subi r0,r4,1; clrlwi r0,r0,16` before the `sth`; retail masks the local
first, `clrlwi r3,r4,16; subi r0,r3,1`.

**Why it happens.** `line - 1` is an `int` expression: MWCC narrows its result for the `u16` store and does not
re-mask `line` itself. `--line` updates the `u16` local, so the local is normalised (the `clrlwi` on `line`) before the
decrement.

**How to work it.** Spell the write-back as `field = --local;`. Retail's exact pair also has no mask after the `subi`;
under `peephole off` our `--line` still adds one `clrlwi` after it (an `s32`/`u32`/`int` local measured worse, -8.6 B).

**Result.** `Network/network_pat_control` (Wii/1.3, `mt.py tryvar`): `layoutTextRuns` 96.09 -> 96.57, +4.40 matched
bytes, no row lower; `(s32)line - 1` changes nothing.

**Example.**

```
u16 line = ++state->width_0x312;
...
if (*state->cursor_0x308 == '\n') {
    state->width_0x312 = --line;   /* not line - 1 */
}
```
