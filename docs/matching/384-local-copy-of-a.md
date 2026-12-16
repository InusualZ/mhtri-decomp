---
id: 384
title: A local copy of a parameter takes another local's stack slot: pass the parameter's own address
status: works
problem: Two stack slots are exchanged; one holds a copy of a parameter whose address is passed on
tags: [source-shape, data]
applies: [Wii/1.3]
demo: 
---

# 384. A local copy of a parameter takes another local's stack slot: pass the parameter's own address

**Problem.** The instructions are equal, but two locals have each other's stack slots, and no declaration order puts them right.

**Why it happens.** When the address of a parameter is taken, the compiler stores the parameter in a slot of its own, which is not placed
like a declared local. A copy such as `u32 address = addr;` is a declared local.

**How to work it.** Find the slot that only receives a parameter. Remove the copy and take the address of the parameter.

**Result.** WPAD/wpad `WPADiSendWriteData`: 99.96 -> 100 %. The same change made `wpadQueueWriteByte` worse, so measure each function.

**Example.**

```cpp
u32 address = addr; memcpy(&cmd.data[0], &address, 4);
memcpy(&cmd.data[0], &addr, 4);
```
