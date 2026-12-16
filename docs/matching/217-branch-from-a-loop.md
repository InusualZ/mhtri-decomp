---
id: 217
title: Return from a void inline helper to reach the code after a switch
status: works
problem: The successful path of a search inside a case must skip the rest of the case and reach the post-switch test.
tags: [source-shape, pragma]
applies: [Wii/1.3]
demo:
related: [101, 214, 216, 299]
---

# 217. Return from a void inline helper to reach the code after a switch

In `lb_arm_wrestle_step`, finding an opponent must skip the cancellation
check and reach the common test of `work->step_0x00`. A return from the
outer function goes to its epilogue. A loop break reaches the cancellation
check. Both destinations are wrong.

Move the **whole case body**, including the cancellation check, into a
`static inline void` helper. Return immediately after recording the opponent.
When the loop finishes normally, let the helper run the cancellation check.
The caller has just the helper call and a break.

```cpp
case 1:
    lb_arm_wrestle_find_opponent(work, lw);
    break;
```

A Boolean result would keep a flag and a second test. The debugger showed
both instructions surviving every backend pass in the flag version, which
added 16 bytes. The void helper needs no result. Its early return branches
straight to the common test after the switch.

In `lobby/lb_npc.cpp`, scope `#pragma dont_inline off` over the helper and
caller because the surrounding code disables inlining. Check the object
for an unexpected out-of-line call. With the helper inlined, declaring
the count, index and player pointer in that order restored the saved
registers. The branch at +0x118 now reaches the retail destination.
All 1,428 bytes and 53 relocations match.
