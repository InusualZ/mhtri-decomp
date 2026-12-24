---
id: 408
title: An 8-byte `li r4,0` + `b <ctor>` thunk an array constructor names is MWCC's `__defctor` for a defaulted-argument constructor
status: works
problem: A static array's `__construct_array` names an 8-byte function that tail-calls a constructor with a zero argument, and no user constructor spelling produces the tail call
tags: [source-shape, data]
applies: [Wii/1.3]
demo: 
---

# 408. An 8-byte `li r4,0` + `b <ctor>` thunk an array constructor names is MWCC's `__defctor` for a defaulted-argument constructor

**Problem.** `__sinit` passes a function to `__construct_array` whose whole body is `li r4,0; b <ctor>`. A user
default constructor that calls the real constructor (`X() { ctor(0); }`, a member or a base-class spelling) always
saves `this` across a `bl` and reloads it: a constructor returns `this`, so MWCC never makes that call a tail call.

**Why it happens.** When an array's element class has no default constructor, only a constructor whose arguments are
all defaulted (`ResFile(void* p = NULL)`), MWCC generates `__defctor__<class>Fv`: a thunk that passes the default
and branches to the constructor, whose own return value is already `this`.

**How to work it.** Declare the element class with the defaulted constructor, declare the array of that class and
let the compiler generate the thunk; rename the map row to `__defctor__<mangled class>Fv` and the constructor's row
to its mangling (`__ct__<class>F<args>`), every caller of the constructor in the same change.

**Result.** Probe (Wii/1.3, the `sound/mhchar.cpp` command line): `nw4r::g3d::ResFile a[4];` with
`ResFile(void* = 0);` emits `__defctor__Q34nw4r3g3d7ResFileFv` = `li r4,0; b __ct__Q34nw4r3g3d7ResFileFPv`, retail's
0x800E3AE8 byte for byte; a user wrapper-class constructor is 0x34 bytes with the saved `this`.  Landed: `ResFile`
(`src/g3d/g3d_resfile.h`) carries the constructor, defined in `src/draw_shape.cpp` (0x80054FE8, the former
`res_file_ctor` (now `__ct__Q34nw4r3g3d7ResFileFPv`)), the mhchar banks are `nw4r::g3d::ResFile` arrays and the row `__defctor__Q34nw4r3g3d7ResFileFv`
went 0 -> 100 %; every other row in the 19 touched units kept its score.  The callers construct the handle
(`ResFile file;`, `res_file_assign(&file, ResFile(entry->data))`); sites with a named lookup word next to the
temporary needed that word to become a temporary too (idea 389).

**Example.**

```cpp
namespace nw4r { namespace g3d { struct ResFile { void* p; ResFile(void* d = 0); }; } }
nw4r::g3d::ResFile banks[4];   /* __construct_array(banks, __defctor__Q34nw4r3g3d7ResFileFv, 0, 4, 4) */
```
