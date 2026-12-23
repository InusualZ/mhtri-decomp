---
id: 400
title: Retail reloads a colour word before each FIFO store: pass the colour by non-const reference
status: works
problem: Retail loads a colour word again before each store to the GX FIFO; ours loads it once
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 400. Retail reloads a colour word before each FIFO store: pass the colour by non-const reference

**Problem.** A draw helper writes the same colour into the FIFO several times. Retail loads the colour word before each store. Ours keeps it
in a register after the first load.

**Why it happens.** A store to `GXWGFifo` may alias the colour when the colour is reached through a non-const reference, so the compiler must
load it again. Through a `const` reference it assumes the value has not changed.

**How to work it.** Pass the colour as `GXColor&` (not `const GXColor&`) and read it as `*(u32*)&color`. Check every caller still builds.

**Result.** homebutton/tiHKBManager `hkbGuiDrawLine` 97.32 -> 100 %. `hbmGuiDrawQuad` (homebutton/hbm_gui_draw) records the same residual
and has not been tried.

**Example.**

```cpp
void draw_line(const GXColor& color) { ... GXWGFifo.u32 = *(const u32*)&color; ... } /* one lwz */
void draw_line(GXColor& color)       { ... GXWGFifo.u32 = *(u32*)&color; ... }       /* lwz before each stw */
```
