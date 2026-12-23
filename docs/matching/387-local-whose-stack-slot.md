---
id: 387
title: A local whose stack slot lies below the call temporaries belongs to an inlined helper: write the helper
status: works
problem: An address-taken local sits at the top of the small stack slots in ours and at the bottom in retail, below the temporaries of by-value arguments
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 387. A local whose stack slot lies below the call temporaries belongs to an inlined helper: write the helper

**Problem.** The frame has retail's size, but the slots are in another order: an `int` whose address goes to one call is below the copies
made for by-value struct arguments, where ours puts it above them.

**Why it happens.** Measured on Wii/1.3: a function's own locals get their slots before the temporaries of its calls. A helper's locals
are added when it is inlined, after both.

**How to work it.** Move the statements that use the local into a `static inline` function that returns the result. Look for the same
treatment of the code next to it: repeated blocks (here four identical sends) and early-exit loops (`beq` over a `b`) are
often inlined helpers too, and each one also corrects the registers.

**Result.** DWCi/natneg `DWCi_natNegSendInit`: 98.83 -> 99.45 % with the local-port helper and the existing send helper, 99.50 % with the
local-address walk as a helper as well (its size then equals retail's). The port helper alone changes nothing.

**Example.**

```c
static inline u16 localPort(s32 sock) {
    SockAddr local;
    int len = 8;                                   /* slot below the caller's temporaries */
    if (getLocalName(sock, &local, &len) == -1) return 0;
    return local.port;
}
```

**A compare helper returns the int.** In `pl_rig_weapon_load` (lobby/lb_equip_page, 99.97 -> 100 %) the file assign, the material compare
and the node copy are three inline helpers, so their address-taken locals sit below the function's own, in call order. The compare
helper returns `memcmp`'s `s32` and the caller tests `== 0`; a `bool` return adds a `cntlzw`.
