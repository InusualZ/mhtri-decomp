---
id: 350
title: Group vector operations by inline depth to recover stack offsets
status: works
problem: The frame size, registers and control flow agree, but several VEC3 results occupy the wrong stack slots.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo:
related: [123, 196, 285]
---

# 350. Group vector operations by inline depth to recover stack offsets

In `camera_follow_collide`, the first five named vectors already occupied
the right slots. The remaining twelve differences came in pairs. Each
vector operator wrote through a hidden result pointer, and the assignment
read the same temporary. Changing the order of the named vectors would
have disturbed the part of the frame that already matched.

Track each result by its producer and consumer. These offsets from r1
are in execution order.

| Result | Before | Retail |
| --- | --- | --- |
| Camera offset before the wall turn | 0x10 | 0x4C |
| Position after the turn | 0x1C | 0x40 |
| Offset after pushing out | 0x28 | 0x34 |
| Direction for distance correction | 0x4C | 0x28 |
| Scaled correction | 0x34 | 0x10 |
| Adjusted target | 0x40 | 0x1C |

Moving just the last calculation into a helper shifted the other
temporaries too. The matching version uses the same inline difference
helper in the wall turn, push-out and distance correction. The correction
measures the two distances before calling the helper that compares them.
The final subtraction uses a named scaled delta to keep its slot below
the result.

Check the whole function after each change. The final version matched
all 369 instructions and 51 relocations.
