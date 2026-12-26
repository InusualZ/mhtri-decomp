---
id: 440
title: A base-plus-nibble-address sum is a static inline with named quotient and remainder, added to the base at the call
status: works
problem: A function that adds `base + 2 + n / 14 * 16 + n % 14` has retail's size but its registers and the order of the two `mulli` differ throughout.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [165]
---

# 440. A base-plus-nibble-address sum is a static inline with named quotient and remainder, added to the base at the call

**Problem.** A DSP ADPCM address is written as a macro over `base` and the sample count. Size matches, but the
address arithmetic is associated differently and the registers differ (92.31 %).

**Why it happens.** The macro folds `base + 2` first. Retail builds `2 + frames * 16 + rest` as one value and adds
the base afterwards, which is what an inline helper with two named locals produces. No parenthesising of the macro
reproduces it.

**How to work it.** Write `static inline u32 Nibble(u32 count) { u32 frames = count / 14; u32 rest = count % 14;
return 2 + frames * 16 + rest; }` and use `base + Nibble(count)`. Under `#pragma dont_inline on`, reset the pragma
around the caller. Then check the order of the assignments that precede it, and try the base itself through a second
accessor (idea 165).

**Result.** `SYN/synpitch` `SYNVoiceSetupAdpcm` (532 B, Wii/1.3): 92.31 -> 96.44 with the helper, 98.35 with `adpcm`
assigned before `base`, 98.61 with the base read through an inline accessor. The helper's form follows
github.com/Etrainquandt17/Whippy `synsample.cpp`.

**Example.**

```c
loopAddress = base + SYNAdpcmNibble(layer->loopStart);
```
