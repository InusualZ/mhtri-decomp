---
id: 336
title: Return success inside each inlined callback branch
status: works
problem: Multiple callback paths share one success return in the build, but retail assigns the same result separately on each path.
tags: [source-shape]
applies: [Wii/1.3]
demo:
related: [325]
---

# 336. Return success inside each inlined callback branch

**Problem.** In `gti2HandleReliableMessage`, retail's app filter and client challenge paths
each set the success result before leaving their inlined handlers. A common return at the
bottom left the function six instructions short.

**Why it happens.** The caller inlines the handler and consumes its result. In this build a
return in each guarded path gives each path its own result assignment and outgoing branch.
The C return values agree in either form.

**How to work it.** Follow the first branch whose destination differs. Check whether the retail
destination assigns a result before jumping to a common continuation. Put the success return
beside that path's callback failure check and compare all other inlined copies.

**Result.** Three branch-local returns restored the 24 missing bytes. Assigning the reject
callback result to a local and moving the close-state test into an inline predicate resolved
the remaining differences. All 1,980 bytes and 57 relocations matched. The 24 sibling
functions retained their bytes and relocation targets.

**Example.**

```c
if (ArrayLength(connection->receiveFilters) != 0) {
    if (!gti2ReceiveFilterCallback(connection, 0, message, len, 1)) {
        return 0;
    }
    return 1;
}
```
