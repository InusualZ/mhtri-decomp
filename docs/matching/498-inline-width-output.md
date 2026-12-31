---
id: 498
title: An inline output reference preserves a repeated rectangle load and the saved float registers
status: works
problem: Direct subtraction loses the second load of a rectangle edge. A value-returning getter restores the load but rotates three saved floating-point registers.
tags: [source-shape, allocator]
applies: [GC/3.0a5.2]
demo:
related: [288]
---

# 498. An inline output reference preserves a repeated rectangle load and the saved float registers

In `homebutton/hkb_textbox.cpp`, `TextBox::DrawSelf` passes the left edge
to `SetCursor` and reads it again for the width. Retail loads stack offset
0x58 twice. Direct subtraction in the caller removes the second load.
Using `Rect::GetWidth()` restores it, but changing the declaration order
alone still leaves ten different instructions.

```cpp
inline void GetTextWidth(f32& width, const ut::Rect& rect) {
    width = rect.right - rect.left;
}
```

Declare the alignment, text width and line width in that order in the
caller. Pass the text width to this helper after setting the cursor.
Use the same helper on the measured line rectangle inside
`CalcLineStrNum`. Keep a named line offset for the cursor calculation.

Check both loads and the registers across the writer copy's destructor.
Alignment uses f30, text width f29 and line width f28. The zero used for
the writer copy stays in f31. This matches 1,384 bytes and 26 relocations.
