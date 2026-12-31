---
id: 513
title: A global load that retail hoists above a byte store: make the variable a function-local static
status: works
problem: Retail loads a file-static float before the preceding field stores (stb) are done and ours loads it after them; the commutative fadds that use it also take their operands the other way round.
tags: [source-shape]
applies: [GC/3.0a5.2]
demo: 
related: [130]
---

# 513. A global load that retail hoists above a byte store: make the variable a function-local static

**Problem.** A function stores colour bytes into `self` and then reads a file-scope `static f32` phase. Retail's
`lfs` of the phase is scheduled above the `stb`s, and its later `phase + 2.0f` comes out as `fadds f0,f1(phase),f0`.
Ours loads the phase after the stores and adds the operands the other way round. A local copy of the phase, the operand
order and an f64 local all compile the same.

**Why it happens.** MWCC treats a file-scope static as memory that a store through a pointer may alias, so the load
cannot pass the stores. A static declared inside the function cannot have its address escape. The scheduler may then
move the load, and the value takes another register, which also flips the fadds operands.

**How to work it.** Move the variable into the only function that uses it (`static f32 s_caretPhase;` in the body),
as CF's `Base::calc` does with its `sfSelectedColorTimer`. Then write the update as `s_caretPhase += 2.0f;`. The
object's symbol becomes `s_caretPhase$<n>`. objdiff still pairs the relocations, and the map row can keep its name
until the data is claimed.

**Result.** `homebutton/hbm_text_panel` `hbmPanelUpdate` 97.39 -> 99.97 % (660 B). The `+=` and the inline
`hermite + 20.0f * SinDeg(phase)` added +0.4 B on top of +16.6 B.

**Example.**

```
void hbmPanelUpdate(HbmPanelView* self)
{
    static f32 s_caretPhase;
    ...
    self->unused_0x1A00 += 8;
    s_caretPhase += 2.0f;
}
```
