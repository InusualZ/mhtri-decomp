---
id: 165
title: An inline accessor makes a local a compiler temporary that is coloured ahead of the user locals
status: works
problem: A value read in a loop sits in the lowest callee-saved register (r23) where retail has it high (r28), renumbering every other saved register; or a call's hoisted float constants load in the wrong order.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [18, 63, 124]
---

# 165. An inline accessor makes a local a compiler temporary that is coloured ahead of the user locals

**Problem.** A value read in a loop (`tex = pp->texture[layer]`) takes the lowest saved register in ours and a high
one in retail, and every other saved register is renumbered around it; no declaration order moves it.

**Why it happens.** Read through a one-line `inline` accessor, the value is first the inline's return temporary, a
compiler web that enters colouring before the user locals (idea 63), so it gets the higher register. In the same way,
float arguments named as locals before a call fix the order their pool constants are loaded in.

**How to work it.** Read the value through a small `inline` accessor (`ef_particle_texture(pp, layer)`), and name a
call's float arguments as locals in retail's load order (`f32 max_lod = ...; f32 min_lod = 0.0f;`).

**Result.** `ef/ef_drawstrategyimpl` (Wii/1.3) `SetupGPTexture`: the LOD locals 97.31 -> 98.87, the accessor
98.87 -> 99.50 (`tex` r23 -> r28, the other saved registers to retail's numbers). Residual 99.50 (`tex` r28 vs r30).
`sound/sound_job` (Wii/1.3, -O3) `prim_rec_alloc` 98.62 -> 100: the accessor's temporary is numbered above the
frontend's `@` CSE temporaries as well (mwcc-debugger: `u32 count = prim_rec_count[list]` is `r34 count` below the
`list*4` CSE node `r37 @721`, so the index is coloured first and takes r5; through `prim_rec_count_get(list)` the count
is a codegen temporary above `@721`, coloured first, r5, and the index r6 - retail's order). Fifteen other spellings
(no local, casts, `+ 0`, post-increment, dead first web, operand order, `opt_lifetimes off`) left the node a local or a
later-created `@` and changed nothing.

**Example.**

```
inline EfTextureData* ef_particle_texture(EfDrawParticle* pp, int layer) { return pp->texture[layer]; }
tex = ef_particle_texture(pp, layer);   /* coloured first: r28; `pp->texture[layer]` gave r23 */
```

### Keep the first use inside the helper

In `eft_light_lantern_update` in `src/ef/eft018.cpp`, the original yaw
calculation differed at only three instructions. The compiler trace showed
two temporaries. The sum used r3 and the masked yaw used r30. The declaration
search reproduced 17 of 18 saved-register assignments and all 407 volatile
assignments. Splitting the addition and mask in the caller kept them together
but exchanged the yaw and pitch registers.

Pass the source record to the inline helper, compute the yaw in a `u32`,
mask it in a second statement, rotate the offset there and return the yaw.
A helper that only computes the angle leaves the sum in r3. Including
`rotVecY` keeps the whole `addis`, `subi`, `clrlwi` sequence in r30
and matches all 10,096 bytes and 559 relocations with Wii/1.3.

### A helper that stores a field and returns it

`SYNSetupModulationEnvelope` in `src/SYN/synenv.c` kept `peak` in r31 and the `voice` parameter in r30; retail has
them the other way round, and no declaration order moves a parameter above a local. Reading, storing and returning
the value in a `static inline` (`peak = SYNSetModPeak(voice);`) makes it a temporary and matched the function
(98.16 -> 100 %).

### The reverse: drop the accessor when retail colours the value after the walkers

`userdata_util` `exportEquipRecord` and `exportItemBoxPage` read the save block through the `userdata_block()`
inline. Its return temporary is coloured first (r31) where retail has the block in r29, below the two loop walkers.
`Q_UserData* user = (Q_UserData*)lobby_world_block;` keeps it a named local, coloured after them: `exportEquipRecord`
98.03 -> 100 %, and `exportItemBoxPage` 96.39 -> 97.66 % (then 100 % with idea 515). `regsim run` named it: its plan
declared the `@` node as a local.
