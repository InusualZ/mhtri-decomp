---
id: 373
title: A flag that only skips the statement after an inner search loop: move loop and statement into an inline helper that returns on the hit
status: works
problem: Ours sets and tests a hit flag after an inner search; retail branches from the match straight to the next outer pass
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 373. A flag that only skips the statement after an inner search loop: move loop and statement into an inline helper that returns on the hit

**Problem.** An inner loop looks for a value in a list, and the statement after it runs only when there was no match. Ours has a flag: one
more register, its two stores and a test. Retail branches from the match to the outer loop's increment.

**Why it happens.** No `break` or `continue` of the inner loop reaches the outer increment, so the source used a flag. An inline
helper's `return` is that jump.

**How to work it.** Move the loop and the guarded statement together into a `static inline` helper that returns on the match. A helper that
only answers match or no match keeps the test and scores worse. See idea 219 for the two-depth form.

**Result.** stage/stg_w `stage_area_visibility_build`: 92.37 -> 99.97 %, and 100 % once the missing-table guard is a direct `return`.

**Example.**

```cpp
static inline void show_unless_listed(Work* w, Chr* chr, u8 id)
{
    for (u8 j = 0; j < 8; j++) {
        if (w->ids[j] == 0xFF) break;
        if (id == w->ids[j]) return;
    }
    chr->setVisibility(id, 1);
}
```

**A guard search before a second search.** `updateNetworkPatControl` case 0x21 (Network/network_pat_control, 98.46 -> 98.79 %, retail's
size): the first loop looks for an entry in flight and the second sends the first queued one. As an inline helper, the first loop's
`return` is retail's direct branch past the second; `if (i == 16)` after a `break` added a compare.
