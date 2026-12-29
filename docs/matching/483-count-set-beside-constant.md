---
id: 483
title: A count set beside constant array stores is an append counter: block[count++] = tag puts the count's li after the last tag's
status: works
problem: In each branch that fills a small byte array with constants and sets its element count, retail's `li` of the last tag comes before the count's `li` and every statement order of `count = N` swaps them the other way or costs more
tags: [source-shape]
applies: [Wii/1.3]
demo: 
related: [138, 473]
---

# 483. A count set beside constant array stores is an append counter: block[count++] = tag puts the count's li after the last tag's

**Problem.** A function fills `u8 block[]` with a few constant tags per branch and passes `count` on. Retail's
branch is `li r0,tag; stb; ...; li r0,last; li rN,count; stb r0,...`; ours puts `li rN,count` before the last tag's
`li` whatever line `count = N;` sits on, and moving it after the stores or before them drops the row.

**Why it happens.** Retail never wrote the count as a constant: it appended (`block[count++] = tag`) from
`count = 0`. Constant propagation folds both the subscripts and the final count, and the count's definition is then
the last increment, after the last tag's value; a literal `count = N` is an independent definition the scheduler
places earlier.

**How to work it.** When an array is filled from index 0 and a count is set to the number of stores, rewrite the
branch as `block[count++] = ...` stores from the shared `count = 0` initialiser.

**Result.** `Network/PatInterface` `sendReqLoginInfo` 99.37 -> 100 (228 B, size equal), no row lower; the
`putItemAny` argument order the unit header listed as a residual matched with it.

**Example.**

```
u32 count = 0;
if (sent == 0) {
    block[count++] = 7;
    block[count++] = 8;
    block[count++] = 9;
} else if (...) {
    block[count++] = 6;
    block[count++] = 9;
}
putItemAny(self, fields, count, block);
```
