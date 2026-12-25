---
id: 451
title: A default result retail loads before the range test: assign it to a result local ahead of the test and break out of the loop
status: works
problem: Retail loads the default return constant (`lis`/`li`) before a range test; ours loads it at the function's end
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 451. A default result retail loads before the range test: assign it to a result local ahead of the test and break out of the loop

**Problem.** A lookup ends in `return 10000000;` after `if (x <= limit) { loop returning from inside }`. Retail loads the
constant before the `if`; ours loads it on the fall-through path, and the table pointer takes a different register.

**Why it happens.** The source seeds a result variable ahead of the test instead of returning the literal at the end.

**How to work it.** Declare `u32 result;` with the other locals, assign the default after the pointer setup and before the
test, replace the in-loop `return expr;` with `result = expr; break;` and end with `return result;`.

**Result.** `userdata_util` `hunter_rank_points_get` 89.76 -> 100 %.

**Example.**

```
result = 10000000;
if (rank <= 50) {
    for (...) { if (match) { result = value; break; } }
}
return result;
```
