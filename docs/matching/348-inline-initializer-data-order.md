---
id: 348
title: Trace a constant shift in pane names to an inline array initializer
status: works
problem: Several pooled string offsets are short by the same amount, even though their order and alignment agree with retail.
tags: [data, source-shape, pragma]
applies: [GC/3.0a5.2]
demo:
related: [44, 118]
---

# 348. Trace a constant shift in pane names to an inline array initializer

In `homebutton/hbm_text_panel.cpp`, every pane name in the listener
was 0x18 bytes early. The first jump table was also 0x18 bytes early.
Retail stores twelve halfwords between the two scroll key definitions
and that table. The compiled object had the same values in `.rodata`
at +0x258, where MWCC put the initializer for `hbmIsTypable`.

Compare the section bytes and the references to that initializer before
moving anything. Here the message handler and special-key handler both
reference the array through inlined copies of the filter.

1. Scope `#pragma section const_type ".data"` to the filter and restore
   `#pragma section const_type` immediately afterward.
2. Check the initializer's own offset. Changing the section alone put
   it at +0x200. Moving the helper just after `s_scrollKeyDefs` put it
   at +0xA0 and restored the intervening jump-table offsets.
3. Check branch destinations independently. A failed up-pane name check
   must reach the down-pane test on both press and repeat. Combining the
   up-pane flag and name tests with `&&` restored those two branches.

The full `.rodata` section and the first 0x4A4 bytes of `.data` agree
with retail. Both `hbmTextPaneListenerOnEvent` (1,576 bytes) and
`hbmKbWidgetUpdate` (512 bytes) match, including their relocations.
