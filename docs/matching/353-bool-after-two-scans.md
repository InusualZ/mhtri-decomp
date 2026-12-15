---
id: 353
title: Check the type of a comparison result after mismatched loops
status: works
problem: Two scans match in size and control flow but assign their counters and array bases to different saved registers.
tags: [allocator, source-shape]
applies: [Wii/1.3]
demo:
related: [282]
---

# 353. Check the type of a comparison result after mismatched loops

In `eft_slot_unbound_step`, the first register difference appears at
+0xC8, where retail clears r23 and the candidate clears r27. The next
scan also has its index and array base in different registers. Splitting
the counters and moving their declarations left differences in both loops.

The debugger showed that the value produced **after** the scans was
competing for saved registers with the state flags. Its only assignment
is a comparison of the two counts with the number of local entries.

```cpp
bool all_here;
// Gather the enemies and records.
all_here = nw + nr <= here;
```

Changing `all_here` from `u32` to `bool` and removing the scoped
`opt_lifetimes off` let MWCC reuse r31 for the result. Keep the later
`all_here == 1` test. A plain truth test replaces the unsigned compare
against one with a signed compare against zero and reverses the branch.

The full function matches all 1,404 bytes and 22 relocations. The two
instructions at +0x2FC and +0x300 distinguish the two tests.
