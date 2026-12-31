---
id: 253
title: Split early-return tests if-converted to subfc/subfe/andc: scope #pragma opt_rebuildconditionals off
status: works
problem: Retail tests a value twice with separate early returns (`cmpwi 0; bne; li r3,0; blr`, then a range test), while ours folds the pair into a branchless `subfc`/`subfe`/`andc` sequence, or the `||` spelling that avoids it puts a `beq` where retail has `bne`.
tags: [pragma, source-shape]
applies: [Wii/1.3]
demo: 
related: [148, 120]
---

# 253. Split early-return tests if-converted to subfc/subfe/andc: scope #pragma opt_rebuildconditionals off

**Problem.** Retail writes `if (c == 0) return 0; if ((u32)(c - 0x80) > 0x3F) return 0; return 2;` and keeps both
tests as branches (`cmpwi r3,0; bne 1f; li r3,0; blr; 1: subi; cmplwi; ble ...`). Ours turns the pair into a
branchless select (`subfc`/`subfe`/`andc`), so the function is shorter and every later instruction shifts; the
`||` spelling that avoids the select branches on `beq` instead and scores lower still.

**Why it happens.** MWCC's front-end optimizer rebuilds conditionals (the internal `opt_rebuildconditionals`
pass) and merges two returns of constants into one conditional expression that the backend emits branchless.
Retail's build did not do that for this function.

**How to work it.** Write the retail shape (separate tests, separate returns) and bracket the function with
`#pragma push` / `#pragma opt_rebuildconditionals off` / `#pragma pop`. Probe it with a pragma sweep over the
function: the split form alone measures lower, the split form plus the pragma is the win. File-wide it can cost
other rows (`drawTextRuns` -58 B in the same unit), so scope it.

**Result.** `Network/network_pat_control` (Wii/1.3, -O4 by pragma, nopeephole): `getUtf8CharLength` 89.79 ->
100 % (+19.2 B); the split form without the pragma read 79.74.

Also `font/flfnt` `utf82unicode2` 86.43 -> 100 % (both continuation branches written as `if (bad) return 0; return N;`).

**Example.**

```c
#pragma push
#pragma opt_rebuildconditionals off
s32 getUtf8CharLength(u8* bytes)
{
    ...
        if (second == 0) {
            return 0;
        }
        if ((u32)(second - 0x80) > 0x3F) {
            return 0;
        }
        return 2;
    ...
}
#pragma pop
```

## Preserve both the branch and the order of its constants

On Wii/1.3, a default-first switch can preserve two constant loads while
reversing both their order and the branch. Compare the branch destination
and both loads. In `DWCi_natNegTickSocket`, the first choice at +0x1FC is
the ping's `finished` flag. The second at +0x44C is the report's
`negResult` flag. Trace the stores to separate the two inlined helpers.

With common subexpressions and control-flow optimization already off
in this function, use both of the following inside its pragma scope.

```cpp
#pragma opt_generateconditionalassignments off
#pragma opt_rebuildconditionals off
```

An ordinary equality test with an explicit else in each helper now
gives the two retail `bne` branches. The first loads 0 then 1 and the
second loads 1 then 0. Check the other callers with their original flags.
The socket tick matches 1,300 bytes and 61 relocations.

The same pair keeps the NAND initialization ternary in
`WUDiLoadWiiFitSaveData` as `bne`, load 1, branch, load 0xFF. That unit
also needs propagation disabled locally for the second checksum cursor.

In `DWCi/gt2Message`, split the retry failure and success returns in
`DWCi_requestRetry`. The standalone helper stays byte-identical. Scope
`opt_generateconditionalassignments off` to its caller `gti2ReceiveMessages`
to keep the branch after the inlined connection error test. This restores
the missing eight bytes. With `opt_common_subs off` on the same caller,
the socket returns to r29 and the buffer high half to r31. All 1,020 bytes
and 33 relocations match.
