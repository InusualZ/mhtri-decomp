---
id: 413
title: ori rX,rX,0 before a booleanisation: accumulate with found |= call()
status: works
problem: Retail has `ori r3,r3,0` ahead of a `neg; or; srwi` booleanisation and ours does not.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 413. ori rX,rX,0 before a booleanisation: accumulate with found |= call()

**Problem.** Retail has `ori r3,r3,0` ahead of a `neg; or; srwi` booleanisation and ours does not.

**Why it happens.** Not traced; the compound `|=` on a `bool` local leaves the no-op move in place.

**How to work it.** Write `bool found = false; found |= a(); found |= b();`.

**Result.** `NetworkWiiMediator::postMediatorRecord` 96.55 -> 100 %.

**Example.**

```
bool found = false; found |= first(); found |= second(); return found;
```
