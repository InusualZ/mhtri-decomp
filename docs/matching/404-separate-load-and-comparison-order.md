---
id: 404
title: Separate load order from comparison order in a short-circuit test
status: works
problem: Two floats load in the right order but fcmpu takes the opposite operands. Reversing the equality also reverses the loads.
tags: [source-shape, allocator]
applies: [GC/3.0a5.2, Wii/1.3]
demo:
---

# 404. Separate load order from comparison order in a short-circuit test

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

## Comparing a map number with a call result

In `demo_bgm_load`, the two `subf` instructions that implement inequality
had their operands reversed. Swapping the operands in the expression
that calls `stage_map_kind_get` left both instructions unchanged. Save
the result as a byte first, then compare `kind != mapno`. The two
subtractions now match at offsets 0x4C and 0x50, completing the
1,116-byte function with all 87 relocations intact.

## Comparing two call results

In `cockpit_name_tags_draw` (`hud/cockpit_quest`), retail compares the
second `Pl_area_flag_get` result (r0) against the first (r26) with
`cmplw r0, r26`. Writing the call inline, on either side of `==`, emits
`cmplw r26, r0`. Store the second result in a `u32` local too and test
`plw_area == area`: the function matches all 688 bytes (99.94 -> 100).
