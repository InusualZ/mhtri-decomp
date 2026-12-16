---
id: 393
title: Check the callee's output size when stack offsets diverge
status: works
problem: Several locals move by eight bytes and the stack frame is sixteen bytes short despite equal instruction counts.
tags: [source-shape, measurement]
applies: [Wii/1.3]
demo:
---

# 393. Check the callee's output size when stack offsets diverge

In `se_slot_level_calc`, the two sound IDs started at sp+0x10.
Retail used sp+0x18. The output buffer immediately below the IDs
looked like two halfwords because the caller reads only two values.

Follow the output pointer into the callee. At 0x800F2540 the voice
mix getter writes four halfwords, including when no voice is found.
The original four-byte destination in the reconstruction allowed
the last two stores to overwrite the first ID.

Declare the full eight-byte `SndVoiceMix` in the getter's header.
Pass its address and read the two fields the caller uses. The mix
now starts at sp+0x10 and the IDs at sp+0x18. Stack alignment takes
the frame from 0xE0 to the retail 0xF0.

The caller also needs a full-word zone level return, a separate
volume-table offset and a named intermediate product. With those
changes all 1,312 bytes and 41 relocations match. The getter's unit
retains identical text bytes and all 74 symbol scores.
