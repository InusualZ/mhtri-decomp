---
id: 463
title: Two back-to-back b after a forward test are an if/else whose arms only store a dead local
status: works
problem: Retail ends a nested test with `bne <join>; b <join>; b <join>` where ours stores a constant (`li r6,1; b <join>`): same size, one REPLACE row.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
related: [131]
---

# 463. Two back-to-back b after a forward test are an if/else whose arms only store a dead local

**Problem.** Inside an outer `if`, retail tests a condition (`fcmpo; cror; bne <join>`) and then carries two
unconditional `b <join>` in a row: the inner then-arm compiled to nothing but its jump over an else, followed by the
outer then-arm's own jump over the outer else. Ours writes the inner arm as a store that is not dead
(`fading = 1;`, `li r6,1`), which keeps the size but differs at one instruction.

**Why it happens.** MWCC removes the stores of a local nobody reads after the test, but it keeps the block layout of
the `if`/`else` that held them: the then-arm's `b` over the (now empty) else survives. A single `if` without an else
leaves only one `b`, and an empty body or a self-assignment removes the test altogether.

**How to work it.** When the diff shows `b <join>; b <join>` where ours has an assignment plus a `b`, look for a local
copy the function computes but never reads afterwards (a copied timer, a step value) and write the step the caller's
update function makes on it, as an `if`/`else` whose both arms store the copy (`timer = 0.0f;` / `timer -= rate;`).
Keep the live statements where they were.

**Result.** `sound/mhchar` `mhchar_frame_check` (Wii/1.3): 99.62 -> 100 % (the hold test's copy of the blend timer is
stepped in an if/else; it was a duplicated `fading = 1`).

**Example.**

```c
f32 timer = self->blend_timer;   /* read once, never used after the test */
if (timer > 0.0f) {
    fading = 1;
    if (timer - rate <= 0.0f) {
        timer = 0.0f;             /* both arms dead: two `b`s remain */
    } else {
        timer -= rate;
    }
}
```
