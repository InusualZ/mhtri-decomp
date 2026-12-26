---
id: 439
title: A const table with run-time initialised words hoists its loop-invariant loads
status: works
problem: a loop over a table keeps retail's hoisted count/group loads only with pragmas and locals, and the registers still rotate
tags: [source-shape, allocator, data]
applies: [Wii/1.3, GC/3.0a5.2]
demo: 439-const-table-with-run.cpp
---

# 439. A const table with run-time initialised words hoists its loop-invariant loads

**Problem.** A create loop walks a table (`for i`), and an inner loop walks each entry's animations. Retail loads the
entry's count and group pointer once before the inner loop. With the table declared without `const` the port only
gets that with locals plus `opt_loop_invariants off`, and then the callee-saved registers are rotated.

**Why it happens.** The table has words initialised from variables, so it lives in `.data` and is patched by
`__sinit` whether or not it is `const`. Only `const` tells MWCC that the calls in the loop cannot write it, so it
hoists the loads itself, as compiler temporaries that colour differently from source locals.

**How to work it.** Declare the table `extern const T name[n] = {...}` (plain `const` at namespace scope would make it
local and change the binding), read it through `const T& def = name[i]`, spell every use `def.field` with no local,
and remove the pragmas. In the same units the `__sinit` store order changed with `const` too.

**Result.** 100 %: `create__10HbmKbChild` 99.55 and `__sinit_\hbm_kb_child_cpp` 89.74, `create__9HbmKbList` 99.23,
`hbmKbWidgetCreateParts` 98.94 (also needed the base part's constructor to set the default type, as in the
library), `create__12HbmAnimPanel` 99.58, `create__18HkbCellphoneKeypad` 99.90.

**Example.**

```
extern const Def defs[2] = {{gName, 3}, {gOther, 4}};
for (u16 i = 0; i < 2; i++) {
    const Def& def = defs[i];
    for (u16 j = 0; j < def.count; j++) use(def.name);
}
```
