---
id: 344
title: Keep a table reload while sharing a later sentinel load
status: works
problem: Disabling common subexpression elimination restores a loop load but adds another unwanted load later in the function.
tags: [source-shape, pragma]
applies: [Wii/1.3]
demo:
related: [120, 165]
---

# 344. Keep a table reload while sharing a later sentinel load

In `ResUserDataAc::ExecCallbackC`, retail loads a TYPE name twice.
The loop test loads the pointer into r0 and the comparison body loads
it into r4. MWCC reused r4 across the two operations, leaving the
function four bytes short.

Scoping `#pragma opt_common_subs off` to this function restored both
loads. The function then grew to 1,712 bytes, four over the target.
The new difference was in a later loop. It tested a node index against
the sentinel, then reloaded the same index for `GetResNode`.

Save the index in the loop test and use the saved value in the body.
Check that no call or write between the test and use could change the
index. Here the intervening switch reads another field of the same item.

```cpp
u32 nodeIndex;
while ((nodeIndex = item->field_0x00) != (u32)-1) {
    // The cases that fetch a node use mdl.GetResNode(nodeIndex).
    // Advance to the next item after dispatch.
    item++;
}
```

This restored the 1,708-byte size. Declaring the second joint name
before the first then gave the two names their retail registers.
Verify string relocations as well. In this unit three distinct
`"ref"` arrays precede the TYPE strings in small data. Merging those
arrays shifts the addresses even when all instructions match.
