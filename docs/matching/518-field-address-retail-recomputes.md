---
id: 518
title: A field address retail recomputes for a later call is a pointer local taken after the earlier call
status: works
problem: Ours computes `&work->peers[slot]` once into a saved register before an earlier call and reuses it; retail computes it into r3 for that call and forms a second copy (`addi r26,...`) after it for the later uses.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [156, 136]
---

# 518. A field address retail recomputes for a later call is a pointer local taken after the earlier call

**Problem.** The same record address is used by `formatNetId(peers[slot].id.text, ...)`, then by
`importNetId(..., &peers[slot].id)` and a later `strcpy(..., (const char*)&peers[slot].id)`. Ours shares one
`addi r26,r3,0x7488` across all three (`mr r3,r26` before the first call, one instruction more); retail passes a fresh
`addi r3,r3,0x7488` to the first call and forms `addi r26,r3,0x7488` only after the intervening `strcpy`.

**Why it happens.** MWCC's common-subexpression pass merges the three spellings into one value that lives across
the first call. A `const` pointer local assigned after the first call is a separate value: the first call's address is
computed in place, and the local carries the later uses.

**How to work it.** Assign `const Rec* p = &table[slot];` immediately before the later group and read the later uses
through `p`. A non-`const` local, reusing another pointer local of the function, or a block-scoped declaration measured
lower; colouring after it is a separate residual (`regsim` finds no declaration order).

**Result.** `Network/network_pat_control` (Wii/1.3, `mt.py tryvar`): `importLayerPeers` 98.30 -> 98.76, size 736 -> 740
(retail 740), +3.40 matched bytes, no row lower.

**Example.**

```
formatNetId(work->peers_0x7488[slot].id_0x00.text_0x00, &entry->id_0x00);
strcpy(work->peers_0x7488[slot].name_0x0A.text_0x00, entry->name_0x20);
imported = &work->peers_0x7488[slot];               /* const NetPeerRec* */
importNetId(&work->peer_addresses_0x7908[slot], &imported->id_0x00);
...
strcpy(listed->id_0x00.text_0x00, imported->id_0x00.text_0x00);
```
