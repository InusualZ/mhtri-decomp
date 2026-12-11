---
id: 340
title: Keep a shared partition offset across inlined reads
status: works
problem: Multiple copies of an inline helper return the same logical value in different registers, and MWCC reuses a low-memory base across calls.
tags: [allocator, source-shape]
applies: [Wii/1.3]
demo:
related: [221, 327]
---

# 340. Keep a shared partition offset across inlined reads

In `__OSBootDolSimple`, the four partition lookups all put the result in r6.
Returning a value from the inline helper gave each copy its own temporary.
Passing the address of one caller local kept the result in r6 throughout.
A separate local for the offset read from the disc left that load in r4.

The image read still set up its offset before its command block. Calling
`DVDReadAbsAsyncPrio` directly and sharing the wait loop with the blocking
helper put those instructions in retail order.

The last missing instruction was a second `lis` for cached low memory.
The MWCC dump showed two base loads before common subexpression elimination
and one afterward. Assigning the cached base to a local pointer after the
last copy and accessing the exec parameter field through it restored the
reload in r4. The earlier base then fit in r5 across the game ID stores.

The rebuilt function matched all 1,876 bytes and 105 relocations. All ten
other functions retained their previous code and relocation targets.
