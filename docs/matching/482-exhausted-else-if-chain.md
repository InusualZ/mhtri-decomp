---
id: 482
title: An exhausted else-if chain whose false edge reaches the outer chain's next test: do { } while (0) with a break per arm
status: works
problem: The last test of an inner if/else-if chain branches to the enclosing chain's next test (retail `bge` into a re-test of an outer value) where ours branches to the end of the whole statement
tags: [source-shape]
applies: [Wii/1.3]
demo: 
related: [183, 219, 417]
---

# 482. An exhausted else-if chain whose false edge reaches the outer chain's next test: do { } while (0) with a break per arm

**Problem.** Every instruction matches except one branch target: the final `else if (a < b)` of an inner chain
(`==`, `>`, `<` on the same pair) falls, when false, to the *outer* chain's next test (`if (state0 == 1)`) in
retail, while ours leaves the statement. A register of the shared outer load can differ with it.

**Why it happens.** `if (x && y) { chain } else if (z) ... else ...` sends the inner chain's last false edge to the
join after the whole statement; MWCC Wii/1.3 has no pass that re-targets it. Retail's source let the outer tests run
again whenever no inner arm fired, so the inner arms were exits and the outer `if`/`else` the shared fall-through.

**How to work it.** Wrap the statement in `do { } while (0)`, end each inner arm with `break`, and write the outer
`else if`/`else` as a plain `if`/`else` after the inner block. The `x && y` failure edges and the inner chain's
exhausted edge then all reach the same test, as retail.

**Result.** `sound/fn_800F2A94` `bgm_em_slot_select` 99.90 -> 100 (832 B, size equal), no row lower.

**Example.**

```
do {
    if (s0 == 1 && s1 == 1) {
        if (d0 == d1) { y1 = 1; break; }
        if (d0 > d1) { y0 = 1; break; }
        if (d0 < d1) { y1 = 1; break; }
    }
    if (s0 == 1) { y1 = 1; } else { y0 = 1; }
} while (0);
```
