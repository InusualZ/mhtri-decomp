---
id: 332
title: References to nested records keep adjacent mode state on the stack
status: works
problem: Retail keeps two adjacent input-mode records in frame slots across calls and MWCC promotes each field into registers.
tags: [source-shape, allocator]
applies: [GC/3.0a5.2]
demo:
related: [223, 266]
---

# 332. References to nested records keep adjacent mode state on the stack

**Problem.** Retail stores the requested and previous input modes at 0x90 and 0x98 in the
frame. In the rebuilt function, two directly accessed automatic records are scalarized,
expanding the saved-register set and recoloring code outside the message that uses them.

**Why it happens.** Direct reads and writes let MWCC assign struct fields to virtual registers.
Binding automatic references to the individual records in an aggregate retains both records in
memory in this compiler. An aggregate accessed solely through its own member expressions still
lets MWCC promote the fields.

**How to work it.** Model the two records as members of one message-local aggregate and bind a
reference to each record. Check the stores, reloads and callee-saved range. Keep both records in
their evidenced order and verify the frame and other message branches separately.

**Result.** In `homebutton/hbm_text_panel`, the references restore `hbmPanelHandleMessage`'s
stack records and r23..r31 save range. The final source also reproduces the text-buffer order,
16-bit cell-length reload, unsigned character compares, newline branch order and selection
stack slots. The rebuilt function grows from 8,704 to the retail 8,732 bytes and rises from
97.187355% to 99.74164%.
Its frame still differs by 0x10 and remaining instruction differences are operands. The other
function scores stayed the same.

**Example.**

```cpp
HbmInputModeChange mode;
HbmInputModeState& current = mode.current;
HbmInputModeState& saved = mode.saved;

current.mode = self->owner->v_0x078()->v_0x058();
// ...
saved.mode = modeTarget->inputMode;
```
