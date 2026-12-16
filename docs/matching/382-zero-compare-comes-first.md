---
id: 382
title: The zero compare comes first but its body last: test for zero around the switch
status: works
problem: A chain of `cmpwi` tests has the same values as ours, but 0 is tested first; the bodies are in the same order
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 382. The zero compare comes first but its body last: test for zero around the switch

**Problem.** Retail compares with 0 first and then with the other cases, while the body for 0 comes after all the others. In our switch
the compare with 0 comes last.

**Why it happens.** Zero is not a case of the switch. An `if` around the switch tests it, and the `else` arm lands behind the switch.

**How to work it.** Take the zero case out of the switch. Write `if (kind != 0) { switch (kind) { ... } } else { body }`.

**Result.** lobby/lb_pane_ui `lb_equip_box_wear_step`: 99.89 -> 100 %.

**Example.**

```cpp
switch (kind) { case 11: a(); break; default: b(); break; case 0: c(); break; }
if (kind != 0) { switch (kind) { case 11: a(); break; default: b(); break; } } else { c(); }
```
