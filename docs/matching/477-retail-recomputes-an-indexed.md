---
id: 477
title: Retail recomputes an indexed address the compare already formed: name the counter's enum cast in a local
status: works
problem: Retail emits a second `slwi`/`mulli` of the loop counter for an array entry the loop already addressed; ours reuses the first offset register and is one instruction short.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 477. Retail recomputes an indexed address the compare already formed: name the counter's enum cast in a local

**Problem.** A loop compares `&cache[(Enum)i]` and then copies into the same entry. Retail forms the entry's address
twice (`add r4,r24,r31` for the compare, then `slwi r0,r27,5; add r3,r24,r0` for the copy); ours reuses the
strength-reduced offset of the compare and is 4 bytes shorter.

**Why it happens.** Every `(Enum)i` written inline is the same expression as the counter, so the common-subexpression
pass shares one offset. Copying the cast into a local (`Enum id = (Enum)i;`) makes a second variable: the compare's
address comes from the induction offset and the later uses index through `id`, which the optimizer does not fold back.

**How to work it.** Declare the enum-typed local the SDK uses and route every index, shift and call argument through
it. If only the registers differ afterwards, run regsim: the declaration order of the local among the others fixes them.

**Result.** `g3d/g3d_state` (nw4r's TexState::LoadResTexObj / TlutState::LoadResTlutObj, doldecomp/ogws's
g3d_state.cpp spelling): `g3d_tex_obj_cache_load` 98.28 -> 100 % (240 -> 244 B), `g3d_tlut_obj_cache_load` 98.02 ->
98.77 -> 100 % (208 -> 212 B, then `pTlut`, `id`, `i`, `bit` declared in regsim's order).

**Example.**

```cpp
for (u32 i = 0; i < 8; i++) {
    _GXTexMapID id = (_GXTexMapID)i;          /* was: (_GXTexMapID)i at every use */
    const GXTexObj* obj = res.GetTexObj(id);
    if (!equal(obj, &cache[id])) { copy(&cache[id], obj); GXLoadTexObj(obj, id); }
}
```
