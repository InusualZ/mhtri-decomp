---
id: 395
title: Separate load order from comparison order in a short-circuit test
status: works
problem: Two floats load in the right order but fcmpu takes the opposite operands. Reversing the equality also reverses the loads.
tags: [source-shape, allocator]
applies: [GC/3.0a5.2]
demo:
---

# 395. Separate load order from comparison order in a short-circuit test

In `hbmTextWriterDraw`, retail loads cursor X into f1 and end X into
f0, then compares f0 with f1. Capture the cursor in a local before
writing the equality with the end coordinate on the left.

Do the same inside the successful X branch for Y. Capture only
cursor Y so that the subtraction stays on the right of the comparison.
Loading both cursor coordinates before the first branch moves the Y
load ahead of the point where the X test can fail.

The nested tests match all 1,272 bytes and nine relocations in
`hbmTextWriterDraw`. They also match all 724 bytes and three
relocations in `hbmTextWriterDrawLine`.
