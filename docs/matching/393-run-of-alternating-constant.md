---
id: 393
title: A run of alternating constant stores into two tables is an unrolled loop: the constant is loaded before the bases
status: works
problem: Sixteen `stb` of zero into two tables in turn match, but retail loads the zero before the first table address
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 393. A run of alternating constant stores into two tables is an unrolled loop: the constant is loaded before the bases

**Problem.** A function clears two small tables with one store after the other. Only the place of the `li r0,0` differs.

**Why it happens.** The stores are a loop that the compiler unrolled completely. It takes the constant out of the loop, so the constant is
loaded before the table addresses. Stores written one by one load it at the first store.

**How to work it.** Write the loop over both tables.

**Result.** lobby/lb_companion_ui `lb_entry_flags_clear`: 99.25 -> 100 %. It keeps its scoped `opt_propagation off`; without that the
unrolled loop has two instructions more.

**Example.**

```cpp
seen[0] = 0; handled[0] = 0; seen[1] = 0; handled[1] = 0; /* ... */
for (i = 0; i < 8; i++) { seen[i] = 0; handled[i] = 0; }
```
