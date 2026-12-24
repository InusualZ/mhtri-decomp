---
id: 422
title: Retail computes a later argument before the first one: the later one is an inline helper
status: works
problem: Ours computes `&self->member` (the first argument) before the chain that builds the second; retail computes it last.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 422. Retail computes a later argument before the first one: the later one is an inline helper

**Problem.** Ours computes `&self->member` (the first argument) before the chain that builds the second; retail computes it last.

**Why it happens.** MWCC evaluates an argument that holds an inlined call ahead of the simple ones.

**How to work it.** Put the second argument's computation in a `static inline` helper with its own local.

**Result.** lobby/lb_screen_step `lb_smith_kakou_preview_set` 98.67 -> 100 %. The same helper with a draw-mode flag body did not move `lb_smith_attach_draw`.

**Example.**

```
static inline Mat* materials(s32 kind, s32 item) { Recipe* r = kakou_data[kind]; r += item; return r->materials; }
```
