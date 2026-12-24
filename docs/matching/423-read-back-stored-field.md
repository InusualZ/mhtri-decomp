---
id: 423
title: frsp or clrlwi on a parameter right after it is stored: read the stored field back
status: works
problem: Retail converts a parameter (`frsp`, or `clrlwi; extsb`) right after `stfs`/`stb`; ours passes the register raw.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 423. frsp or clrlwi on a parameter right after it is stored: read the stored field back

**Problem.** Retail converts a parameter (`frsp`, or `clrlwi; extsb`) right after `stfs`/`stb`; ours passes the register raw.

**Why it happens.** Copy propagation forwards the stored value and keeps the conversion of the field's load.

**How to work it.** Write `self->rate = speed; f(self->rate);` instead of passing `speed` again.

**Result.** enemy/em_common `em_mot_speed_set` 83.57 -> 100 % (f64, inline and pragma variants never did); enemy/enemy_control `emc_status_report` 99.67 -> 100 %.

**Example.**

```
self->rate = speed; apply(self->rate);
```
