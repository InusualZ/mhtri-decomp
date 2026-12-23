---
id: 397
title: One local reused for the phases of a function takes the top saved register: give each phase its own local
status: works
problem: The parameters sit one saved register too low, and a size or a count holds the highest one
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 397. One local reused for the phases of a function takes the top saved register: give each phase its own local

**Problem.** A function works in phases, for example head, bulk and tail, and each has a size. The instructions match, but a group of saved
registers is shifted by one.

**Why it happens.** One local that serves all phases is one long web with many uses, so it is coloured early and takes a top register.
Short locals are coloured later and leave that register to the parameters.

**How to work it.** Give each phase its own local. Then search the declaration order again (idea 63).

**Result.** SSL/ssl `SSLRead`: 96.84 -> 98.70 %, `SSLWrite`: 98.10 -> 99.81 %. It did not help `RecvFrom` (SO/socket).

**Example.**

```cpp
size = length & ~0x1F; recv(buf, size); size = length & 0x1F; recv(bounce, size);
body = length & ~0x1F; recv(buf, body); tail = length & 0x1F; recv(bounce, tail);
```

### When the phases should share a local

Check which values occupy the same registers in retail before splitting
locals. In `loading_disp_draw` in `src/ef/system_core.cpp`, the background
and sprite passes use the same two floating-point registers for texture
dimensions. Separate pairs left 62 differing words. Reusing `tex_w` and
`tex_h` across both passes reduced this to 18 after ordering the pair.
Declaring `base_x` after them then put width, height and base in f26,
f27 and f28 respectively. All 4,168 bytes and 220 relocations match.
