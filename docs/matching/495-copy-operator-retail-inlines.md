---
id: 495
title: A copy operator retail inlines in one function and calls in another is the implicit one: drop the declaration
status: works
problem: retail copies a POD record inline (all loads, then all stores) in one function and calls its `__as__` in another; ours copies field by field through a declared member
tags: [source-shape, linker]
applies: []
demo: 
---

# 495. A copy operator retail inlines in one function and calls in another is the implicit one: drop the declaration

**Problem.** The map has an `__as__<Type>FRC<Type>` row, so a header declares `Type& operator=(const Type&)` and
some unit defines it out of line. One retail function then calls that copy, while another copies the record
inline as an aggregate: four `lha` and then four `sth`. With a declared out-of-line member, the inline copy cannot be
reproduced. A hand-written field-by-field helper interleaves the loads and stores, and the function's score falls.

**Why it happens.** The operator is the compiler's implicit assignment. MWCC inlines it everywhere except under
`#pragma dont_inline on`, where it is called and emitted as a weak copy after its first caller. The link keeps
the first copy and drops the others. The map row is that kept copy.

**How to work it.** Remove the member declaration, so that the record is POD again, and write the copies as plain
assignments (`a = b;`). For the kept copy to land where retail's does, the unit that owns its address needs a
caller under `dont_inline` immediately before it. If retail has no such function, use an uncalled member that the
link strips (`tools/elf/objextab.py` drops a stripped function's unwind entries too; idea 147 covers stripped
functions).

**Result.** `GXColorS10` (`__as__10GXColorS10FRC10GXColorS10`, 0x8009639C in `g3d/g3d_resmat.cpp`):
`homebutton/hkb_material` `Material::Init` went from 67.43 % to 100 %, and the constructor still calls the copy.
`g3d_resmat` stayed byte-identical in the link: its copy is emitted after an uncalled
`ResMatTevColor::GXGetTevColorS10`, and `main.dol` is OK.

**More cases.** `GXColor` (`__as__8_GXColorFRC8_GXColor`, 0x8004C4F0, kept in `userdata_item.cpp`): the
`color_rgba_copy` stand-in left 12 game units (light, lobby, menu, enemy, ef, quest, screen and sprite code) as
plain `dst = src;` assignments, each caller under a scoped `dont_inline on`; every function kept its score and
`main.dol` stays OK. Where the copied value arrives as a word, the caller reads it through `GXColorWord` (`gx.h`).
nw4r::ef `SetupGPColor` (`ef/ef_drawstrategyimpl.cpp`) looked like a limit: it calls the copy, yet the
`IsValidPointer`/`MulColorComponent` helpers appeared inlined, and no inline-tuning pragma separated the two (94.14 %).
The helpers were never functions. Retail's guard is the six-flag macro `EF_VALID_PTR_ASSERT`, with six `li 1`, and
the rounded products `(a * b + 0x80) >> 8` are written out, as in the Pokemon Rumble decomp's `_SetupTevReg`. With
those expansions, function-wide `dont_inline on` reaches 100 % at 2280 B (97.08 % before the RGB product order
was fixed: g and b go into locals before r). When a function calls an implicit copy but seems to inline other
helpers, check first that those helpers are not macros or written-out expressions.

**Example.**

```
typedef struct GXColorS10 { s16 r, g, b, a; } GXColorS10;   /* no operator= */
mTevCols[0] = DefaultBlackColor;                            /* inlined: four lha, four sth */
#pragma dont_inline on
*tevCol = *resTevCol;                                       /* bl __as__10GXColorS10FRC10GXColorS10 */
```
