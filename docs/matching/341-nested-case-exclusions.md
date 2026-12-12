---
id: 341
title: Reverse the order of case bodies with nested exclusions
status: works
problem: A switch compares three values in ascending order but draws the default path first and the remaining cases in descending order.
tags: [source-shape]
applies: [Wii/1.3]
demo:
related: [209]
---

# 341. Reverse the order of case bodies with nested exclusions

In `quest_info_sheet_draw`, mode 4 skips the reward block. The next two
comparisons test 5 and 6. The default drawing code comes first, followed
by the draws for 6 and 5. Changing the order of switch labels changed
the comparison order as well.

Use the outer test to skip the block. For each remaining value, put its
specific code in the corresponding else branch. The innermost positive
path holds the default draw.

```cpp
if (mode != 4) {
    if (mode != 5) {
        if (mode != 6) {
            // Default rewards
        } else {
            // Mode 6 rewards
        }
    } else {
        // Mode 5 rewards
    }
}
```

This corrected the four differing instructions. All 1,860 bytes and 118
relocations matched the target, and the other 140 functions kept their
code and relocation targets.
