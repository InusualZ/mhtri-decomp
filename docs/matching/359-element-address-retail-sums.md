---
id: 359
title: An element address retail sums into the base's own register: load the base into the pointer, then add the index in place
status: works
problem: Retail forms `&base[i]` with `add rB,rB,rI`, over the loaded base; ours adds into a fresh register, and nothing else differs
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 359. An element address retail sums into the base's own register: load the base into the pointer, then add the index in place

**Problem.** `T* one = &global->objects[index];` is a load, a multiply and an add in both objects. Retail's `add` writes the register
that holds the base; ours writes another one, and the uses that follow read that one.

**Why it happens.** The subscript gives the sum a temporary of its own. An in-place `+=` on the pointer variable makes the base and the
sum one variable, so they share a register.

**How to work it.** `T* one = global->objects;` then `one += index;`. Idea 233 is the opposite case (the base must keep its own
register), and idea 167 covers a wrong operand order inside the `add`.

**Result.** Pl/player_control `player_move_start`: 99.64 -> 100 %. Pl/pl_act `fn_802693C4`: 99.66 -> 100 %.

**Example.**

```cpp
_PLWORK* one = global->objects;
one += index;                      /* not: one = &global->objects[index]; */
```
