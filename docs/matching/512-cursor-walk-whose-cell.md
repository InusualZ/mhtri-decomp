---
id: 512
title: A cursor walk whose cell, base and length colour in the wrong order: walk the member and re-read the field for the sum
status: works
problem: An inlined list walk (cell pointer, array base, cell length, running total) colours r5/r6/r7/r8 in another order than retail in every caller, and no declaration order reaches it.
tags: [source-shape, allocator]
applies: [GC/3.0a5.2]
demo: 
related: [480, 295]
---

# 512. A cursor walk whose cell, base and length colour in the wrong order: walk the member and re-read the field for the sum

**Problem.** An inline helper walks a linked cell list to find the cell that holds a cursor. Retail keeps the total in
r5, the array base in r6, the cell in r7 and the length in r8, the same in all nine callers. Ours swaps the length and
the total, or the cell and the base, and the swap differs by caller. Every declaration order of the four locals moves
some callers up and others down. regsim finds no plan.

**Why it happens.** MWCC colours the volatile nodes in creation order. Named locals are created first and the
compiler's CSE and loop temporaries afterwards. The loop's base load is a CSE temporary. For retail's order, the total
must stay a named local, while the cell and the length must become temporaries created after the base. A local `cell`
copied into the member, and a `length` added to the total, are both named nodes and colour too early.

**How to work it.** Walk the member itself (`cursorCell = cells.at(cursorCell->next)`), as CF's `mpCursorLine` does,
so the compiler's value of it is a temporary. Keep `length = cursorCell->length;` but add the field again,
`total += cursorCell->length;`. CSE then merges the two reads into a temporary that `length` coalesces into. Both
changes are needed: either one alone moves only half of the pairs.

**Result.** `homebutton/hbm_text_panel` `HbmPanelView::syncCursorCell`, inlined into hbmPanelSetItemCaret, ClearText,
Reset, Relayout, SetWordWrap, CursorUp, CursorDown, TruncateText and HandleMessage: all nine reach 100 %, or the
cursor walks stop differing (HandleMessage 99.89 -> 99.99). The double read alone gave +3.2 B and the member walk then
gave +31.2 B. `total += length` with the member walk is -55 B.

**Example.**

```
cursorCell = cells.at(cells.usedList()->next);
length = cursorCell->length;
total = length;
while (total <= cursor) {
    if (cells.at(cells.usedList()->prev) == cursorCell) {
        break;
    }
    cursorCell = cells.at(cursorCell->next);
    length = cursorCell->length;
    total += cursorCell->length;
}
cursorOffset = cursor - (total - length);
```
