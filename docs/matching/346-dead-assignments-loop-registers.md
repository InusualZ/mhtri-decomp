---
id: 346
title: Test dead assignment elimination when loop registers rotate together
status: works
problem: A loop has the right instructions and branch targets but its counter, pointer and table bases all use different saved registers.
tags: [pragma, allocator, source-shape]
applies: [Wii/1.3]
demo:
related: [333, 340]
---

# 346. Test dead assignment elimination when loop registers rotate together

In `eft_em_tint_model_create`, first give the launch speed and fall step
the same row pointer in both branches. This keeps the speed row in r5
and the effect type in r4 across argument setup. The remaining 18
differences start at +0x3C4, in the loop that sets part visibility.

The MWCC interference graph showed the first table base reaching the
allocator's first scan with 29 neighbours still present. Moving one
short-lived neighbour ahead of it in the simulator reproduced all five
retail registers. This gave a way to distinguish a single allocation
decision from five independent declaration-order problems.

Try a scoped `#pragma opt_dead_assignments off` around the function,
with `#pragma push` and `#pragma pop`. Compare the same source with
the pass enabled and disabled.

| Pass | Counter | Piece pointer | End / middle / first tables | Match |
| --- | --- | --- | --- | --- |
| Enabled | r18 | r17 | r20 / r21 / r14 | 99.7579% |
| Disabled | r17 | r14 | r18 / r20 / r21 | 100% |

Both versions have 413 instructions and 68 matching relocations. Check
the branch into each loop test too. Reloading the effect type in the
increment expression also fixed the saved registers here, but the
initial branch skipped a load that retail executes.
