---
id: 353
title: A base destructor called with flag 0 from another unit is the derived class's own destructor
status: works
problem: A deleting-destructor wrapper calls another class's destructor with `li r4,0` where an explicit qualified call compiles to `li r4,-1`
tags: [vtable, source-shape]
applies: [Wii/1.3]
demo: 
---

# 353. A base destructor called with flag 0 from another unit is the derived class's own destructor

**Problem.** A small function tests `self`, calls a widget's destructor with `li r4,0` and frees `self` when its own flag is
positive. Written as a C wrapper around `p->Widget::~Widget()` it matches except for the flag: ours passes `li r4,-1`.

**Why it happens.** MWCC passes -1 for an explicit destructor call and 0 when a derived destructor runs its base's. So the
row is the destructor of a class derived from the widget, and the compiler writes the whole wrapper.

**How to work it.** Declare the derived class and define its destructor empty, `Field::~Field() {}`, in the unit that owns
the row. That also makes it the class's key function (idea 68), so the table and the this-adjusting thunks are emitted there:
remove their hand-written copies. Keep a byte that the base's own virtuals read and write in the base. An intermediate
class holding it gives the derived destructor a second null test.

**Result.** homebutton/hbm_value 0x8055E8F0: 99.95 % with a qualified call, 95.45 % with an intermediate class, 100 % as
`HbmKbPredictField::~HbmKbPredictField() {}`. `__vt__17HbmKbPredictField` and its thunk are then compiler output. The same change closed
homebutton/hbm_text_panel `HbmKbTextWidget::~HbmKbTextWidget` (98.64 -> 100 %), whose C wrapper kept a second null test,
and homebutton/hbm_kb_cursor `HbmKbMemoCursor::~HbmKbMemoCursor` (0 -> 100 %).

**Example.**

```cpp
class Field : public Widget { public: virtual ~Field(); };
Field::~Field() {}   /* beq; li r4,0; bl __dt__6WidgetFv; cmpwi flag; bl __dl__FPv */
```
