---
id: 441
title: SDK goto shapes: a shared failure exit or a jump into another block that break and return cannot write
status: works
problem: An SDK function is a few bytes long or re-tests a condition after a loop, or repeats a block retail shares: retail jumps to a block that no break, return or fallthrough reaches.
tags: [source-shape]
applies: [Wii/1.3]
demo: 441-sdk-goto-shapes-a.cpp
related: [145, 203, 213]
---

# 441. SDK goto shapes: a shared failure exit or a jump into another block that break and return cannot write

**Problem.** Retail branches from inside a loop to a shared failure exit (ours re-tests the loop condition after the
loop), from one `switch` case into the middle of another (ours repeats the block), or keeps the error returns in a
block order that early `return`s do not produce.

**Why it happens.** The SDK source used `goto`; Wii/1.3 has no tail-merge pass (idea 213), so no other spelling
shares the block.

**How to work it.** Library code only (owner ruling 2026-12-24; game code stays goto-free). Write the label where
retail's block sits: the branch target's position in the listing gives the label order. A public decompilation's
spelling of the same function usually names the jumps. Land the shape only when the row rises and no row falls,
and add the function with its `goto` count to `tools/units/stylelint_rules/r08_goto.py` `EXEMPT` and to the
exemption sentence in `AGENTS.md`. A `case` label inside another block stays forbidden. A `goto` does not change
the compare signedness of a `switch` tree.

**Result.** Wii/1.3: `SCParseConfBuffer` 98.39 -> 100 (592 -> 584 B), `SCFlushStep` 88.03 -> 100 (920 -> 824 B),
`usbIsoPacketTotal` 89.57 -> 100 (196 -> 204 B), `VFcodeSjisToUtf16` 90.36 -> 95.71 (468 -> 448 B),
`DrawFatalText` 97.75 -> 99.38, `THPVideoDecode` 89.44 -> 96.97 (nine error tails laid out after `return 0` by
labels).

**Example.**

```c
for (i = 0; i < count; i++) {
    if (bad(i)) {
        goto error;          /* a break would fall into an `if (i < count)` re-test */
    }
}
return 0;
error:
return 2;
```
