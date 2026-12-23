---
id: 405
title: Check loop entry when hoisted instructions appear in the wrong order
status: works
problem: Two callback addresses and a constant load use the right registers but appear in a different order before a fixed-count loop.
tags: [source-shape, tooling]
applies: [Wii/1.3]
demo:
---

# 405. Check loop entry when hoisted instructions appear in the wrong order

In `KPADInitEx`, the two WPAD callback registrations already run in
the right order. Only the three instructions before the loop differ.
The original `for` loop loads the high addresses of the connect and
sampling callbacks, then loads 1. Retail loads the sampling address,
then 1, then the connect address.

Compare the MWCC debugger dumps immediately before and after loop
code motion. In the first dump the high addresses appear beside their
calls. In the second they have moved to the loop preheader. The order
is already wrong before instruction scheduling.

All four channels must be initialized, so the first iteration can run
unconditionally. Keep both calls in place and change only the loop
entry and test.

```c
i = 0;
do {
    /* Initialize channel i. */
} while (++i < 4);
```

The new preheader places the connect address last. All 1,092 bytes
and 65 relocations match. Check that the loop always runs at least
once before applying this change to a variable count.
