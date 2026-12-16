---
id: 366
title: Limit inline depth to retain nested color assignments
status: works
problem: Inlining the arithmetic helpers also removes two required calls to the GXColor assignment operator.
tags: [source-shape, pragma, relocations]
applies: [Wii/1.3]
demo:
related: [61, 159]
---

# 366. Limit inline depth to retain nested color assignments

In `em_ambient_color_update`, retail calls the GXColor assignment operator
twice before blending the three channels. An inline channel helper that
computes the floating-point half difference and truncates it before
scaling recovered the blend instructions. The original byte-copy calls
then produced a perfect instruction score with two wrong call targets.

Put each typed assignment in a small unpack helper. Scope
`#pragma inline_depth(1)` over the caller with push and pop. Both the
unpack and channel helpers inline at the first level. The assignment
inside the unpack helper remains a call at the second level.

Check the relocation destinations at +0x88 and +0xA4. Both must resolve
to `_GXColor::operator=` at 0x8004C4F0. Unrestricted inlining reduced
the function to 1,408 bytes. With depth one, all 1,432 bytes and 15
relocations match.
