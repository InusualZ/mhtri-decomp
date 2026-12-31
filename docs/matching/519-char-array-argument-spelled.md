---
id: 519
title: A char-array argument spelled as the member's address cast to const char* drops a loop induction copy
status: works
problem: In a loop over records, ours keeps one more strength-reduced induction pointer than retail (`mr r20,r21` / `mr r19,r23` in the prologue and one more `addi rN,rN,0x120` at the bottom).
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [156, 513]
---

# 519. A char-array argument spelled as the member's address cast to const char* drops a loop induction copy

**Problem.** `updatePeerCardBlock` walks `work->peers_0x7488[slot]` and passes the peer's name array to `sprintf`
(variadic) and to `postChatLogLine(..., const char* name)`. Ours forms two induction pointers for the name
(`addi r21,r17,0x7492; mr r20,r21`, two bottom `addi`) where retail has one, and the function is 8 B long.

**Why it happens.** The loop strength-reduction pass keeps one induction variable per distinct address expression.
The array decays in place for the variadic call and converts to `const char*` for the prototyped one, and the two
spellings were reduced separately. Passing `(const char*)&rec->name` to the prototyped call makes its address the
same expression class as the other uses.

**How to work it.** Try the member-address spelling `(const char*)&rec->member` on each call argument (one per trial,
`mt.py tryvar`); casts on the variadic arguments or on `strcmp`'s argument changed nothing or measured lower.

**Result.** `Network/network_pat_control` (Wii/1.3, `mt.py tryvar`): `updatePeerCardBlock` 97.91 -> 98.83, size 928 ->
920 (retail 920), +8.44 matched bytes, no row lower; the rest is colouring.

**Example.**

```
postChatLogLine(1, 0, 0xFFFFF0, line, work->peers_0x7488[slot].id_0x00.text_0x00,
                (const char*)&work->peers_0x7488[slot].name_0x0A);
```
