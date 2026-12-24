---
id: 419
title: Retail keeps a call result in r3 and masks a copy: assign inside the test, then decrement
status: works
problem: Retail masks a call result into r0 and subtracts from the raw r3; ours subtracts from the masked copy.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 419. Retail keeps a call result in r3 and masks a copy: assign inside the test, then decrement

**Problem.** Retail masks a call result into r0 and subtracts from the raw r3; ours subtracts from the masked copy.

**Why it happens.** One variable assigned inside the test keeps the unmasked result live for the decrement.

**How to work it.** `if ((s = f()) == 0) return; s--;` in place of `n = f(); if (n == 0) return; s = n - 1;`.

**Result.** menu/menu_infomation `Put_equip_dtl_basis_sword_colorX` 99.95 -> 100 %.

**Example.**

```
u8 s; if ((s = count_get()) == 0) return; s--;
```
