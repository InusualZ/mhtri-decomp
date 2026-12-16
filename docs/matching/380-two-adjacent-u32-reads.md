---
id: 380
title: Two adjacent u32 reads joined by or, then addc/addic: the fields are one 64-bit number
status: works
problem: Retail loads the word at the lower offset first; ours loads the other one first and exchanges the operands of `or`
tags: [source-shape, data]
applies: [Wii/1.3]
demo: 
---

# 380. Two adjacent u32 reads joined by or, then addc/addic: the fields are one 64-bit number

**Problem.** Two neighbouring words are tested together for zero, and one of them is then reduced by 1. Only the order of the two loads
and their registers differ, and locals for the two words change nothing.

**Why it happens.** The source has one `s64` field. The compiler tests it with an `or` of both halves and loads the high word (the lower
offset) first. Two `u32` fields joined by hand give the same instructions in another order.

**How to work it.** Look for `or.` on two adjacent words, and for `addc`/`addic` with a carry nearby. Give the pair a 64-bit member. When
other code reads the halves, put both views in a union.

**Result.** Network/network_pat_control `getSelectedServerTypeName`: 99.04 -> 100 %.

**Example.**

```cpp
if ((server->type | server->flags) == 0) { }   /* two fields */
if (server->type_wide == 0) { }                /* one s64 */
```
