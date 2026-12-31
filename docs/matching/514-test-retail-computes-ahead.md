---
id: 514
title: A test retail computes ahead of a load or a sibling argument is an inline helper's result held in a local
status: works
problem: A short block of loads moves as a unit. Retail computes a `cntlzw`/`srwi` test (an argument) first and then a plain byte load (`add ; lbz`). Ours loads first, and a plain local for the test changes nothing.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [259, 295, 448]
---

# 514. A test retail computes ahead of a load or a sibling argument is an inline helper's result held in a local

**Problem.** The diff shows the same instructions in a different order. Retail computes a flag test such as
`(mask & (1 << i)) == 0` or `flags[i] == 0` (`cntlzw ; srwi rN`), and only then loads a byte (`add ; lbz`). That byte
is either a local used after the next call or a sibling argument of the same call. Ours loads the byte first. Writing
the test into a plain local in an earlier statement gives the same bytes as before.

**Why it happens.** The front end substitutes a single-use local's expression back into its one use. The test is
therefore evaluated as part of the call, after the statement that loads the byte, or, among the arguments, after the
simpler argument. An inline helper's result is a statement-time value, and the front end does not move it. When that
result is assigned to a local in its own statement, the test is computed at that point.

**How to work it.** Move the test into a `static inline` helper that takes the record and the index. In the statement
before the call or the load, assign the helper's result to a local, and pass the local. The helper alone, written in
the argument, is still evaluated with the other arguments and changes nothing. The order of the statements gives the
order of the code.

**Result.** `lobby/lb_companion_ui`, both functions 256/308 B with their sizes unchanged.
`lb_s13_entry_list_draw` rises from 93.75 to 100 % with `on = lb_list_row_on(&work->list_0x070, i);` ahead of
`entry = work->ids_0x008[i];`. `lb_s13_skill_list_draw` rises from 92.21 to 100 % with
`enabled = lb_s13_skill_free_ck(work, i);` ahead of the row call. Earlier passes tried a `bool on` plain local, a `!`
test, an `s32` local and a block-local, and all of them gave our bytes. A `u16 off` local cost 4 B.

**Example.**

```
static inline bool lb_list_row_on(LbList* list, s16 i) {
    return (list->off_mask_0x02 & (1 << i)) == 0;
}
...
        sel = i == work->list_0x070.cursor_0x00;
        on = lb_list_row_on(&work->list_0x070, i);   /* computed here, not inside the call */
        entry = work->ids_0x008[i];
        color = GetMenuFontColor(on, sel, active, false);
```
