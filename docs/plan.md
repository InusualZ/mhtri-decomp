# Matching rules and evidence

Choose the targets and Git checkout for the task. Use the [agent guide](../AGENTS.md) for setup and the [verification command](tools/spec/land.md) for a scoped change.

### 6.5 Type and naming discipline — matching and reconstruction

Fifteen rules. **All fifteen are checked** - rules 1-9 and 11-15 by `tools/units/stylelint.py`, rule 10 by
`tools/units/vtableaudit.py` at the land gate (its violation count is the `r10` column of `stylelint.py --budget`). There is no "landing-review rule" here: that phrase was
retired 2026-09-27, when `src/Network/fn_803D3CE8.cpp`'s hand-written `self->vtable = &NetworkSessionManagerVTable;` sat
through a landing review under it - a rule whose only enforcement is a habit is not a rule. They are **not style preferences**: a wrong or
unnamed type is what makes
the *next* function in the same unit cost twice as much, and pointer arithmetic hides exactly the layout that
rules 3 and 4 exist to record.

| # | rule | what it means concretely |
| --- | --- | --- |
| 1 | **A shared type lives in one header** | a type more than one unit uses is defined **once** (in its owner's header beside the owner's source under `src/`, or in a hub header such as `src/types.h`) and *included* where needed — never copied. The existing convention applies: a declaration moves into a shared header the *second* time a unit needs it, never the first |
| 2 | **An extern lives with the TU that owns the symbol** | a **declaration** of a function or variable belongs in the source or header of the translation unit that **defines** it, and consumers include that. Re-declaring someone else's symbol in your own file "to save an include" is forbidden, and the finding is not the `extern` keyword: a plain prototype (`void foo(void);`) is the same defect, which is how the foreign declarations were actually written. The rule is read in two file classes - a source file and an ordinary header `src/<module>/*.h` (an owner's own `src/<module>/<stem>.h` beside its source is clean, which `_owns` must recognise or every owner's header reports itself) - and in the band `src/unsplit/*.h` the reading inverts: a declaration there of a symbol a registered unit **owns** is the finding, because the band is a fallback, not the owner. A symbol **no registered unit owns** (the map resolves it to an unsplit address) belongs in a band header under `src/unsplit/`, never a local `extern`. **A leaf header** is the one other owner's-header spelling: `src/<module>/<symbol>.h`, named for a symbol it declares and declaring only symbols one registered unit defines (for an owner whose full header redefines shared types and cannot be included beside its consumer); it counts as that unit's header, and adding a symbol of another unit or an unowned one makes it foreign again - there is no per-file exemption |
| 3 | **A reconstructed class/struct states its size** | every reconstructed type carries `/* size: 0xNN */`, traced from the evidence (allocations, `memset`/`memcpy` lengths, the object's `.data`/`.rel` records, the runtime dump). An approximation is allowed **only** if it is marked as one |
| 4 | **Every field carries its offset** | `/* +0x1C */` on the field, in ascending order, so the layout is readable at a glance and a reviewer can check it against the disassembly |
| 5 | **Every field has a name from its context** | what is stored, compared against, passed on. The **only** exception is a padding or unused field — present in the original object but untouched by the functions we match — which gets `pad_0xNN` / `unused_0xNN` **and keeps its offset** |
| 6 | **Pointer arithmetic to reach a field is forbidden** | `*(u32*)((u8*)self + 0x1C) = v;` is not acceptable; declare the type and write `self->field = v;`. A raw byte offset is allowed only where no field is being named (`memset`, a byte-wise copy, a `sizeof`/offset computation) — and even there prefer `offsetof(Type, field)` |
| 7 | **Symbols have proper names** | a function that arrives as `fn_XXXXXXXX` gets a name for **what it does** plus the naming scheme of its neighbours; a variable or field that arrives as `unkNN` gets a name for **what it holds** and where it is used; a data label (`lbl_XXXXXXXX` / `loc_XXXXXXXX`) gets a name from what it holds and where it is used, and the map row is renamed in the same change. **No generated name survives, in any `.c`/`.cpp`/`.h` (owner, 2026-10-05)** — an identifier with a `fn_`/`lbl_`/`loc_`/`dtor_`/`zz_` + eight-hex stem **anywhere** in it (`fn_X`, `view_fn_X`, `fn_X__FPv`, `fn_800FD864_fx`), an **address-named** identifier (a DOL address inside the name: `Panel805482CC`, `s_80276B58`, `Helper_80147CE0`), a bare `unkNN`, and every **file or directory name** spelled the same way (`fn_805113B0.cpp`, `src/fn_8004CAD8/`), whoever owns the symbol: this unit's, another unit's or an unowned one. Comments, string literals and `#include` lines do not count (an include path is retired by renaming its file). It is a **ratchet with no exemptions**: the gate refuses a finding new to its file by identity (rule 7, file, token), counts only fall, and a rename is credited; **a unit newly registered under a generated stem or directory is refused outright** (a GUESS name is allowed and marked in the unit header; a `--unit-rename` from a generated stem is credited). There is no exemption and no deferral  **The unblock is to NAME the callee, not to excuse it (owner, 2026-09-27).** A lane that needs an unnamed neighbour - a call to another unit's `fn_XXXXXXXX` - is expected to complete the work: rename that symbol in the map (with the evidence, from the runtime dump or the code), sweep every reference site in `src/` in the same change, put the declaration where section 6.5 says it belongs, and re-measure the owner and its consumers (playbook row 60: a shared header's declaration set is a codegen input). Rule 7 asks for the **name**; it never asked for the body, so naming unblocks the caller without touching who owns the code. Doing this is the lane's job, not a raised hand |
| 8 | **`goto` is forbidden** | No `goto`, and no label used as a control-flow device. **A `case`/`default` label sits directly in its switch's body** (owner, 2026-11-03): `if (0) { case N: ... }`, a case label inside another case's nested block, and a case label inside a loop or an `if` (Duff's device) are a jump into the middle of a block, the same defect under another spelling; a block opened *after* the label (`case X: { ... }`) and a nested switch's own labels are clean. Where a shared tail or a dispatch layout looks like it needs one, the conformant shapes are a **helper function**, a `switch` whose cases share a `break`, or a `for (;;)` with `break`/`continue` - and if none of them reproduces the target's codegen, that is a **residual to record with both measurements**, not a licence to use `goto`. The rule exists because the shape is unreadable in isolation (the target of a jump can be a hundred lines away) and it defeats the point of a reconstruction that someone has to read |
| 9 | **A mangled symbol is called through its owner** | a map name that carries an argument list (`Name__FP...`) or a class/namespace qualifier (`Name__Q34nw4r...`) is a **mangling**, i.e. a compiler spelling of a class member or a namespaced function, and must never be written as the callable identifier. Declare the owner (the class or namespace) and call `obj->method(args)` / `ns::function(args)`. The same holds for a **declaration** of the mangled spelling, which is where the C++ front-end mangles it a second time (playbook row 50); an `fn_XXXXXXXX` stem is the map's own placeholder, not a mangling, and is rule 7's to name |
| 10 | **A vtable we own is compiler output** | **this is a C++ project, and a pointer field at `+0x00` that points at a table of function pointers means the original was a class with inheritance** - model it as a class with `virtual` methods, never as a struct with a vtable member the code assigns by hand, because MWCC then emits the table *and* the store. A table of code pointers inside the unit's own registered ranges is **emitted by MWCC** from such a class - never written out entry by entry, never declared `extern`, never declared through a `void**` member. **The assignment is the discriminator**: reading slots through someone else's table is legal (rule 10 Case 2 - a table *outside* our ranges belongs to another TU: reference its `lbl_` symbol, and a struct of typed function pointers is the way to call a slot without dragging a class into the TU, since declaring the class would make MWCC emit a table into our object - extra bytes), while *writing* a `+0x00` function-pointer-table pointer from this unit's source is the violation, whatever the table is called on the right (`lbl_XXXXXXXX` and `NetworkSessionManagerVTable` are the same defect). **A table we wrote is not evidence of inheritance** - inheritance comes from the object's structure: the slot addresses read out of the DOL, the constructor's store, and the constructor/destructor chain |
| 11 | **No `void *` parameter or return type** | a `void` `*` in a function declaration's parameter list or return type is a finding by default: erasing the real type hides what the call sites are actually passing, and a heterogeneous call site is evidence the *sites* disagree, not that the declaration is untyped - name the type, and fix the sites. The only exemption is a **per-declaration** marker comment, `/* untyped: <reason> */`, on the declaration or the line above it, whose reason says which genuinely-untyped case it is: a byte range (`memcpy`-shaped), an opaque handle passed through, or a caller-owned payload, and a marker on the line above must **stand alone** (a trailing marker on one declaration never exempts the next). A `void *` **local variable** is out of scope (the lint counts them so the owner can decide), and the lint reads **declarations**, never a `(void*)p` cast in a body. `grep -rn "untyped:" src include` is the complete, reviewable list of exemptions - a file can never exempt itself, exactly as rule 7's per-file keys were removed. The rule is banned outright, so the existing tree is grandfathered only by `land.py`'s `--diff` (an existing finding never blocks a landing, an added one refuses) and the debt is filed as one `untyped` backlog item per file |
| 12 | **Data a unit uses and nobody owns is the unit's to claim and match** | when a unit reads or writes an address (or symbol) that **no registered `splits.txt` range covers**, the local `extern` is the finding - the unit **claims that range in its own `splits.txt`**, in the section the bytes live in, and then **matches it as part of its own object**, the bytes reconstructed so they byte-match the target. A header comment that says "no registered owner" is the finding naming itself. **Claim the whole run, with evidence**: the address, the referrers (`tools/units/callers.py <addr>` - address-keyed, because the asm dump is stale), the size (the target object's symbol size, or the emitted run) and the section boundary. The playbook caveats bind: a **partial** `.sdata2`/`.sdata` claim does not link - claim the pool only when our object emits none (playbook 23/29); a unit claiming several runs of one section must own the bytes **between** them, or an `auto_*_data` unit lands inside its range and `dtk dol split` dies with a link-order cycle (playbook 53); and a `.data` claim can make dtk drop the target's `R_PPC_NONE` pool relocs, so measure before *and* after (playbook 23). **Declare-never-define stays right when the range is ALREADY the unit's own** (playbook 29): there, *defining* the constants rebuilds the pool and moves the whole section, which is why the old advice exists - this rule targets the unowned case, where nothing is claimed at all. **Never claim what is not yours**: data another **registered** unit owns means include that owner's header (rule 2), and bytes the target object does not carry at all are compiler-synthesised (playbook 58 - claimable only while your unit is its sole referencer). The **test** is `datagap.py --unit` showing no target-extra for the claimed range, the unit's `flipcheck` reporting the data section byte-identical, and `ninja build/RMHE08/ok` green with the DOL unchanged. **Existing debt is a register item**: every current `extern` of unclaimed data is a `range` item (the register already has that kind - a claim IS a range change), so the credit ratio rations it like everything else |
| 13 | **A method is a member** | a free function named `<Type>_<name>` whose **first parameter** is `<Type>*`, `const <Type>*` or `<Type>&` (the `self`), for a class or struct the project defines, is a **member function spelled the C way** (`NetworkSingleTcp_send(NetworkSingleTcp* self, const u8* data, s32 size)` is `NetworkSingleTcp::send`). The compiler then emits the **mangled** name (`send__16NetworkSingleTcpFPCUcl`), so the map row must carry that mangling (objdiff pairs by name), the type's declaration lists the method, and call sites use `obj->name(...)`. **The fix**: declare `name` in the class, define `Type::name`, rename the map row to the compiler's mangling in the same change with `python tools/symbols/symedit.py rename` (a rename is two edits), and sweep the call sites; `this` arrives in r3 exactly like the old `self`, so it is codegen-neutral for a non-virtual method - measure it (playbook 60). `python tools/units/methodize.py <Type>` prints the plan (declaration, definition, call sites, proposed mangled name, map row) and a `symedit.py rename-batch` input. The only exemption is a **per-declaration** marker comment, `/* free: <reason> */`, on the declaration or the line above it (it must stand alone, and a file can never exempt itself, exactly as rule 7's and rule 11's per-file keys were removed): retail **C linkage is evidenced** (an unmangled name the shared dump or a caller's relocation proves) or the type is a **plain C struct from an SDK API**. Scope: `.cpp` sources and the headers they include (a C file has no members), and the type must have a definition the tool can see; a member definition `Type::name` and an already-mangled name are not findings, an `inline` free function is. **The static form** (owner, 2026-09-29): a free function named `<Type>_<name>` for such a type with **no** `Type*`/`Type&` first parameter (`GameSpyInterfaceThread_getInstance(void)`, `PatInterface_isReady(void)`, `NetworkSessionStable_setNotifyValue(u32)`) is a **static member** (`Type::name`): declare `static R name(args);` in the class, define `R Type::name(args)`, call `Type::name(...)`, and rename the map row to the same mangling as a plain member (no `this`, no `C`: `getInstance__22GameSpyInterfaceThreadFv`); the same `/* free: <reason> */` marker exempts it. The one measured carve-out: `<Type>_ctor`/`_dtor`/`_construct`/`_destruct` whose first parameter points at a *different* type is a C-style helper that initialises that type (`VEC3_ctor(MHTRI_PAD_VEC3*)`, `MTX34_ctor(MHTRI_MTX34*)`), not a static member of `<Type>`. Existing findings are grandfathered only by `land.py`'s `--diff` (an added one refuses), and the debt is filed as one `method` backlog item per file |
| 14 | **A codegen pragma lives in the TU that needs it** | a codegen `#pragma` (`peephole`, `optimization_level`, `inline`, `scheduling`, `pool`, `fp_contract`, ... - the list is `stylelint`'s `CODEGEN_PRAGMAS`) applies to the rest of every translation unit that reaches it, so one in a shared header changes code the header's author does not own (measured 2026-09-27 both ways: a unit matched only through a leaked `#pragma peephole off`, another lost rows until the pragma was restated where it was wanted). State it in the `.c`/`.cpp` that measured the dependency; `#pragma once`, `pack` and the diagnostic pragmas are not codegen pragmas. The lint numbered this check "rule 10" from 2026-09-27 until 2026-10-05, when 10 went back to the vtable rule above |
| 15 | **A comment says what is true now** | comment text carries facts about the code, never the campaign's history. **Refused** (add-only by identity, like every rule): a **stale path** - a retired `include/`, `src/auto`, `auto/<hex>_`, `proposal/`, `.pi/` or `docs/splits/phase4` path, or a retired tool's name (the list is `lib.comments.STALE_MARKERS`; a path the tree has is live, `.pi/` never is): name the live path or drop the reference; and a **wrong function-comment address**. **The address prefix is an allowed leading form**: a function comment may open `/* 0xAAAAAAAA (0xSS): <what it does> */` - `/*`, one space, `0x` and the eight hex digits of the function's `symbols.txt` address, optionally a space and its size in parentheses (`0x` hex or decimal), then `:` (the legacy `-` and `.` separators are read the same way); a comment directly above a definition that opens so must name that function's row and that row's size, or it is a finding. **Advisory** (the `r15` column of `--budget`, never refused): narrative markers (`phase 4`, `round N`, `pilot`, `lane`, `wave`, `next pass`, `header inherited`), dates, matching percentages, and a function comment that restates its own symbol. **Evidence prose lives in the unit's file header**, short and to the point (the template below this table); a function comment is one or two present-tense lines; `configure.py` carries a one-line pointer to the unit header, never the evidence itself |

**The unit file header** is the home of a unit's evidence (rule 15): one block comment at the top of the file, one line per fact, in this order, keeping only the labels that have something to say - no history, no dates, no percentages, no per-function inventory:

```c
/* <module>/<file> - <what it is, one line>.
 * RANGE. .text 0x8XXXXXXX-0x8XXXXXXX (<n> functions)[; the data sections it owns].
 * FLAGS. <its cflags group or per-library flag, and the evidence: configure.py, playbook NNN>.
 * NAMES. <name> is a GUESS (<the context it is read from>).
 * RESIDUALS. <function>: <what still differs, one line each> | none.
 * SHAPES. <a load-bearing source shape a later edit must keep>.
 */
```

**Before reporting: the review defect classes.** The read-only review found these in every batch of the 2026-10-06 wave; a lane checks its own branch for each before its final message:

- **Owners are mapped by function address**: a callee's owner is the unit whose `splits.txt` range holds that function's address, never the unit a retired range started at (`symedit.py at <addr>`, `callers.py <addr>`).
- **A 100 % row can still call the wrong thing**: a wrong callee, mangling or linkage hides behind a matching row; read the relocation targets (`python tools/objdiff/relocdiff.py --by-owner`), not the percentage.
- **An empty stub body is unwritten, not partial**: it never counts toward "bodies written" or a partial score.
- **The unwritten list is complete**: up to 20 runs as address ranges, otherwise the count, the largest and `sweepcomments.py --unit <unit>`.
- **Every flipcheck blocker is in RESIDUALS**, one line each.
- **Every GUESS name is marked** on the unit header's NAMES line.
- **A dump name is checked by address**: a signature match on a short body, or a linker-folded duplicate, is not evidence.
- **"Unowned"/"unclaimed" is verified** against `splits.txt` before it is written (`symedit.py at <addr>`, `datagap.py --unit <unit>`).
- **A function comment is third person, present tense** ("Returns the slot").

**These rules are part of phase C, not a separate chore.** The residual sweep already revisits every unit that
is not byte-identical; the conformance work (rules 1-15) rides the same pass, unit by unit, in address order.

**The `goto` backlog from the first protocol round (2026-09-23).** Four functions reached 100 % with a `goto`
shape before rule 8 existed, all in `Pl/pl_act.cpp` now: `fn_80278144` and `fn_80278310` (`goto ret1; ret0: return
0;`), `fn_8027BC48` (`Pl_motion_input_ck`, `switch` + `goto`) and `fn_80271BD4`/`fn_80271E0C` (label dispatch). They
were the lint's first reported entries: each needs a conformant shape that keeps the score, or a recorded residual
with the measurement that shows what the conformant shapes score. The unit header records the residuals and
`docs/pl.md` (Rule 8 shapes) the shapes that were tried, with their measurements.

**Enforcement is a tool, not a promise.** `tools/units/stylelint.py` (roadmap 7.21) reports each rule with
`file:line`, per unit and as a backlog, and **`land.py verify` refuses a batch that adds a violation** — a rule
enforced by remembering is not a rule. The rules apply to new work immediately; existing units are brought into
conformance as they are touched. **Rules 1, 2 and 9 are checked, not deferred**: rule 1 compares every `src/`
type definition, rule 9 rejects a mangled spelling used as a callable identifier, and rule 2 resolves every
**declaration** (the `extern` keyword *or* a plain prototype, in a `src/` file *or* an ordinary
`src/<module>/*.h` header) through `config/RMHE08/symbols.txt` + `splits.txt` to the unit that owns the
symbol - and when the map
resolves the symbol but **no** registered unit owns it, the local `extern` is itself the finding: the
declaration belongs in a band header under `src/unsplit/`. Where the registered bands bracketing an unsplit
address name different modules (a `sound` unit sits inside the `ef` band) no `<module>.h` is sound, so the
finding names the band directory rather than guess a header; a symbol the map does not contain at all, and a
duplicate map row, stay counted gaps because the map cannot judge them. Rule 7 has **no exemption and no
deferral**: every generated or address-named identifier, bare `unkNN` and generated file or directory name in
every `.c`/`.cpp`/`.h` is a finding, whoever owns the symbol, and `land.py` refuses a unit newly registered under a generated name. The **only** grandfather is the gate's `--diff`: an existing finding never blocks a
landing, while an *added* one refuses - so committed work is not revoked, and the mounted debt cannot grow. **A move is credited, a copy is
not**: an identity new to a file (rule, token, detail) is credited only when another file of the same batch *stopped*
carrying it, one credit per removal, and it is printed as `moved rule R <token>: <old file> -> <new file>` (also the
`--json` `moved` key) - never silently dropped; a copy that leaves the original intact, a removal of a different
rule, or a name that grew across the batch is still refused. A
file with no bodies is held to the rule too, and a `rule 7 deferred` comment exempts nothing. **Rule 11 is
checked the same way**: a `void *` parameter or return type is a finding by default and the only exemption is
a per-declaration `/* untyped: <reason> */` marker whose reason names which genuinely-untyped case it is - a
byte range, an opaque handle passed through, or a caller-owned payload - so `grep -rn "untyped:" src include`
is the complete list, and a file can never exempt itself. **Rule 10 is checked the same way**: `tools/units/vtableaudit.py` reports every owned-but-unemitted code-pointer run and every source write of a `+0x00` function-pointer-table pointer, `python tools/units/vtableaudit.py --diff <ref>` is the comparison the gate uses, and the row refuses a batch whose rule-10 set grows - add-only, exactly like the lint, because the tree already carries some. **Rule 12 is checked the same way**: `tools/units/stylelint.py` reports every `extern` of a data symbol that no registered `splits.txt` range covers - the unit that reads or writes the bytes claims the range and matches it - and the gate's `--diff` grandfathers the sites the tree already carries while refusing an *added* one. **Rule 15 is checked the same way**: `tools/units/stylelint.py` reports every stale path in comment text and every function comment whose `0xADDR (0xSIZE)` prefix is not the function's `symbols.txt` row, and the gate's `--diff` refuses an *added* one of either while its advisory classes (narrative markers, dates, percentages, self-names) are counted in `--budget` and never compared. **Rule 12 cannot see data nobody declares, so the gate has a second row for the same end (owner, 2026-09-29: "no data should be left behind")**: `tools/units/datagap.py --census` classifies every data address a registered unit's *target object* relocates against as claimed by this unit, claimed by another unit, or an **orphan** (no `splits.txt` range covers it), and the row "no batch unit's target object references data no claim covers" refuses a batch that ADDS an orphan pair for one of its own units or that shrinks a previously claimed byte (a recut). Pre-existing pairs are snapshotted at `record-base` and only reported; `--allow-orphan <addr>` is a recorded command-line allowance. **The row is strict for a touched unit (owner, 2026-09-29, "Yes, refuse (strict)")**: a batch that touches a unit (a unit is **touched** only by a REAL change (owner, 2026-09-29: "Only real changes"): the batch registers it, recuts it (its merged claims differ from the base's in any section) or changes its compiled object `build/RMHE08/src/<unit>.o` against the base's - section bytes/flags, defined symbols, relocation slots, or an external relocation's target, compared by address (a rename sweep whose relocations resolve to the same addresses touches nothing; `datagap.py --row <units> --touched-by` prints each unit's verdict and why). A source edit that compiles to the same object is not a touch; a unit with no object falls back to registered/recut) also refuses every *sole-owned* orphan pair of that unit, pre-existing or new - data exactly one registered object references and `callers.py` shows no unsplit reader for - unless the pair is not claimable on its own, which the tool computes and prints as `deferred: <class>` (`pool-synth`: `.sdata`/`.sdata2` our object still fills beyond the claim; `ambiguous-owner`: the text-window order of the neighbouring claims does not bracket the unit; `span-blocked`: a second range separated from the unit's main one by another owner's data, the playbook 53 cycle; `isolated-run`: a `.sdata`/`.sdata2` run with foreign neighbours and no claim of the unit's own). A deferred pair is reported, never refused - and the add-only half uses the same classification (2026-09-29): a NEW pair whose class is deferred is reported deferred, not refused, so a widened claim that re-splits the unit's target object does not turn deferred pairs into additions; everything else is refused, and `dataclaim.py --unit <unit>` prints the exact `splits.txt` edit. Each unit that still has refusable pairs is one `data-claim` backlog item (weight = pair count, §6.6). The naming and typing debt
is worked slowly through §6.6's backlog: `stylelint.py`'s rule-7 findings are one `naming` item per file, its
rule-2 findings one `band-header` item per file and its rule-11 findings one `untyped` item per file, and
the credit ratio rations new claims against them. The audit of 2026-09-22 says how much there is to bring:

| measure | count | rule |
| --- | --- | --- |
| auto-generated symbol names used in `src/` | **376** | 7 |
| pointer-arithmetic field accesses | **237** | 6 |
| fields still named `unk*` | **320** | 5 |
| struct fields that already carry an offset annotation | 52 | 4 (partial) |
| struct/class size annotations | **0** | 3 |
| types defined in more than one unit's source | **20** names, **68** extra definitions | 1 |
| `extern` declarations not in the owner's file | **126** foreign sites over 27 owner units, plus **209** unsplit sites the address band places in 6 modules | 2 |
| mangled spellings used as a callable identifier | **598** sites (**446** calls, **152** declarations), **83** names | 9 |
| `void *` parameter/return types with no `untyped` marker (measured 2026-09-27, when rule 11 was added: **5326** findings over **313** files, plus **259** `void *` locals the rule does not fire on) | **5326** | 11 |
| `extern` declarations of **data** that no registered range claims (measured 2026-09-28, when rule 12 was added: **4891** findings over **230** files - **3890** in `src/` over 188 files, **1001** in `include/` over 42; every one of them already a rule-2 unsplit site, and the commented subset is `.pi/notes/rule12-instances.md`) | **4891** | 12 |

A batch that touches a unit closes its rows in that table for that unit. The lint's backlog number is the
campaign's second burn-down (§7.11 is the first, bytes).

## Recorded matching decisions

The dates and unit status below describe the original decisions. Check current artifacts before applying a unit-specific ruling.

| Date | Decision |
| --- | --- |
| 2026-09-27 | **Naming: no exemption.** No `fn_`/`lbl_`/`loc_`/`unkNN` may survive in `src/`, whoever owns the symbol; the `rule 7 deferred:` key, the `src/auto/` key, the bodyless-file key and the own/foreign `lbl_` split are all deleted. The one grandfathering is the gate's `--diff` (existing findings never block, an added one refuses). Existing debt is register items ("work on them slowly" is the ratio). A dump cannot name them (26,065 of 30,992 dump entries are placeholders), so a name comes from context. |
| 2026-09-27 | **Inventing a context-derived name is sanctioned**: nothing is unnameable; the honest part is the **mark** (in the owner unit's header, else the file that uses it most), not refusing to name. A rename propagates to every referrer in one batch. |
| 2026-09-27 | **Rule 11: `void *` is banned** in parameter and return types; the exemption is a per-DECLARATION `/* untyped: <reason> */` (byte range, opaque handle, caller-owned payload), never a per-file key; never a cast; locals out of scope. Heterogeneous call sites mean the *sites* are wrong: settle the type once and let the compiler enumerate mismatches. A map name is the linkage contract, but a helper's **type** is not constrained by the binary. |
| 2026-09-27 | **Rule 7 covers data; rule 2 covers unowned symbols** (a local `extern` of an unowned symbol belongs in an `include/unsplit/` band header; rule 12 later made an unowned *data* extern a claim instead). A lane that needs an unnamed neighbour renames it, sweeps every reference and re-measures - naming, not deferral. |
| 2026-09-27 | The `@etb_`/`@eti_` post-compile build step (`objextab.py`) was owner-approved; changing compiler flags, `mw_version` or tool tags still needs concrete evidence and an explicit call-out (rule 3). |
| 2026-09-28 | The `.init` TRK-image request was landed; the residual 164 B is closed as unclaimable (§8). Parked decisions still standing: `memcpy.c`/`memset.c` stay separate; `-func_align 4` waits for `Runtime.PPCEABI.H`'s next pass. |
| 2026-09-29 | **Rule 12 allowances require owner approval.** The verifier records `--allow-rule12 <token>` in the proposed commit message. The owner ruled once, for `DWCi_natProbeStatus` (`.sbss` 0x80795818, landed with `DWCi/DWCi_NatNeg`); its claim is scheduled in `.pi/data-requests.json` until the unregistered `fn_8050C770` band, which writes the word, becomes a unit. For `network_transport` the owner chose the real fix (peer classes + a `.data` claim) over an exemption. |
| 2026-09-29 | **"Touched" is a real change, not an edited file** (owner: "Only real changes"): the strict data-closure row demands a unit's sole-owned orphans only when the batch registers it, recuts it, or changes its compiled object (name-insensitive, relocations by address); a rename sweep does not touch. The add-only half defers NEW pairs by the same classes the strict half uses; `isolated-run` stays as landed. See the gate list. |
| 2026-09-30 | **Claim-exposed pairs are deferred, not refused** (owner: "defer them as a claim-exposed class"): claiming data exposes new orphan pairs through its own relocations, and refusing them forced claim after claim without end. A NEW pair only the batch's own newly claimed data references is reported `deferred (claim-exposed)` (gate log and `datagap.py --row`), earns no `--allow-orphan`, and becomes a `data-claim` backlog item per (unit, pair-run); every other new pair keeps refusing. Definition and tools: section 4 data-closure row (`datagap.claim_exposed_pairs`, `backlog.collect_dataclaim_items`). |
| 2026-10-01 | **Splits program, apply phase: orphan and rule-10 allowances are recorded, not waived.** A window landing that needs one carries a recorded `--allow-orphan <hex addr>` / `--allow-rule10` allowance (recorded in the proposed commit message); an allowance that matches nothing earns nothing. The 82 units that still FAIL `splitcheck --baseline` (`pool` 76, `data-order` 13) are recorded allowances, not open edges (`docs/splits-program.md`). |
| 2026-10-03 | **`mpMediator__15sNetworkLibrary` (`.sbss` 0x80794CC4) keeps its split**; the L4 lane decides from the bodies (it did: a static of the base class, no move), files the sound-side `getInstance` as an ownership request and records the residual in the unit header. |
| 2026-10-14 | **One `goto` exemption: `ARCConvertPathToEntrynum`** (owner: "Grant one exemption"). The SDK's goto shape matches it byte for byte; the best goto-free shapes measure 96.3 % and below, and the review found no other shape. Rule 8 exempts that one function in `src/ARC/arc.c` (at most two `goto`s, `stylelint_rules/r08_goto.py` `EXEMPT`); every other `goto` still fails the gate, and a new exemption needs its own ruling. |
| 2026-10-14 | **Two more `goto` exemptions: `DVDConvertPathToEntrynum` and `__DVDCheckDevice`** (owner: "Allow the DVD goto exemptions"). Each matches byte for byte only with the SDK's gotos (`goto next_hier`, the same code as the ARC exemption; two `goto error` to a shared `return FALSE`); the goto-free shapes measure 96.6 % and 96.1 %. Rule 8 exempts exactly those functions in `src/DVD/dvdfs.c` (one `goto`) and `src/DVD/dvddevice.c` (two), `stylelint_rules/r08_goto.py` `EXEMPT`; every other `goto` still fails the gate. |
| 2026-10-15 | **MSL_C library `goto` exemption** (owner: "MSL_C rule-8 goto exemption for the whole library, where MSL's own source uses goto"). MSL's own source uses `goto` (`__str2dec`, `__timesdec`, `__minus_dec`, `round_decimal`/`wround_decimal`, the `%g` and error paths of `__pformatter`/`__wpformatter`); the goto-free shapes measured 89-99 % where the goto shapes reach 100 % (ansi_fp) or close the gap. Rule 8 passes every `goto` in a file under `src/MSL_C/` (`stylelint_rules/r08_goto.py` `EXEMPT_DIRS`); other libraries, including `src/MSL/` (the math library), still fail the gate. |
| 2026-10-14 | **Rule-6 exemption: the BT_HDR payload idiom in BTE** (owner: "allow it"). Broadcom's `(u8*)(p_buf + 1) + p_buf->offset` (the payload after the header, at the buffer's own offset) is retail's shape; the field-access spellings cost one instruction in each user (`hcisu_h2_send_msg_now` 106/107, `hidh_conn_snd_data`). Rule 6 passes exactly that idiom - the same pointer on both sides, a `+ 1` header step, `->offset` - under `src/BTE/` (`stylelint_rules/r06_pointer_arith.py` `BT_HDR_RE`); every other cast-plus-offset still fails the gate. |
| 2026-10-14 | **Nothing outside the checkout is ever deleted, moved or overwritten** (owner: "Hard rule from now on"). A path outside the repo checkout (or a lane's slot) is listed and reported, never removed - even when it looks like scratch. Scratch resolves to a Windows-native folder inside the checkout, `<checkout>\.pi\tmp\<slug>\`, never `/c/Users/...`, `/tmp` or `$TEMP` from Python. Incident: a worker wrote to `/c/Users/...` from Windows Python, which resolved to `C:\c\Users\...`, then `rm -rf`'d `C:\c` unlisted (§12). |
| 2026-10-14 | **Ghidra is a hint, never the source of truth** (owner). Names, field names, struct layouts, types and symbols in the shared Ghidra project come from the owner's own reverse engineering; a lane uses them as leads and proves each fact from the retail bytes, the SDK or a measurement (`docs/memory-dump.md`). |
| 2026-10-26 | **Unclaimed data tables are claimed when it is most natural** (owner: "i dont care when the table are claimed, do them when its more appropriate"). A rule-12 `extern` of unowned data, or an orphan in the data census, does not hold a landing: it lands with `--allow-rule12 <token>` / `--allow-orphan <addr>` (recorded in the proposed commit message), and the table is claimed later by the unit that owns the range or by a seam re-cut. |
| 2026-10-27 | **No goto exemptions: every goto wall stays goto-free** (owner: "stay goto free for all goto walls, including new ones"). Diagnosis with the mwcc-debugger and scratch compiles (ideas 213-219): Wii/1.3 has no tail-merge or jump-threading pass, so retail's shared tails come from the source; forward jumps are written with `do { } while (0)` + break/continue, inline helpers and re-dispatch, and a backward jump to a point no loop starts at stays at its best goto-free score, recorded on the unit's RESIDUALS line. |
| 2026-10-27 | **A case label inside another block is allowed** (revoked 2026-11-03, below) (owner: "allow the case-label-in-block shape"). `if (0) { case N: ... }`, or a case label placed in another case's body, lets one case fall into the middle of another without goto (idea 241; first used in menu_plsearch `plsearch_page19_step`). goto itself stays forbidden. |
| 2026-11-03 | **A case label inside another block is forbidden; this revokes the 2026-10-27 allowance** (owner: "forbid the Duff-style `if (0) { case N: ... }` since that is also probably wrong. No developer would write code like that"). No `if (0) { case N: ... }`, and no case label inside another case's body, a loop or an `if` (Duff's device). A case that jumps forward into another case is written goto-free and case-label-free at its best score, with the residual recorded on RESIDUALS (idea 241, now ruled out). Existing sites are rewritten. |
| 2026-11-03 | **MSL_C keeps Metrowerks' own goto form where retail needs it** (owner: "ok", on the scanf.c survey). `__sformatter`'s base-sharing is written as upstream MSL writes it (`goto signed_int` / `goto unsigned_int`), as every public GC/Wii decomp does, instead of a case label inside a block. Under `src/MSL_C/` only, extending the 2026-10-15 MSL goto allowance (idea 143); the case-label ban applies there too. |
| 2026-11-03 | **The game libraries may build with `-inline off`** (owner: "`-inline off` is okay"). Evidence: nw4r's real inline `VEC3` members compile to retail's out-of-line weak copies (placed after their first caller, `operator=` byte-identical to `copyVec3` + `vec3_assign`) only under `-inline off`, out of 12 flag variants measured; Nintendo's prebuilt libraries (nw4r, homebutton) stay inlined. Applied per library in `configure.py` with the measured per-library cost, as CLAUDE.md rule 3 requires. |

### The parked list: units that cannot be flipped yet (owner's call, 2026-09-23)

A unit may only be flipped to `Object(Matching, ...)` when its `.text` is byte-identical to the target object's
(rule 4, enforced by the flip gate). These are the registered units that are *measured* but not there yet. They are
**parked, not abandoned**: annotate and move on, and come back when there is new information (a flag, a source
shape, the memory dump, a tool). Use the recorded measurements to decide whether new evidence warrants another attempt.

| unit | score | why it cannot flip yet | what would unblock it |
| --- | --- | --- | --- |
| `main/sys_mem.cpp` | own object clean | **the flip itself fails**: `linkorder.py` says `LINK OK` (sections, sizes, bytes, relocations all fine), so the divergence is elsewhere in the link | the `ninja diff` divergence, or a second opinion on what the flip changes |
| `RSO/runtime.c` | 99.71 % | `RSORelocate` keeps 12 colouring rows at the TU's real level (4) against 9 at level 3; no unit flag and none of the 28 `-opt` sub-options separate them, so the residual is source | a source shape for the web-order tie-break (rows 18-22), or evidence the TU's level is 3 |
| `Camellia/camellia.c` | 99.79 % | `setup256`'s last 9 rows are a genuine two-way ambiguity: `setup128` is exactly 100 % at level 3 and 99.498 % at level 4, `setup256` is 9 rows + retail's frame at level 4 against 211 rows at level 3 | a third source variant, or an `-opt` combination that separates the two functions |
| `Pl/pl_skill.cpp` | 99.76 % | 13 of 197 functions below 100; the unit-level flag that replaces the pragma is byte-identical (landed), so the flag is now the unit's and the residual is unchanged | per-function shapes for the 13 (row 34's switch-tail family) |
| `Pl/pl_act.cpp` | 97.87 % | `Pl_bari_ck` has retail's out-of-line first-arm body; `fn_8027C208`'s 16-byte frame is locals retail never touches and is not source-reachable | a shape for the out-of-line arm |
| `Runtime.PPCEABI.H/Gecko_ExceptionPPC.cp` | 93.68 % | the exception/rename work landed; what remains is the long tail | a round per function |

Current matching registrations are in `configure.py`. Use the [matching and verification instructions](../AGENTS.md#matching-and-verification) for a proposed flip and `remaining_functions.csv` for the remaining targets.

### The binary is the ground truth, and compilation is lossy (owner's principle, 2026-09-23)

This is a *matching* decompilation, so the binary is the only authority - and because compilation is a **lossy**
process, what survives in it is *evidence about the source*, not an accident. The method: **extract the maximum from
the binary first, then fill only the blanks it cannot answer.**

What the binary actually carries, and what each trace is evidence *for*:

| the trace | what it tells us |
| --- | --- |
| `__FILE__` strings in `.data` | the original **source file name** (`ef_line.cpp`, `ef_point.cpp`, ...) - hence the module and the language |
| mangled symbols | the **language** (C++ vs C) and the **signature** |
| `Panic` line numbers | the **source line** of each assert - which orders the source and shows how much is missing |
| assert message text and format strings | the **semantics**, in the original author's words |
| the `.sdata2`/`.data` pool order | the **order the literals appear** in the source |
| relocations | which **named symbol** each load refers to |
| jump tables | the **switch structure**, including the case count |
| `extab`/`extabindex`, `.ctors`/`.dtors` | the **exception and constructor structure**, hence the function shapes |
| section sizes and the map | the **unit's extent** and every symbol's size |

The corollary is a working rule: when a tool or a brief can carry one of these, it should. A worker that has to
*rediscover* that a unit is `ef_cube.cpp`, or that a symbol is C++, is doing work the binary already did for us - and
this session showed six workers independently rediscovering the same peephole lever, which is the same waste in a
different place.

### The leaked SDK source is forbidden (owner's rule, 2026-09-23)

The `oracle-mine` experiment indexed the leaked RVL SDK / `wii_development_package` archive and a public decomp
(`doldecomp/ogws`) to answer "does the original source for this symbol exist". **The owner has forbidden it**: no
corpus, no index, no fetcher, no query tool. The branch, the worktree, the fetcher and the index are deleted, and the
fetched trees were removed from `%TEMP%`.

Two things from that experiment are worth keeping as *facts about the terrain*, not as a licence:

* the archive's SDK half is **headers only** - so it offered signatures, types and layouts rather than bodies;
* `doldecomp/ogws` was **verified byte-identical to a public decompilation project**, not to Nintendo's source.

The existing oracles are unchanged and remain the sanctioned ones: the **shared Ghidra runtime memory dump**
(`docs/memory-dump.md` - names, signatures, struct layouts, data contents, explicitly *not* codegen evidence), the
**symbol map**, and the **original DOL itself**. If a future session wants a *public decompilation* as an oracle, that
is a **separate decision for the owner** - it is not covered by this experiment's removal, and it must be asked for
explicitly rather than assumed.

### The language comes from the symbol, not from our convenience (owner's rule, 2026-09-23)

A unit is **C++** when either of these says so:

* its **symbol is mangled** - `Panic__Q24nw4r2dbFPCciPCce` is C++, and so is anything whose map name carries a
  `__Q`/`Q24`/`__F`-style mangling instead of a plain C identifier;
* its **panic/log string names a `.cpp`** - the `__FILE__` assert strings are original source names, and five of the
  ones we have found end in `.cpp` (`ef_line.cpp`, `ef_point.cpp`, `ef_cube.cpp`, `ef_cylinder.cpp`, `ef_disc.cpp`), so
  a unit whose pool holds one is a C++ translation unit even when its `.text` reads like C.

That decides three things, and none of them is stylistic:

* **the file extension** - `.cpp`, not `.c`;
* **`-lang`** - the front-end changes, and the residual it leaves is *not* source-reachable: the `800CCFB0` round
  closed at 99.96 % with its last two rows attributed to "C-vs-C++ front-end", and `Panic`'s variadic `crclr
  4*cr1+eq` is emitted *only* for a C++ callee;
* **the name objdiff pairs by** - a C++ definition is mangled unless it is `extern "C"`, which is row 42 seen from the
  other side.

**No retro-fit under register-once.** The worker that registers a unit reads its `__FILE__` string *first*, so the
extension (`-lang`) is right from the unit's first build; the old flow let attribution pick an extension without
that evidence and parked the fix in a later promotion pass, which retired with the `auto/` bucket. A unit already
registered with the wrong extension is a defect to fix in place - rename, extension and `-lang` in one change, one
re-split.

### Register once, at the final home (owner, 2026-09-24)

The `src/auto/` bucket is **retired**. A translation unit is registered **once**, at its final
`src/<module>/<name>.<ext>` home, by the worker that works it. The old two-step (`attribute` -> `src/auto/<addr>_fn_<addr>`
stub -> later promotion to a real name and location) touched every unit twice and is gone, as is the tiler that proposed units.

* **The worker names the unit from the evidence it has.** In order: the `__FILE__` string in the pool (the
  original source name, hence the module and the language), then a real name from the shared dump
  (`docs/memory-dump.md`), then what the code does plus the naming scheme of its neighbours. **The map's
  `fn_XXXXXXXX` stem is not an outcome** (owner, 2026-09-26): when the evidence is thin, derive a name from the
  context and **mark the guess** in the unit header so a later pass can refine it - a generated `fn_`/`lbl_`/
  `unk` name left in `src/` is a defect, and a `rule 7 deferred` comment exempts nothing - the lint honours
  no key (the escape's files are pure comment text now), and the land gate's lint row refuses a batch that *adds*
  a generated name in `src/`; the old row that refused a grown escape or a unit at a generated file name was
  deleted 2026-10-05). **Inventing a module is
  forbidden** - a module comes from the `__FILE__` string, the dump or the subsystem, never from a guess.
* **Registration before measurement is the constraint.** A worker cannot score a unit that is not in the build
  graph, so it makes the registration - `splits.txt` range, `configure.py` entry, source file - **inside its own
  worktree** and measures there. The orchestrator applies that registration on `main` (the landing,
  `docs/pipeline.md` §4), so the shared files keep one writer.
* **One re-split per batch.** Registration and a rename both dirty the split, so registrations ride a batch the
  way renames do - **one re-split per batch**, the same cost the old attribution batch paid; the ledger and the
  brief pool follow the unit to its real path.
* **The object must stay byte-identical** across a move or rename - a name and a path change no instructions, so
  any byte difference is a bug in the move, not a matching change. Verify it, do not assume it.
* **There is no `src/auto/` left to migrate.** Measured 2026-09-28: the directory does not exist in the tree
  (the 36-unit promotion landed), so §1 clause (1)'s "no `auto/*` placeholder unit remains" is already
  satisfied and no bullet here has to schedule a move. A unit that still drifts under a placeholder path is a
  defect to fix **in place** - rename, extension and `-lang` in one change, one re-split - never a second
  registration.
The [historical campaign plan](https://github.com/InusualZ/mhtri-decomp/blob/e6fff3fa81c2dc0abe8ddc16ac5a507279b786b9/docs/plan.md) records the former assignments, schedules and operational grants.
