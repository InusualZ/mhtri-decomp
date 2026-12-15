---
id: 350
title: Under a function-wide dont_inline, return the handle temporary from the callee as a POD struct
status: works
problem: A class temporary built from a callee's u32 result becomes a `bl __ct__` once the caller has to compile under `#pragma dont_inline on`
tags: [pragma, source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 350. Under a function-wide dont_inline, return the handle temporary from the callee as a POD struct

**Problem.** `end_edit(&HandleTemp(copy_to(...)).mHandle)` wraps a `u32` result in a class temporary to take its address.
When another statement of the same function needs `#pragma dont_inline on` (an out-of-line copy constructor call), the
temporary's inline constructor turns into `bl __ct__10HandleTempFUl` and the row falls.

**Why it happens.** The pragma state is read once for the whole function, so it cannot be opened for one statement
(idea 290 has the one-declaration-ahead detail). The spellings that avoid the constructor lose something else: a named
local takes a frame slot above the temporaries (idea 285), and a `ResHandle()` temporary assigned inside the expression
has its address hoisted into a saved register. A one-word POD struct comes back in `r3`, and taking the address of the
call's result makes a real temporary, in creation order, with no constructor to inline or to call.

**How to work it.** Declare the callee as returning the POD handle struct instead of `u32`, and write
`end_edit(&copy_to(...))`. The callee's own code does not change (`ResHandle result; result.mpData = ...; return result;`).
`__attribute__((always_inline))` on the constructor does nothing on this compiler.

**Result.** g3d/g3d_scnmdl `InitBuffer`, under the pragma its `ResMdl view(GetResMdl())` copy needs: 97.33 % with the
class temporary, 99.83 % with a named local or a `const u32&`, 100 % with the POD return. The five `*_copy_to` callees stay
at 100 %, and g3d/g3d_scnmdlsmpl's `ScnMdlSimple` constructor goes from 98.79 to 100 % under the same pragma.

**Example.**

```cpp
extern "C" ResHandle res_mat_pix_copy_to(ResHandle* pSelf, u32 pDst);   /* was: u32 */

#pragma push
#pragma dont_inline on
void ScnMdl::InitBuffer()
{
    ResMdl view(GetResMdl());                                  /* bl: the out-of-line copy constructor */
    res_mat_pix_end_edit(&res_mat_pix_copy_to(handle, dst));   /* a temporary, no constructor call */
}
#pragma pop
```
