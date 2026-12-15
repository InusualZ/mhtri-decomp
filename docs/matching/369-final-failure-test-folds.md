---
id: 369
title: A final failure test folds into a conditional return: assign the success value to a local before returning it
status: works
problem: Retail branches over a separate `li r3,-1; blr`, ours has `li r3,-1; bgtlr` and is 4 B shorter
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 369. A final failure test folds into a conditional return: assign the success value to a local before returning it

**Problem.** The last test of a decoder returns -1 on failure and an assembled value on success. Retail keeps a whole block for the
failure; ours turns it into a conditional return.

**Why it happens.** Measured on Wii/1.3: with `if (bad) return -1; return expr;` the failure becomes a conditional return. With an
assignment between the test and the return it does not.

**How to work it.** Write `if (bad) return -1; c = expr; return c;`, using a local that already exists. Idea 354 is the opposite case. The
same rewrite made `utf82unicode2` in the same unit worse (86.4 -> 81.0 %), so measure each function.

**Result.** font/flfnt `flfntUtf8Decode`: 92.08 -> 100 %.

**Example.**

```cpp
if (c2 < 0x80 || c2 > 0xBF) {
    return -1;
}
c = ((c & 0x1F) << 6) | (c2 & 0x3F);
return c;
```
