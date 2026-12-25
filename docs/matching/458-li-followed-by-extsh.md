---
id: 458
title: An li followed by extsh on a constant argument: the value passed through an inline helper's s16 parameter
status: works
problem: Retail emits `li r6,0x200; extsh r6,r6` for a constant argument of an `int` parameter; ours has the `li` alone and is 8 B short per call.
tags: [source-shape]
applies: [Wii/1.0, Wii/1.3]
demo: 
---

# 458. An li followed by extsh on a constant argument: the value passed through an inline helper's s16 parameter

**Problem.** Retail emits `li r6,0x200; extsh r6,r6` for a constant argument of an `int` parameter; ours has the `li` alone and is 8 B short per call.

**Why it happens.** An inline function with an `s16` parameter keeps the parameter's conversion after the constant is substituted.

**How to work it.** Under `-opt nopeephole` (the menu library), wrap the call in a `static inline` helper whose parameters are `s16` and pass the other arguments through as parameters too (`font, table, buffer, width, height`); helpers that read globals inside scored lower.

**Result.** `menu/menu_sysmsg` `kbd_layout_load` 98.13 -> 100. A reduced scratch file (same flags, plain class) folds the constant and emits no `extsh`, so there is no demo; verify on the unit.

**Example.**

```
static inline void load_sheet(Font* f, const u16* t, void* buf, s16 w, s16 h) { f->Load(t, buf, w, h); }
load_sheet(font, table, buffer, 512, 512);
```
