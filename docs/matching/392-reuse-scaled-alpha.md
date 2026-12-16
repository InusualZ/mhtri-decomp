---
id: 392
title: Reuse the selected alpha when scaling a material argument
status: works
problem: The body alpha starts in r3 and reaches the call in r9 while retail keeps it in r9 throughout.
tags: [source-shape, allocator, pragma]
applies: [Wii/1.3]
demo:
related: [278]
---

# 392. Reuse the selected alpha when scaling a material argument

In `em024_tev_color_update`, each damage check selects rim and body
alphas. MWCC converts them to floats, multiplies by the current opacity
and converts back to integers. The two body values were loaded into r3
even though the final argument went into r9.

Keep one pair of variables for both materials. Write each scaled result
back into its input and scope `#pragma opt_lifetimes off` to the function.

```cpp
rim = (s32)((f32)rim * self->field_0x1D4);
body = (s32)((f32)body * self->field_0x1D4);
```

The body now occupies r9 from the initial selection through its conversion.
Passing the multiplication directly in the call moved other argument setup
ahead of the conversion. Keeping the assignments separate preserved the
instruction order. All 1,340 bytes and 50 relocations matched.
