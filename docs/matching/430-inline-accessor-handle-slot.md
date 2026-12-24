---
id: 430
title: Two result-handle temporaries in swapped stack words: put the first in an inline accessor
status: works
problem: Two one-word handle temporaries (`ResNode`) at 0x8 and 0xC are exchanged.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 430. Two result-handle temporaries in swapped stack words: put the first in an inline accessor

**Problem.** Two one-word handle temporaries (`ResNode`) at 0x8 and 0xC are exchanged.

**Why it happens.** A local of an inlined helper is allocated apart from the caller's temporaries.

**How to work it.** `static inline const char* name(Model* m, s32 i) { ResNode own = ...; return name_of(own); }`.

**Result.** `pl_rig_slot_node_map` 99.91 -> 100 %.

**Example.**

```
static inline const char* node_name(Model* m, s32 i) { ResNode own = m->node(i); return own.GetName(); }
```
