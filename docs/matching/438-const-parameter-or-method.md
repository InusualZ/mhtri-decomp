---
id: 438
title: A const parameter or method moves its first load above the register save
status: works
problem: Retail loads a member or parameter field before the prologue saves registers (or before a copy); ours loads it after, at the same size.
tags: [source-shape]
applies: [Wii/1.3, GC/3.0a5.2]
demo: 
---

# 438. A const parameter or method moves its first load above the register save

**Problem.** Retail loads a member or parameter field before the prologue saves registers (or before a copy); ours loads it after, at the same size.

**Why it happens.** The load goes through a pointer the compiler knows the function does not write (`const T*`, or `this` in a `const` method), so the scheduler may move it above the stores to the stack. A `#pragma peephole off` or a local can raise the row without reaching 100.

**How to work it.** Make the pointee `const` (parameter) or the method `const`, and do the same in the helpers that take it. The method's mangled name gains `C`: rename the map row with `symedit.py` in the same change.

**Result.** `HbmPaneManager::getPaneVisible` 92 -> 100 % as a `const` method (its `peephole off` pragma then removed). `NHTTPi_findHeaderField` 97.14 -> 100 % with `const NHTTPRecvBuf*`; its three receive-buffer helpers stayed at 100.

**Example.**

```
s32 HbmPaneManager::getPaneVisible(const char* name, u8* visible) const
s32 NHTTPi_findHeaderField(const NHTTPRecvBuf* ring, const char* name, s32* offset)
```
