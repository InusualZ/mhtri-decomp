---
id: 504
title: A class template's operator= instance trails the TU; an explicit noinline inline specialization emits it behind its caller
status: works
problem: After the idea-321 reorder every symbol is in place except the `ResCommon<T>::operator=` instances, which come out last in `.text` instead of right after the `ResX::operator=` that calls them.
tags: [source-shape, sections]
applies: [Wii/1.3]
demo: 
related: [321, 169, 312]
---

# 504. A class template's operator= instance trails the TU; an explicit noinline inline specialization emits it behind its caller

**Problem.** `textorder.py` on a unit already reordered with idea 321 still lists the `__as__Q34nw4r3g3d<N>ResCommon<...>`
copies at the very end of our `.text`, while retail emits each one directly behind the derived handle's `operator=`
that calls it.

**Why it happens.** A member of a class template defined in a shared header (`g3d_rescommon.h`'s
`ResCommon<T>::operator=`) is instantiated at the end of the translation unit. Retail's copy is a deferred inline
that the call-graph walk emits after its first referencer, as with every other helper (idea 321).

**How to work it.** Define the instance in the unit as an explicit specialization marked `__declspec(noinline)
inline`, before its caller, with the same body. Do this only for the instantiations whose position is wrong. The
shared template stays in the header for the other units. Re-run `textorder.py`.

**Result.** `g3d/g3d_draw1mat1shp` (2026-12-31): with the 321 reorder and SetupMaterial moved after its helpers,
two trailing instances (`ResMatMiscData`, `ResMatFurData`) were the last text-order residual; the specializations
gave 0 out of order. With the `.sdata` "ref" statics written as `__FUNCTION__` (idea 169) the unit is flipcheck
READY and was flipped (main.dol OK).

**Example.**

```
template <>
__declspec(noinline) inline nw4r::g3d::ResCommon<nw4r::g3d::ResMatMiscData>&
nw4r::g3d::ResCommon<nw4r::g3d::ResMatMiscData>::operator=(const ResCommon<nw4r::g3d::ResMatMiscData>& rhs) {
    mpData = rhs.mpData;
    return *this;
}
```
