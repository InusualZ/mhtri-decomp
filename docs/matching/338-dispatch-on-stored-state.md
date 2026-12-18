---
id: 338
title: Dispatch on the stored state while computing the next state
status: works
problem: A state machine omits retail's byte masks on the prospective state even though the local and the state field are both bytes.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo:
related: [330]
---

# 338. Dispatch on the stored state while computing the next state

**Problem.** In `eft_slot_roam_step`, retail masks the next state before comparing it
with constants and again before calling `eft_slot_state_request`. Switching on the
local copy let MWCC omit both masks.

**How to work it.** When the switch selects the current state and its cases can choose
a new state, try dispatching on the object's field and using the local only for the
next state. Verify each compare, the call arguments and the default path.

**Result.** Both masks returned. A boolean for the area test, declaring the target
before the index, and incrementing the copied block index in its byte field resolved
the other differences. The function grew from 1,916 bytes to the retail 1,920.

**Example.**

```cpp
state = slot->field_0x08;
switch (slot->field_0x08) {
```

In `eft_slot_linked_step`, the same change preserves the 1,232-byte
function size. A byte local for the proposed state and a switch on
the field produce `clrlwi r4,r29,24` before the comparison. The call
then reuses r4, eliminating the later `mr r4,r29`. All 28 relocations
match. Check both uses even when the size already agrees.
