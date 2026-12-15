---
id: 351
title: A virtual destructor takes its slot from declaration order: declare it before the other virtuals
status: works
problem: A virtual destructor call loads slot 0x0C where retail loads 0x08, and the row is otherwise identical
tags: [vtable]
applies: [Wii/1.3]
demo: 
---

# 351. A virtual destructor takes its slot from declaration order: declare it before the other virtuals

**Problem.** A destructor call through the table reads `lwz r12,0xc(r12)` where retail reads `lwz r12,0x8(r12)`.

**Why it happens.** MWCC numbers virtual slots in declaration order, and the destructor has no reserved slot. A root class
that declares another virtual first gives that one slot 0x08 and the destructor 0x0C. A derived class cannot repair it: an
override keeps the slot its base gave it.

**How to work it.** In the root class of the hierarchy, declare the destructor at the place its slot has in retail's table,
normally before every other virtual. If another virtual has to stay the key function, leave it undefined in this unit
(idea 68): the key function is chosen separately from the slot order.

**Result.** homebutton/hbm_value `SysKbdVuObject::~SysKbdVuObject`: 99.99 -> 100 % once `HbmKbWidgetRoot` declares its
destructor before `create`.

**Example.**

```cpp
class Root { public: virtual void create(); virtual ~Root() {} };   /* ~Root in slot 0x0C */
class Root { public: virtual ~Root() {} virtual void create(); };   /* ~Root in slot 0x08 */
```
