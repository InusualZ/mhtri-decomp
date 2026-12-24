# Monster Hunter Tri project instructions

The project reconstructs the Wii USA release, `RMHE08`. Success means that the linked DOL matches the original byte for byte, including relocations and section layout. Choose the scope, branch and checkout to suit the task. Consult the [setup and build instructions](README.md) and the [tool inventory](docs/tools.md).

## Project rules

- Treat `orig/RMHE08/` as read-only, including when it is a link. The original `sys/main.dol` has SHA-1 `bf4850739478caaedfe675949eb7c28595a7fde9`. Preserve the pinned hash, original inputs and build-output ignores. Never run a repository-wide clean.
- Keep scratch under the checkout's `.pi/tmp/`. Use native paths. Preserve other people's changes and files outside the checkout.
- Leave changes for review unless the owner authorizes a commit. The former campaign's standing grant applied to that campaign. Never push or rewrite history. The project remote is `InusualZ/mhtri-decomp`.
- Change compiler settings only with concrete code-generation evidence. Apply proven flags at the library level and record the instruction or size evidence in the unit header. Preserve pinned tool versions.
- Work from the retail binary and permitted references. The shared Ghidra project and memory dump provide read-only leads. Verify names, signatures and layout against the binary, legitimate SDK evidence or measurement. The owner forbids leaked SDK source. See the [analysis notes](docs/memory-dump.md) and the [owner rulings](#rules).
- Inspect narrowly scoped rows in the symbol map. Use `python tools/symbols/symedit.py rename OLD NEW --dry-run` before applying a rename. Update the definition and its references together and check ownership and dependents.
- Follow the fifteen [type, ownership and naming rules](#type-ownership-and-naming-rules). Put evidence in the unit header under RANGE, FLAGS, NAMES, RESIDUALS and SHAPES as applicable. Keep function comments brief and descriptive. Use UTF-8 and LF.

## Type, ownership and naming rules

A summary of [docs/rules.md](docs/rules.md), which holds the full text, examples, exemptions and the unit file header template. `tools/units/stylelint.py` checks rules 1-9 and 11-15 and `tools/units/vtableaudit.py` checks rule 10; an existing finding never blocks, an added one does.

1. A type more than one unit uses is defined once, in its owner's header or a hub header such as `src/types.h`, and included, never copied.
2. A function or variable is declared in the header of the unit that defines it; a symbol no registered unit owns is declared in a `src/unsplit/` band header, never in a local `extern` or prototype.
3. Every reconstructed class or struct states its size, `/* size: 0xNN */`, traced from evidence; an approximation is marked as one.
4. Every field carries its offset, `/* +0x1C */`, in ascending order.
5. Every field has a name from its context; only padding or untouched fields are `pad_0xNN`/`unused_0xNN`, and they keep their offsets.
6. No pointer arithmetic to reach a field: declare the type and write `self->field`; a raw offset is only for byte ranges and `offsetof`.
7. Symbols get real names: no generated name (`fn_`, `lbl_`, `loc_`, `dtor_`, `zz_` plus an address, an address-named identifier, `unkNN`, or such a file or directory name) survives in `src/`. Name an unnamed callee, rename its map row and every reference in one change.
8. No `goto` and no case label outside its switch's own body; use a helper, a shared `break` or a `for (;;)` with `break`/`continue`, and record a residual if none matches.
9. A mangled map name (`Name__FP...`, `Name__Q3...`) is never written as an identifier; declare the class or namespace and call through it.
10. A vtable inside our own ranges is compiler output: model the class with `virtual` methods and never store a function-table pointer at `+0x00` by hand.
11. No `void *` parameter or return type, except a declaration marked `/* untyped: <reason> */` for a byte range, an opaque handle or a caller-owned payload.
12. Data a unit uses that no registered range covers is claimed in `splits.txt` by that unit and matched in its object; data another unit owns comes through that owner's header.
13. A free function `<Type>_<name>` taking `<Type>*` or `<Type>&` first is a member (`Type::name`, or a static member without the `self`), with its map row renamed to the compiler's mangling; `/* free: <reason> */` marks evidenced C linkage.
14. A code-generation `#pragma` lives in the `.c`/`.cpp` that measured the need, never in a shared header.
15. A comment states what is true now: no stale paths or retired tool names, a function comment's leading `0xADDR (0xSIZE):` matches its map row, and evidence prose lives in the unit's file header.

## Matching and verification

Start with the requested targets or `remaining_functions.csv`. Check the current split ownership and report. Record the pre-change evidence and diagnose the first divergence. The [matching playbook](docs/matching/index.md) indexes known shapes and their demonstrations.

| Task | Project guide |
| --- | --- |
| Match a unit and use the compiler probes | [MWCC unit matching](.agents/skills/mwcc-unit-matching/SKILL.md) |
| Compare a compiled symbol with its target | [Object verification](.agents/skills/objdiff-verify/SKILL.md) |
| Edit symbol names | [Symbol map editing](.agents/skills/symbol-map-editing/SKILL.md) |
| Determine translation-unit boundaries | [Boundary discovery](.agents/skills/tu-boundary-discovery/SKILL.md) |
| Reconstruct a symbol | [Symbol reconstruction](.agents/skills/decompile-symbol/SKILL.md) |

Compile the affected units. Compare each candidate under `build/RMHE08/src/` with its original split object under `build/RMHE08/obj/`. Use fresh per-symbol scores and inspect bytes, relocations and layout. Keep a measured partial improvement when it regresses no other symbol and document the residual in the unit header.

Run `python tools/units/flipcheck.py --help` for the whole-unit checks before setting `Object(Matching, ...)`. For a linked change, check build failures and confirm a freshly built DOL passes `ninja build/RMHE08/ok`. Report any verification that could not run. Review changed paths, run `python tools/units/stylelint.py --diff <base>` for source and header edits, and run `python tools/selftest.py --changed <base>` for tool edits.

## Rules

Standing decisions. Do not relax.

**Evidence**
- The binary is the only authority; read what it carries (`__FILE__` strings, manglings, `Panic` lines, pool order, jump tables, unwind and constructor tables) before filling a blank. The [matching skill](.agents/skills/mwcc-unit-matching/SKILL.md#read-the-binary-first) lists what each trace tells.
- No leaked SDK source, and no index, corpus or fetcher built from it. Using a public decompilation as an oracle needs the owner's explicit decision.
- The language comes from the symbol: a mangled name or a `.cpp` `__FILE__` string makes the unit C++, which fixes its extension and `-lang`.
- A unit is registered once, at its final `src/<module>/<name>.<ext>` home, named from its `__FILE__` string, then the shared dump, then what the code does; a module is never invented. A move or rename keeps the object byte-identical.

**Source shape**
- No `goto` walls. Retail's shared tails come from the source (Wii/1.3 has no tail-merge pass): write forward jumps with `do { } while (0)` plus `break`/`continue`, inline helpers or re-dispatch; a jump the goto-free shapes cannot reach stays at its best score, recorded on RESIDUALS.
- The only function-level `goto` exemptions are `ARCConvertPathToEntrynum` (`src/ARC/arc.c`, two), `DVDConvertPathToEntrynum` (`src/DVD/dvdfs.c`, one), `__DVDCheckDevice` (`src/DVD/dvddevice.c`, two), `DWCi_Np_CPUCopyFast` (`src/DWCi/dwc_nonport.c`, ten), `DrawFatalText` (`src/OS/OSFatal.c`, two), `SCParseConfBuffer` and `SCFlushStep` (`src/SC/SCSystemConfig.c`, two each), `THPVideoDecode` (`src/THP/THPDec.c`, eleven), `usbIsoPacketTotal` (`src/USB/usb.cpp`, one) and `VFcodeSjisToUtf16` (`src/VF/vf.cpp`, one), the SDK's own shapes (`stylelint_rules/r08_goto.py` `EXEMPT`).
- `src/MSL_C/` keeps Metrowerks' own `goto` form where MSL's source uses it, `__sformatter`'s `goto signed_int`/`unsigned_int` included (`EXEMPT_DIRS`); `src/MSL/` does not.
- No case label inside another block (`if (0) { case N: }`, another case's body, a loop or an `if`). Write the case goto-free and record the residual.
- Rule 6 allows exactly Broadcom's `BT_HDR` payload idiom `(u8*)(p_buf + 1) + p_buf->offset` under `src/BTE/` (`r06_pointer_arith.py` `BT_HDR_RE`).
- No macro that renames a declaration, no function-pointer cast, no `volatile` trick and no code no developer would write; fix the owner header instead.

**Naming and types**
- Rule 7 is a ratchet with no exemptions. No generated name (`fn_`, `lbl_`, `loc_`, `unkNN`, an address-named identifier, file or directory) survives in `src/`, whoever owns the symbol, and a new unit with a generated stem is refused. Existing findings never block; an added one does.
- A context-derived name is sanctioned. Mark a guess in the owner unit's header and rename every referrer in one change.
- Rule 11 bans `void *` in parameter and return types; the exemption is a per-declaration `/* untyped: <reason> */`, never a per-file key or a cast. Settle a helper's type once and fix the call sites.
- Rule 7 covers data; an unowned symbol's `extern` belongs in a `src/unsplit/` band header, and an unowned data `extern` is a rule-12 claim.
- Headers live beside their sources (`src/types.h`, `src/mh3_pad/`, `src/nw4r/`, `src/unsplit/<module>.h`); a leaf header folds into its owner's header, measured per fold.

**Data, splits and flips**
- Unclaimed data tables are claimed when it is most natural. A rule-12 `extern` or a census orphan lands with a recorded `--allow-rule12`/`--allow-orphan` and is claimed later by the owner unit or a seam re-cut.
- "touched" means a real change (registered, recut or a changed compiled object), not an edited file. A new orphan pair only the batch's own newly claimed data exposes is deferred, not refused.
- A pure `splits.txt` seam move is not a regression when every paired function scores at least what it did and the moved functions stay between the two units.
- Land a recut that is green except for a finding later work resolves; its units stay `NonMatching` and flip when that work lands.
- Proven flips may land as one batch, each `flipcheck.py` READY and hash-checked one unit at a time. A flipcheck false positive is fixed in the tool; an override proven by a byte-identical trial link is the fallback.
- `splits.txt` is the queue; the tiler and its proposal tools are retired (`docs/tools/retired.md`). `mpMediator__15sNetworkLibrary` keeps its split.

**Build and tools**
- The `@etb_`/`@eti_` post-compile step (`objextab.py`) is approved; flags, `mw_version` and tool tags still need code-generation evidence.
- The game libraries may build with `-inline off`, applied per library with its measured cost; Nintendo's prebuilt libraries (nw4r, homebutton) stay inlined.
- `memcpy.c`/`memset.c` stay separate; `-func_align 4` waits for `Runtime.PPCEABI.H`'s next pass; the `.init` TRK residual of 164 B is unclaimable.
- Residuals the normal pass could not close (colouring regsim cannot plan, a goto-free wall, a flip blocked by a few bytes) go to the Fable model.
- Ghidra names, layouts and types are leads from the owner's own reverse engineering, never the source of truth.
- A rule change ships with its tool row (`stylelint`, `vtableaudit`) in the same change.

The campaign's process rulings (slots, lanes, backlog ratio, briefs, outboxes, the integrator, waves and pairs, and the standing commit grant) retired with the campaign; they are in the historical runbook linked from [docs/pipeline.md](docs/pipeline.md).

## Commits

Use an imperative subject in the form `<category>: <message>`, with at most 120 characters in the message. Categories follow the affected area, such as `game/<module>`, `tools/<area>`, `config/<what>`, `docs/<topic>`, `agents/policy` and `repo/<area>`. An optional body lists structural changes and measurements. Keep generated churn separate and commit only the reviewed scope. Check subjects with `python tools/git/commitlint.py --message "<subject>"`.
