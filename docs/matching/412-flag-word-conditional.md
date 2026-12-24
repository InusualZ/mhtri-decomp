---
id: 412
title: Retail clrrwi then rlwinm on one register: rewrite a flag word through a conditional expression
status: works
problem: Retail emits `clrrwi r4` then `rlwinm r4,r4` on a flag word, ours keeps the value in r0.
tags: [allocator]
applies: [Wii/1.3]
demo: 
---

# 412. Retail clrrwi then rlwinm on one register: rewrite a flag word through a conditional expression

**Problem.** Retail emits `clrrwi r4` then `rlwinm r4,r4` on a flag word, ours keeps the value in r0.

**Why it happens.** A union bit-field store is a read-insert through r0; a conditional expression on the whole word keeps one register.

**How to work it.** Read the `u32` word, assign `on ? (flags | 0x80) : (flags & ~0x80)`, store it.

**Result.** `setShiftOff` 99.74 -> 100 % and `updateComponents` 99.89 -> 100 %.

**Example.**

```
flags = on ? (flags | 0x80) : (flags & ~0x80);
```
