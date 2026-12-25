---
id: 464
title: Two constructed locals with one address used throughout: retail reads the first and leaves the second unread
status: works
problem: Both objects' constructors match (`addi r3,r1,0x14` then `addi r3,r1,0x10`), but a later use passes `0x10(r1)` where retail passes `0x14(r1)` again.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [387]
---

# 464. Two constructed locals with one address used throughout: retail reads the first and leaves the second unread

**Problem.** A function constructs two small objects of one class in a row (two `ResNode h0(NULL), h1(NULL)`
calls at `0x14(r1)` and `0x10(r1)`, both matching). The first lookup uses `0x14(r1)`, and a later loop's lookups use
`0x10(r1)` in ours but `0x14(r1)` in retail: one `ARG` row per use, nothing else differs.

**Why it happens.** The constructor calls fix both slots, so they always match. The slot a use reads comes from the
object the source names. Retail named the first object at every use, and the second one is constructed and never read.
The compiler does not remove a constructor call with side effects, even when nothing reads the object.

**How to work it.** When both constructors match and only the later uses read the other slot, point those uses at the
first object. Keep the second declaration, because its constructor call is in retail. Re-measure the unit.

**Result.** `ef/eft022_fx` `EftModelCallback::ExecCallbackC` (Wii/1.3): 99.99 -> 100 %, the unit's `.text` 100 %
(the loop's `res_node_assign`/`res_node_mtx_id_get` go through `h0`).

**Example.**

```cpp
nw4r::g3d::ResNode h0((void*)0);
nw4r::g3d::ResNode h1((void*)0);   /* constructed, never read */
...
res_node_assign(&h0, &id1);        /* not &h1 */
dst = &mtx_arr[res_node_mtx_id_get(&h0)];
```
