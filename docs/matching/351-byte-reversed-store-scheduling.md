---
id: 351
title: Compare the byte-reversed store intrinsic with an inline sthbrx helper
status: works
problem: Three sthbrx instructions have the right operands but precede the argument setup for a cache flush.
tags: [source-shape]
applies: [Wii/1.3]
demo:
related: [122]
---

# 351. Compare the byte-reversed store intrinsic with an inline sthbrx helper

In `USB/usb.cpp`, `__CtrlMsgInt` builds a USB control request. The transfer
fields are little-endian. Retail writes both request bytes, sets up r3 and
r4 for the first `DCFlushRange`, then writes the three reversed halfwords
and the stage byte. The flush call itself follows the vector stores.

Moving the three `__sthbrx` calls after the request byte still left them
ahead of the flush arguments. Wrapping the intrinsic in a helper had the
same problem. A single inline PowerPC store with compiler-allocated operands
let MWCC put the arguments in the right place.

```cpp
static inline void usbWriteLE16(register u16* dest, register u16 val)
{
    asm { sthbrx val, 0, dest }
}
```

Call the helper for value, index and length in that order between the
request byte and the stage byte. Check the surrounding instructions as
well as the stores. Moving these helpers before the request byte or
after the stage byte left four differing words in each trial.

The unit build matched all 1,444 bytes and 85 relocations of
`__CtrlMsgInt` (previously 98.338%).
