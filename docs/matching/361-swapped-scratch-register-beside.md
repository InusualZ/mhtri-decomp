---
id: 361
title: A swapped scratch register beside a call made through a function-pointer cast: the cast hides an argument
status: works
problem: Two scratch registers are exchanged before a call that the source makes through a cast to another function type
tags: [source-shape, process]
applies: [Wii/1.3]
demo: 
---

# 361. A swapped scratch register beside a call made through a function-pointer cast: the cast hides an argument

**Problem.** The instructions are the same, but a value retail keeps in an argument register (r5, say) sits in r0 in ours, and no
declaration order moves it. The next call goes through a cast such as `((void (*)(u8, u16))callee)(a, b)`.

**Why it happens.** The cast was written because the argument list looked shorter than the prototype. Retail passes the remaining
argument in a register that already holds it for another purpose, so no extra instruction gives it away.

**How to work it.** Read which argument registers the callee uses, then look at what retail has in them at the call. Pass that value
and call through the real prototype. Function-pointer casts are not allowed in `src/` in any case.

**Result.** enemy/fn_8011D448 `em_parts_break`: 99.43 -> 100 %. The part group was in r5 for a shift and is also the third argument of
`quest_arena_need_add`; the owner's prototype was already right.

**Example.**

```cpp
quest_arena_need_add(self->team, self->field_0x01A, group);
/* not: ((void (*)(u8, u16))quest_arena_need_add)(self->team, self->field_0x01A); */
```
