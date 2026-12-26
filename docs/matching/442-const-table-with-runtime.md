---
id: 442
title: A const table with runtime initialisers is scheduled differently from a non-const one in __sinit
status: works
problem: in __sinit one pointer load of a runtime-initialised table is scheduled a few instructions early
tags: [source-shape, data]
applies: []
demo:
---

# 442. A const table with runtime initialisers is scheduled differently from a non-const one in __sinit

**Problem.** The static initialiser of tables whose entries copy pointers from a non-const array has the right instructions with one `lwz` placed early; hand-written initialising constructors written to fix the order do not.

**Why it happens.** The `const` qualifier on the initialised object changes how the initialiser's loads may move past the stores into it.

**How to work it.** Declare the tables `const` (definition, header and the pointer members that reach them), then write every entry's initialiser in place; remove any helper that stored entries by hand.

**Result.** `homebutton/hkb_cellphone_keys` `__sinit` 99.27 -> 100 (19 tables of 12 entries), unit flipped to Matching, main.dol OK. `static` on the source array made no difference; `const` on the tables with the hand-written store helper does not compile.

**Example.**

```
const Key table[2] = {{names[0], L"a"}, {names[1], L"b"}};
```
