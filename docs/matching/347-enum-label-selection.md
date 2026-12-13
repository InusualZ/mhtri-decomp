---
id: 347
title: Use an enum to keep a branch between consecutive label IDs
status: works
problem: An integer ternary produces subfc and subfe while retail loads the default ID between cmpwi and bge.
tags: [source-shape]
applies: [Wii/1.3]
demo:
related: [240, 261, 267]
---

# 347. Use an enum to keep a branch between consecutive label IDs

In `cockpit_take_menu_draw`, the item count selects one of two sprite
labels. Retail compares the count to ten, loads the two-digit label,
then branches over the single-digit label when the count is at least ten.

Initializing the default before the test moves its load ahead of the
count load. A ternary with plain integer IDs makes MWCC compute the
selection with carry instructions. The resulting function is 12 bytes
too large. Even the two-arm `if` from entry 267 takes that path here.

Give the labels a common enum type and keep both arms in that type.

```cpp
enum TakeCountLabel { SingleDigit = 0xE7A, DoubleDigit = 0xE7B };
TakeCountLabel id;
id = pair.count < 10 ? SingleDigit : DoubleDigit;
```

Wii/1.3 checks for adjacent integer constants when lowering a conditional.
The enum arms avoid that rewrite. Test the direction of the comparison
as well. Swapping the arms and using `>=` left three words different.
The form above matched all 1,600 bytes and 79 relocations.
