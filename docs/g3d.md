# The g3d units

The `src/g3d/` units (the nw4r g3d library band). Each unit's evidence is its file header; this page holds the
measurements behind the lib's flags, which `configure.py` points at.

## Flags

`cflags_g3d` is `cflags_base` without `-O4,p` and `-inline auto`, plus `-O3`, `-inline noauto` and
`-Cpp_exceptions on`.

* **Compiler: Wii/1.3.** A `mt.py matrix` over 7 units (g3d_calcvtx, g3d_resanmchr, g3d_resanm, g3d_resanmamblight,
  g3d_resanmcamera, g3d_resmat, g3d_cpu) against GC/3.0a3, 3.0a5, 3.0a5.2, Wii/1.0 and Wii/1.3, with and without
  `-fp_contract off`: Wii/1.3 is best or tied on every unit (g3d_resmat 92.91 vs 91.16 on GC/3.0a5.2), unlike the
  nw4r math/ut/db stubs, which match under GC/3.0a5.2.

* **`-O3`** (playbook 27). `g3d/g3d_anmscn.cpp`'s `fn_800680A8__FPv` (0x24 B, 9 instructions) loads the field at
  +0xC before the epilogue's LR reload. Under `-O4,p` the same nine instructions come in the other order
  (`lwz r0, 0x14(r1)` before `lwz r3, 0xc(r3)`); under `-O3` the object is byte-identical. Every `-O3` variant
  tried (`-inline auto`, `-inline noauto`, `-opt nopeephole`) keeps the retail order, so the level is the lever.
* **`-inline noauto`**. Measured with a scratch compile of the whole lib (report metric plus a raw per-section byte
  compare): two units reconstructed under `-inline noauto` reproduce their scores under it (83.20733 / 94.86212)
  and drop under `-inline auto` (70.17290 / 93.59429), while `fn_800680A8__FPv`'s object (then a 0x24-byte unit of its
  own, now part of `g3d/g3d_anmscn.cpp`) is identical under both. Under `-inline noauto` the `*_ac.h` inline constructors are called out of line (`fn_800900A4`,
  `res_name_copy_ctor`, ...), so the units declare and call those copies by their map stems.
* **`-Cpp_exceptions on`**. The retail objects carry `extab`/`extabindex`; `fn_800680A8__FPv`'s are extab 0x8 +
  extabindex 0xC, unwind-only records (a 4-byte flag word and a zero terminator, no PC ranges, no actions), and
  the flag alone reproduces them - the same finding as `cflags_pl` and `Gecko_ExceptionPPC.cp`.

## Headers

* **Accessor views.** g3d's own headers (`g3d/g3d_scnobj.h`, `g3d/g3d_resmat.h`, ...) redefine types that some
  consumers outside g3d already define (eft002's `ResTexSrt`, the C `G3dObj` record stage includes), so a
  consumer cannot always include a g3d class with its base. `g3d/g3d_scnroot.h` therefore defines `ScnRoot` in
  full (base `ScnGroup`, virtuals, fields, `CameraData`) only when `g3d/g3d_scnobj.h` was included first, which
  the owner does; any other consumer gets a view that declares only the non-virtual accessors (`GetCamera`,
  `SetCurrentCamera`, `GetFog`). A non-virtual member mangles the same in both views, so the call sites link to the
  owner's definitions. Use the view only for non-virtual members that need no layout; a consumer that needs a
  field or a virtual has to include the full chain.
* **Out-of-line copies.** Retail calls the implicit handle copy constructors out of line (playbook idea 107);
  the units call them as C-linkage helpers (`res_mat_copy_ctor`, `res_tex_obj_copy_ctor`, ...) on `ResHandle`
  locals, and a returned handle word becomes a class temporary so its address can be taken.
