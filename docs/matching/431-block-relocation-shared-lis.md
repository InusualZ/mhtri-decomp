---
id: 431
title: A constant sharing its lis with a low-memory read is not a relocation: block it
status: works
problem: dtk annotates a constant such as 0x80004000 as a symbol's `@ha/@l`, while ours materialises it and shares the `lis` with a low-memory load; only the relocation differs.
tags: [linker, relocations]
applies: [Wii/1.3]
demo: 
---

# 431. A constant sharing its lis with a low-memory read is not a relocation: block it

**Problem.** dtk annotates a constant such as 0x80004000 as a symbol's `@ha/@l`, while ours materialises it and shares the `lis` with a low-memory load; only the relocation differs.

**Why it happens.** The analyser cannot tell a constant from an address in that range.

**How to work it.** Add `block_relocations` entries in `config.yml` for the `lis` and the `addi`, then confirm the DOL hash.

**Result.** `OSInit` 99.97 -> 100 %, DOL OK.

**Example.**

```
block_relocations:
- source: .text:0x804CAAC8
```
