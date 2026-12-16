---
id: 394
title: Compare register order across repeated colour calculations
status: works
problem: One inline helper matches the first colour calculation but assigns the wrong registers in later copies.
tags: [allocator, source-shape]
applies: [Wii/1.3]
demo:
---

# 394. Compare register order across repeated colour calculations

In `stage_colour_cycle_update`, all three interpolations unpack the
same four channels in the same instruction order. Compare the
destination registers of the eight conversions in each copy.
The first group pairs the two endpoints of each channel. The next
two groups allocate four registers per endpoint.

Keep the first calculation in a local block with paired declarations
and declare the helper's floats in reverse endpoint and channel order.
The helper's integer declarations also run from blue to alpha.
This leaves only four displaced words at the final call. Naming the
0.3f argument in a local moves its load ahead of the three integer
arguments and matches all 1,284 bytes and 14 relocations.
