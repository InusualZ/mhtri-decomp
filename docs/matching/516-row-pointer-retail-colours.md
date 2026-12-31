---
id: 516
title: A row pointer retail colours with the loop walkers is declared in the innermost block that uses it
status: works
problem: A row pointer of an outer loop, used only inside an inner loop's `if`, sits in the lowest callee-saved register (r18) where retail gives it a walker's register (r25), and the inner walker moves up one.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [165, 490, 508]
---

# 516. A row pointer retail colours with the loop walkers is declared in the innermost block that uses it

**Problem.** `for (i ...) { T* irow = &rows[i]; for (j ...) { if (...) { swap(irow, &rows[j]); } } }`: the code
is identical but `irow`'s walker is r18 where retail has r25, and the inner `lrow` walker r25 where retail has r26.
`regsim` shows `irow` as a named node, coloured last; no declaration order or function-scope declaration moves it.

**Why it happens.** Declared in the outer loop body, `irow` is a source variable and stays a named node, which is
numbered below every temporary and so coloured after them. Declared inside the innermost block, its initialiser is
invariant in the inner loop; loop-invariant motion hoists it and strength reduction turns it into a walker temporary,
coloured with the other walkers.

**How to work it.** Move the declaration to the block that uses it (`LobbyTimerRow tmp; LobbyTimerRow* irow =
&list->rows_0x004[i];` inside the `if`). Leaving the pointer out entirely and writing `&rows[i]` at both uses gives two
walkers, one per use.

**Result.** `userdata_util` `lobby_friend_list_sort`: 99.02 -> 100 % (592 B).

**Example.**

```
if (strcmp(lrow->id_0x14, brow->id_0x14.text_0x00) == 0 && j != i) {
    LobbyTimerRow tmp;
    LobbyTimerRow* irow = &list->rows_0x004[i];   /* was declared beside brow */
    lobby_friend_row_copy(&tmp, irow);
    ...
}
```
