---
id: 339
title: Recover allocation subtotals from the add tree
status: works
problem: An allocation uses the correct element counts and strides, but the compiler combines the counts in a different order.
tags: [source-shape, allocator]
applies: [GC/3.0a5.2]
demo:
related: [333]
---

# 339. Recover allocation subtotals from the add tree

**Problem.** The material allocator already grouped its requests by element size. Its
instruction count was correct but the additions feeding the allocation call differed.

**How to work it.** Label the incoming registers with the corresponding parameters.
Starting at the allocation call, trace each add back to the element counts it combines.
Use those groups in the expression, and try naming the subtotals whose instructions
appear early. Check the entire function because moving a subtotal can change other
registers even if the byte count is identical.

**Result.** In `Material::ReserveGXMem`, three locals identified the combined swap
and channel count, the SRT byte size and a four-field stage subtotal. Retail adds
the texture-map and TEV-stage sizes separately. This matched all 1,900 bytes and
14 resolved relocations. All 81 compiled siblings retained their code and targets.

**Example.**

```cpp
const u32 swapChanWords = tevSwapNum + chanCtrlNum;
const u32 srtSize = (indSRTNum + texSRTNum) * sizeof(TexSRT);
const u32 stageWords = (blendModeNum + matColNum) + (indStageNum + texCoordGenNum);
```
