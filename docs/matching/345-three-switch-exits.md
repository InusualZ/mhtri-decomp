---
id: 345
title: Use an inline helper for three exits from a switch
status: works
problem: A motion switch can take the fallback path, skip to the shared update, or skip the update and reach the caller's write-back.
tags: [source-shape, allocator]
applies: [Wii/1.0]
demo:
related: [183, 213]
---

# 345. Use an inline helper for three exits from a switch

In `pl_motion_stick_move`, two input modes can fall back to a pad scan.
If a mode supplies direction flags it skips the scan and joins the speed
update. If the mode is active but all flags are clear it skips both and
goes directly to the caller's write-back.

The first reconstruction used a magnitude test after the switch.
That inserted a comparison and sent the two successful arms to the test
instead of the update. A single `do { ... } while (0)` gives a switch
two destinations. An inline helper gives it a third.

| Exit in the switch | Destination |
| --- | --- |
| `break` | The pad scan following the switch inside the loop |
| `continue` | The common update after the loop |
| `return` | The write-back after the helper call |

Keep the initializations where the binary places them. Moving the four
direction flags into the helper moved their zero loads past the early
checks. Passing them by reference preserved the caller's saved registers.
In the scan, assigning the table threshold in the loop test kept the
threshold in r3 and the row pointer in r4.

The 1,668-byte function went from 97.65707% to 100%. Check the branch
targets as well as the size. The original reconstruction was already
1,668 bytes.
