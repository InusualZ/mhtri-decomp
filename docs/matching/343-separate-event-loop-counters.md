---
id: 343
title: Separate area and selection counters in an event handler
status: works
problem: The last loop swaps its counter and advancing pointer even though the earlier loops match.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo:
related: [63, 311]
---

# 343. Separate area and selection counters in an event handler

In `homebutton/hbm_kb_widget.cpp`, `hbmKbCandHandleInput` reused one
index for the whole keyboard area and for individual selections. The
first two area loops matched. In the final release loop retail kept
the index in r29 and the advancing pointer in r30.

When a loop has this swap, check which earlier loops use the same
counter. Group those loops by what they iterate over. Here both area
events use a separate `s32 word` to visit all 20 entries. The selection
paths retain `i`. This changes the allocation in the release loop even
though its source is unchanged.

The 1,800-byte function went from 99.95556% to 100%. Compare the entire
function after changing the earlier loops, since a shared counter can
also change register assignments in other cases.
