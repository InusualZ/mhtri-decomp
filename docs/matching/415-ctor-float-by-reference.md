---
id: 415
title: A constructor's float argument loaded late: make that parameter const f32&
status: works
problem: Retail loads an inline constructor's float argument from the stack just before its store; ours loads it before the other arguments are computed.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 415. A constructor's float argument loaded late: make that parameter const f32&

**Problem.** Retail loads an inline constructor's float argument from the stack just before its store; ours loads it before the other arguments are computed.

**Why it happens.** A reference parameter of an inline constructor is read at the use, a value parameter at argument set-up.

**How to work it.** Change only the parameters retail loads late, and re-measure every user of the constructor: a register-held argument must stay by value.

**Result.** hud/cockpit_quest `cockpit_npc_digit_draw` 97.34 -> 100 % with `HudPos3(const f32& px, f32 py, const f32& pz)`; all three by reference drops `draw_frame_rect_z` to 95.73 %.

**Example.**

```
HudPos3(const f32& px, f32 py, const f32& pz) : x(px), y(py), z(pz) {}
```
