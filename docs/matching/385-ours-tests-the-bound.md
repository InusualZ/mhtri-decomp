---
id: 385
title: Ours tests the bound again after a search loop: return from the bottom of a do-while
status: works
problem: Retail's search loop ends with `blt loop; b end`; ours has one more `cmpwi; bge` behind the loop
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 385. Ours tests the bound again after a search loop: return from the bottom of a do-while

**Problem.** A loop looks for an element and the function leaves when there is none. Ours compares the counter with the bound a second
time after the loop, retail does not.

**Why it happens.** After `for (...) { if (match) break; }` the source has to ask how the loop ended. Retail leaves the function inside the
loop, so only the `break` reaches the code behind it.

**How to work it.** Write a `do { } while (1)` with the match test at the top, then the steps, then `if (i >= N) return;`.

**Result.** menu/get_pop_dat_ptr `lb_pop_room_enter`: 97.54 -> 100 %, 272 -> 268 bytes.

**Example.**

```cpp
for (i = 1; i < 4; i++, p++) { if (match(p)) break; } if (i >= 4) { return; } use(p);
i = 1; do { if (match(p)) break; i++; p++; if (i >= 4) { return; } } while (1); use(p);
```
