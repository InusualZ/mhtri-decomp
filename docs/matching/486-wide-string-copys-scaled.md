---
id: 486
title: A wide-string copy's scaled count colours with a dead pointer: keep the byte length in a variable and store the terminator at that byte offset
status: ruled-out
problem: After a bounded UTF-16 copy (`memcpy(dst, src, count * 2); dst[count] = 0;`) the scaled count `slwi rN,r0,1` takes another register than retail's (r29 against r28), while every instruction matches
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [289, 406]
---

# 486. A wide-string copy's scaled count colours with a dead pointer: keep the byte length in a variable and store the terminator at that byte offset

**Problem.** A function copies a NUL-terminated `u16` string up to a bound: count the units, clamp, `memcpy` the
`count * 2` bytes, then write the terminator. The code is the same as retail's (`slwi; memcpy; add; sth`, with the
one scaled value used for the size and for the store's offset), but the scaled value is in r29 where retail has
r28. In retail, r28 is the register of an earlier, now dead, string pointer.

**Why it happens.** `dst[count] = 0` makes the compiler scale `count` again and then merge it with the `memcpy`
size by CSE. The merged temporary is coloured beside the other nodes of that expression. When the source keeps the
byte count in a variable that the function already uses (here the `length` of the two `char` copies above) and
writes the terminator at that byte offset, the value is on that variable's node. It is then coloured as in retail.

**How to work it.** Write `length = count * 2; memcpy(dst, src, length); *(u16*)((u8*)dst + length) = 0;`, reusing
the function's existing byte-length variable. An element index `[count]` keeps the old register, and
`[length / 2]` adds a shift.

**Result.** `Network/NetworkWiiMediator` `setGameInfo2d1c` reached 100 (404 B, size equal) with the byte-offset store, but the owner rejected that source (2026-12-29): a raw byte offset into a `u16` array is not an acceptable spelling. The row is back at 99.85 with `dst[count] = 0`. No natural form tried reaches 100; the attempts are listed on the unit's RESIDUALS line.

**Example.**

```
count = (count < 26) ? count : 25;
length = count * 2;
memcpy(self->game_info_title, title, length);
*(u16*)((u8*)self->game_info_title + length) = 0;
```
