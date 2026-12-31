---
id: 232
title: A switch case's early exit shares the default's return - break on the pass test, fall through into default
status: works
problem: a case's `if (a || b || c) return; break;` plus `default: return;` leaves one `b <epilogue>` too many (the default's dead body, or the case's own return block) between the case and the next body
tags: [source-shape]
applies: [Wii/1.3]
demo: 
related: [160, 218]
---

# 232. A switch case's early exit shares the default's return - break on the pass test, fall through into default

**Problem.** Retail's case tests branch straight to the epilogue (`beq exit` ... `bne join; b exit`) and the
dispatch's default goes to the epilogue too, with exactly one `b exit` block in the layout. Writing the case as
`if (a || b || c) return; break;` and the default as its own `default: return;` gives that case's `b exit` **and**
a second `b exit` block for the default body (or a `bne skip; b exit` pair per `if (x) return;`).

**Why it happens.** Every `return` statement is its own block ending in a branch to the epilogue. Branch threading
sends the dispatch straight to the epilogue, but the default's block stays in the layout. When the case falls
through into `default: return;` the two returns are one block, which is what retail has.

**How to work it.** Invert the case's exit test and `break` when it passes; let the case fall through into
`default:`, whose body is the one `return`:

```
case 1:
    q = lookup();
    if (q != 0 && q->lock != 1 && fade() != 2) {
        break;
    }
    /* falls through */
default:
    return;
case 2:                     /* a later case keeps its `if (x) return; break;` */
```

Placing `default:` before the last case (instead of after it) is the step that gives that last case's
`if (x == 1) return;` retail's `beq exit` fall-through into the post-switch code.

**Result.** `menu/menu_item` `menu_work_update` (3360 B): 99.398 -> 99.732 (the `||` form, idea 160, and a u16
field) -> 99.881 (`default:` before `case 2:`) -> 100.0 (case 1 falls through into `default: return;`).
`VF/vf` `VFcodeSjisToUtf16` (448 B): 90.36 -> 95.71 %, 468 -> 448 B. The double-byte lead cases test the lead
after the switch in ours; retail's bad-lead case label and the failed test share one `'_'` block, so the test moves into
the case (`if (!(bad)) break;`) and falls through into the bad-lead case's `*dst = '_'; return ...;`.

**Example.**

```
switch (mode()) {
case 1:
    if (ok1() && ok2()) {
        break;
    }
    /* falls through */
default:
    return;
case 2:
    if (blocked()) {
        return;
    }
    break;
}
```

## Five equality tests with shared request stages

In `friend_pick_step` and `plsearch_page19_step`, the first three
request stages share two tails. Stage 0 can skip the wait for option
sync. Both 0 and 1 can skip the wait for a profile resend. The retail
dispatch jumps directly to the appropriate entry for each stage.

Save the byte as a `const u32`. Test the three values separately in
one condition, then distinguish them inside that branch. Test 3 and 4
in the following `else if` branches.

```cpp
if ((s32)step == 0 || (s32)step == 1 || (s32)step == 2) {
    if ((s32)step != 2) {
        if ((s32)step == 0) {
            // Start option sync and break if waiting.
        } else {
            // Check its result.
        }
        // Start the resend and break if waiting.
    } else {
        // Check the resend result.
    }
    // Send the request.
}
```

MWCC resolves the repeated tests when it builds the branches. A grouped
switch had produced a range check. Testing the byte directly left four
`cmplwi` instructions in the friend picker. Casting the saved word at
each comparison restores `cmpwi`. A single signed local did not.
This matches the 1,740-byte friend picker and removes five excess words
from the 2,140-byte player search function.

## Two paths into the same entry point

In `arena_task`, step 0 can re-enter Versus directly. Step 1 enters
Versus only after a successful game result. Use the signed comparisons
above to group steps 0 and 1, then give each exit its own destination.

- Inside step 0, break out of a one-shot setup loop for online re-entry.
  Normal setup returns. The break lands at the shared Versus call.
- Inside step 1, break out of the enclosing one-shot loop for any result
  other than 1. This skips the call and reaches the result checks.

This removes the extra guards. Check the argument to `player_count_set`
separately. Retail passes the sign-extended count in r3 after `cmpwi`.
An unsigned parameter adds a mask in the caller. Changing just the
parameter moves that mask into the setter. The signed byte field and
parameter together preserve the setter and match all 1,484 bytes of
`arena_task`, including its 101 relocations.

## Frame checks with a shared success path

In `pl_rig_kind0_pose`, four cases test a frame and break to the same
charge update. A failed test returns from the inline helper. For the
first three cases an `if` gives `beq charge` followed by `b exit`.
Retail uses `bne exit` followed by `b charge`. A guard with an immediate
return gives that branch order on Wii/1.3.

```cpp
case 0x468:
    while (leaning == 0 && Pl_frame_check_alt(plw, 2, 50.0f, 0.0f) != 1) {
        return;
    }
    break;
```

The condition runs once because the body always returns. The final case
already had the right branch. Applying the same guard to all four matches
the six differing words, all 1,452 bytes and 95 relocations.
