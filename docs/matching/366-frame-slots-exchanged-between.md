---
id: 366
title: Frame slots exchanged between a named local and a call result: take the result by const reference so it stays a temporary
status: works
problem: Only two stack offsets differ: a small object returned by value and another local have each other's slot
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 366. Frame slots exchanged between a named local and a call result: take the result by const reference so it stays a temporary

**Problem.** A handle returned by value is stored in a named local only to pass its address to the next call. The code is equal, but
that local and a second one have exchanged slots.

**Why it happens.** Named locals and compiler temporaries get their slots in separate groups. Retail's object is a temporary, which is
what a by-value result bound to a `const T&` parameter produces.

**How to work it.** Give the callee a `const T&` parameter in its owner header (the register interface is the same as for a pointer) and
nest the call. This usually also removes a cast at each caller.

**Result.** enemy/em007_act `em007_model_copy_bind_nodes`: 99.94 -> 100 %. The callee and its other callers in lobby/lb_equip_page are
unchanged.

**Example.**

```cpp
const char* em007_res_node_name(const nw4r::g3d::ResNode& node);
mdl->GetResNode(em007_res_node_name(other->GetResNode(i)));   /* not: ResNode src = other->GetResNode(i); ... &src */
```
