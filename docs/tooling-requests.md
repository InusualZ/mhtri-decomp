# Tooling requests

Keep the recorded evidence and status for each issue. Add or update entries directly when a tool blocks a matching task. Historical vote counts describe the former campaign.


Status is `open` (not built), `done` (built), or `parked` (decided against). Set it with `python tools/units/tooling.py --set-status <key> <status>` or edit the **Status.** line directly; the key is the `tooling-key` comment above it.

_749 sources (316 outboxes, 433 notes), 31 requests, 204 votes._

| # | request | votes | cost | status |
| --- | --- | --- | --- | --- |
| 1 | Ship the worktree's scratch compile-and-score measurer (`build/tmp/*.py`, `build/scratch/`) as a supported tool, instead of an uncommitted script every worker rewrites. | 69 | ~29 min | done |
| 2 | Seed a fresh worktree with `orig/RMHE08/**` and `build/compilers`, so a split runs without hand-copying them from MAIN. | 35 | - | done |
| 3 | Make `recompile.py --measure` work for a proposal unit: MAIN has no ninja rule or target object for it, so every measurement needs `--main <worktree>`. | 31 | - | done |
| 4 | `recompile.py` should put the worktree's `-i` includes before MAIN's, so a worktree header edit is not shadowed by MAIN's copy. | 10 | - | done |
| 5 | Teach `m2c` (or filter) the Wii paired-single `psq_l`/`psq_st` saves: it renders them as `xxsel`/`vmrghb` garbage, so the first shape is unusable. | 10 | - | done |
| 6 | Teach objdiff (or the report) to pair symbols with a >50 % size gap: it declines them, so they read as 0 % and hide real unpaired code. | 9 | - | done |
| 7 | Do not junction `build/compilers` (or another build input) into MAIN: ninja can write or re-download through the junction. | 7 | - | done |
| 8 | Score a unit's symbols in one `objdiff report generate` call instead of N per-symbol measurements (one report gives all of them, ~40 s). | 6 | ~29 min | done |
| 9 | **`tools/units/recompile.py --measure` reads the *target* object out of MAIN's `build/`** ... | 2 | - | open |
| 10 | **A patch-one-function sweep wrapper was filed as missing and IS NOT - corrected after a reviewer proved it.** `tools/flags/shapesearch.py -u <unit> -f ... | 2 | - | open |
| 11 | `configure.py` on a worktree without `orig/` emits a stub `build.ninja`; warn or fail loudly instead of building a tree that cannot split. | 2 | - | done |
| 12 | `tools/mwcc-debugger/` is the one tool in this repository that can answer "which optimizer pass did that?" instead of guessing, and its value grows every time ... | 2 | - | open |
| 13 | datagap.py / flipcheck.py do not know about the linker's own .init rows: a claim ending at the next symbol's start absorbs the linker's *fill* (8 B of the 768 ... | 1 | ~40 min | open |
| 14 | A 'callers of' query. tools/units/callees.py answers 'callees of' only; I built a 30-line whole-DOL caller index over build/RMHE08/asm (parse '# 0xADDR..' + ... | 1 | ~7 s | open |
| 15 | build/RMHE08/asm is stale relative to symbols.txt: a renamed callee still prints its OLD label, so grep-ing the asm for a new name silently returns nothing ... | 1 | - | open |
| 16 | flipcheck.py reports READY for a unit whose flip cannot link: it checks the claim against our own object and the target object's bytes, but never asks whether ... | 1 | - | open |
| 17 | GAP - no tool reads a vtable out of the DOL and lists its slots with their owners. vtableaudit answers only owned-but-unemitted, so the 114-slot census and ... | 1 | - | open |
| 18 | MEASUREMENT: `tools/objdiff/symdiff.py -u <unit> <symbol>` is the fast loop (per-row before/after without regenerating the whole report), but the unit-level ... | 1 | - | open |
| 19 | MERGE LANE (second main move) - the cheap discriminator that answers 'is this landing mine to merge or main's own content?' is the include closure, not the ... | 1 | - | open |
| 20 | MERGE LANE - main advanced DURING the merge, and the first commit message mis-attributes it (correction here, because a merge commit cannot be amended). At ... | 1 | - | open |
| 21 | RENAMES: 38 rows renamed through tools/symbols/symedit.py with the referrer sweep done by a script over src/ + include/. The sweep must NOT be a blind token ... | 1 | - | open |
| 22 | STYLELINT: `--diff` compares per-(rule,file) FINDING COUNTS, so a lane that writes bodies pays for every `fn_` identifier it defines or calls (each definition ... | 1 | - | open |
| 23 | The same reader settles 'is this range a TU's or the linker's?' - a first-class rule-12 question - in one command: mwlink_debugger.py trace <unit that ... | 1 | - | open |
| 24 | the schema row itself invited the second defect: the brief renders CONFIG_REQUEST_SCHEMA, and there is no kind for 'another unit's unrenamed symbol blocks ... | 1 | - | open |
| 25 | There is no supported way for a lane to patch a build input the way this fix needs (a post-compile symbol rename/globalise on the MWCC object), so the ... | 1 | - | open |
| 26 | this outbox uses `filed`/`what`/`blocks`, which NO tool reads: tools/units/backlog.py builds the register from `config_requests` (kind `range` needs ... | 1 | - | open |
| 27 | TOOL BUG - tools/objdiff/unitscore.py crashes on a unit the report gives no `matched_code` (`summary_line`: TypeError: unsupported operand type(s) for * ... | 1 | - | open |
| 28 | TOOL BUG - vtableaudit --diff has no rename mapping, so a unit rename reads as an ADDED rule-10 violation: key `run:<unit>:<section>:<address>` ... | 1 | - | open |
| 29 | TOOL HALF - a request whose kind is not a schema kind is triaged as a file that does not exist. This outbox used to carry a `kind: naming` entry ... | 1 | - | open |
| 30 | TOOL HALF - this outbox's own two requests were registered CONTENT-FREE, and one swallowed another lane's finding. tools/units/backlog.py `_add_request`'s ... | 1 | - | open |
| 31 | tools/units/recompile.py refuses `.c`/`.cpp` mismatches for this unit, so every measurement here is `ninja build/RMHE08/src/quest/quest_entry.o` + ... | 1 | - | open |

---

## 1. Ship the worktree's scratch compile-and-score measurer (`build/tmp/*.py`, `build/scratch/`) as a supported tool, instead of an uncommitted script every worker rewrites.

<!-- tooling-key: scratch-measurer -->
**Votes.** 69  |  **Cost.** ~29 min (58 measurements)

**Status.** done

**Evidence.**

* `800408a8-fn-800408a8-1276` - `python build/tmp/mp.py compile/report/diff` (worktree harness): compiles `src/mh3_pad.cpp` with MAIN's real `cflags_main` command line and scores every symbol against `build/RMHE08/obj/mh3_pad.o` with
* `80047398-fn-80047398-1d13` - ags_main`, `Wii/1.3`), and **26 of its 117 symbols are reconstructed at or above the 80 % bar** (12 byte-identical). / measure / value / / --- / --- / / `.text` range / `0x80047398..0x8004C9A0` (22024 B, 117 functions) - one maximal unclaimed run, seam unproven / / symbols defined / 34
* `8004c9a0-fn-8004c9a0-3509` - ed and committed** at `src/equip_record_wear.cpp` (`NonMatching`, lib `main`, `cflags_main`, `Wii/1.3`) and the single symbol measures **97.88 %**. / measure / value / / --- / --- / / `.text` range / `0x8004C9A0..0x8004CAD8` (312 B, 1 function) / / symbols / 1 (1 >= 80 %, 1 written) / / matc
* `80054c64-fn-80054c64-12e9` - `python build/tmp/mp.py draw_shape` (untracked, in the worktree): `tools/units/recompile.compile_unit` compiles `src/draw_shape.cpp` with the unit's **real** `cflags_main` command line (read from the worktree's
* `80056f24-fn-80056f24-7e93` - metric. `build/tmp/measure_all.py` is the scratch driver (untracked).
* `8005abd8-disp-beta-tex-fp3vecp4vec2-96b3` - `build/tmp/all.py` (worktree scratch, gitignored): `recompile.compile_unit` with the command line of the registered sibling `g3d/g3d_anmscn.cpp` (cflags_g3d == cflags_main token-for-token; `-O3 -inline noauto
* `80073398-fn-80073398-c8a2` - `python build/tmp/scoreall.py` (this worktree) compiles the unit with the real command line and prints the official report metric per symbol. `python tools/units/recompile.py auto/80073398_fn_80073398 --measure
* `8008a28c-fn-8008a28c-3898` - Scratch measurers (in the worktree, not committed): `build/tmp/measure_resanm.py`, `build/tmp/diff_resanm.py`. They wrap `recompile.py`'s own `retarget`/`compile_unit`/`measure`
* `800908fc-fn-800908fc-ab7b` - `tools/units/recompile.py`, plus a 24-symbol batch driver (`build/tmp/measure_all.py`, scratch).
* `800997e0-fn-800997e0-bf3c` - from `build/` (the scratch measurer lives under the gitignored `build/scratch/`).
* `800a56b0-fn-800a56b0-ba01` - `build/tmp/probe/cc.py` — compile one scratch file with this unit's real command line (from MAIN's ninja, run with this worktree's include path), used for p1..p7: MWCC's `new[]` shape (no EH region),
* `800a99b4-fn-800a99b4-8785` - The worktree has an empty `orig/`, so `python configure.py` there writes only the top-level rules and `ninja -t commands build/RMHE08/src/ef/ef_emitterform.o` still says "unknown target" (it needs the DOL to generate the per-unit rules). The measurement therefore ran through a scratch wrapper, `build/tmp/m.py` ...
* `800b99e8-fn-800b99e8-fb65` - measurer is `build/tmp/myrec.py` (untracked, `build/` is ignored).
* `800be154-fn-800be154-b8b2` - are in `.text` address order, and extabindex is structurally equal with only its relocations unresolved. ## How it was measured, and with what MAIN has no target object and no ninja rule for a proposal unit, so `recompile.py <unit> --measure` cannot run. `build/tmp/myrec.py` (untracke
* `800c5db8-fn-800c5db8-5898` - `build/tmp/measure.py` (scratch, gitignored) automates the compile + `report generate` path with the official `fuzzy_match_percent`.
* `800c9540-fn-800c9540-06a5` - Both fragment ranges abut the ef_cube block. No `.ctors`/`.dtors` (the vtable is in `.data`, unclaimed). ## How it was measured, and with what MAIN has no target object and no ninja rule for a proposal unit, so `recompile.py <unit> --measure` cannot run. `build/tmp/rec_torus.py` (untr
* `800cdb2c-fn-800cdb2c-329a` - python build/tmp/m.py --all # compile + per-symbol official report metric python tools/units/stylelint.py --diff main # clean: no new 6.5 violation
* `800d45ac-fn-800d45ac-3f8b` - `recompile.py <unit> --measure` with its default `--main` cannot run for a proposal unit: MAIN has no ninja rule and no target object for it, so `ninja -t commands` in MAIN fails. The measurement was run with `--main <worktree>` after `python configure.py` + `ninja build/RMHE08/config.json` + `ninja ...
* `800e46e8-fn-800e46e8-d0e3` - `python build/tmp/unitreport.py auto/800E46E8_fn_800E46E8` (one compile + one `objdiff report generate` over a one-unit project - the same code path as the official report):
* `800ef7d8-fn-800ef7d8-4d79` - Measured with `python build/tmp/unitreport.py sound/fn_800EF7D8.cpp` (one compile + one `objdiff report generate` - the official metric) in the worktree. 54 symbols are at 100 %, 17 more
* `800f2a94-fn-800f2a94-899d` - 3`), and **22 of its 45 symbols are reconstructed** - every one of them at or above the 80 % bar, 18 byte-identical. / measure / value / / --- / --- / / `.text` range / `0x800F2A94..0x800F6520` (14988 B, 45 functions) / / symbols defined / 22 / 45 / / symbols >= 80 % / 22 / / symbols b
* `800f6520-fn-800f6520-fe14` - `python build/tmp/measure.py` (untracked; wraps `tools/units/recompile.compile_unit` and `unitutil.report_measure`, i.e. the official `report generate` metric) against **this worktree's** split
* `800f95a4-fn-800f95a4-7240` - `python build/tmp/rec_effect.py [symbol …]` (untracked) compiles `src/ef/effect.cpp` with the ef lib's real command line (read from the sibling `ef/eft002.cpp` via MAIN's `ninja -t commands`, rewritten to
* `800fced4-fn-800fced4-063a` - elease (`push_eft_effect_heap_num`) / / `fn_800FD4E4` / 100.0 / `state_0x05` dispatcher -> `fn_800FD520/718/850/860` (now `eft002_effect_create`) / Measured with `python tools/units/recompile.py auto/800FCED4_fn_800FCED4 --measure <symbol>` in the worktree. The report's unit entry is 100.0 fuzzy / `total_code` 161
* `800fd718-fn-800fd718-a95e` - symbols 100.00 %) - measured with a scratch probe in `build/tmp/langprobe.py`, which takes the real command line from MAIN's ninja and swaps `-lang`. So the language is not load-bearing for this unit's bytes; only the
* `800ff8d4-fn-800ff8d4-a0bf` - `recompile.rewrite` appends the worktree's `-i` paths after MAIN's, and this MWCC searches `-i` in order, so a worktree edit to an existing header (`include/nw4r/math.h`) is shadowed by MAIN's copy. Worked around by prepending the worktree includes in the scratch measurer (`build/tmp/mw.py`, gitignored). A ...
* `80101df4-fn-80101df4-da02` - Driver: `build/tmp/m.py` (gitignored). `recompile.py`'s `report generate` path is the metric.
* `80101fa4-fn-80101fa4-21e5` - placeholder. `build/tmp/wdiff.py` (scratch, not committed) was written to run objdiff against the worktree's own object.
* `8010d1a8-fn-8010d1a8-f7d2` - (gitignored): `build/tmp/mscratch.py <src> <symbol>...` compiles a source with the unit's real ninja command line and scores each symbol with the same `report generate` path `recompile.py` uses.
* `8012bdf4-fn-8012bdf4-d669` - All numbers are the `report generate` metric (`build/tmp/measure.py`, same code path as `build/RMHE08/report.json`), measured from `tools/units/recompile.py`.
* `80138074-fn-80138074-47de` - 074-47de`. ## Result 72 of the unit's 73 functions are reconstructed in `src/auto/80138074_fn_80138074.c`; the object compiles from the real `cflags_main` command line. * unit `fuzzy_match_percent` **78.87** (was ~0: the placeholder file defined nothing) * `matched_functions` 39 of 7
* `8014a1bc-fn-8014a1bc-03ce` - offsets; `build/tmp/measure_all.py` scores all 60 symbols in one report. (All of `build/tmp/` is scratch, gitignored.)
* `801550fc-fn-801550fc-92c9` - `build/tmp/gen.py` (m2c draft -> bodies in the file's conventions: field names from `include/enemy.h`, VEC3 components, mangled callee spellings -> real signatures, call padding to the callee's widest call site, callee/pool declarations), `build/tmp/measure_all.py` (one `report generate` over the unit's own split ...
* `80170600-fn-80170600-bb43` - `report_measure` (`report generate`, the official metric). Driver: `build/tmp/m.py` (gitignored). The orchestrator's re-split target has the same function bytes.
* `80171194-fn-80171194-74cf` - from a scratch measurer in the worktree that runs the **same** command and the **same** metric path as `recompile.py`'s `report_measure`: `objdiff-cli.exe report generate` over a one-unit project
* `80177890-fn-80177890-7c16` - (`build/tmp/measure_local.py`, untracked) borrows MAIN's exact compile command for `enemy/fn_8012BDF4.cpp` (identical cflags), rewrites the source/`-o` to this worktree, compiles with
* `80178378-fn-80178378-59b3` - Build (lesson 3) Worktree made buildable without touching MAIN: junctions for `orig/RMHE08/{sys,files,disc}`, `build/compilers`, `build/binutils`, `build/tools`; `main.dol` SHA-1 verified. `ninja build/RMHE08/config.json` (split, 9,299 objects) then `python configure.py`, then **full
* `8020c588-fn-8020c588-2e86` - `recompile.py <unit> --measure <symbol>` does not work for this unit yet: MAIN has no `build/RMHE08/obj/lobby/fn_8020C588.o`, so it falls back to the retired single-symbol split objects and refuses with `no pairing`. Per-symbol scores above come from `build/tools/objdiff-cli.exe diff -p . -u main/lobby/fn_8020C588 (now `lobby/lb_npc`) ...
* `80229ecc-fn-80229ecc-9c79` - .cpp")` added to the existing `Pl` block of `configure.py`'s `config.libs` (no second block). The `.data` range is the compiler-emitted 635-entry switch table (`jumptable_805C15A8`, size 0x9EC in symbols.txt) - the object emits it, and it lands on the same address, so it is claimed in
* `802373ac-fn-802373ac-e337` - ader documents as needing the inline spelling. That is the confidence check that makes the mechanical output safe to compile. ## The one register residual `fn_802373AC` 99.9713 %: four arms (0x465, 0x46A, 0x4C5, 0x4C6) differ by 12 instructions, all the same one-register difference
* `802430e8-fn-802430e8-9e87` - A compiler-side layout probe (`.pi/scratch/merge/probe/probe_plw_offsets.cpp`, gitignored): the same TU compiled against **MAIN's** header tree and against the merged tree is a
* `8025f088-fn-8025f088-eedb` - (`.pi/scratch/probe_compile.py`): `sizeof(_PLW)` 0xB20, zero offset errors, all 407 MAIN members at MAIN's offsets, all 36 unit names at their documented offsets.
* `80262940-fn-80262940-8973` - one-line edit and was verified with `.pi/scratch/reg/many.py` (the per-symbol objdiff report path) before the reclaim:
* `8027d684-fn-8027d684-bb95` - `python build/tmp/mall.py Pl/fn_8027D684` (a scratch script, gitignored) compiles the unit with `recompile.compile_unit` and runs ONE `objdiff report generate` over a one-unit project whose target is
* `802a6624-fn-802a6624-d9e7` - python tools/units/recompile.py menu/fn_802A6624.cpp (now `menu/menu_message.cpp`) --measure <symbol> (equal to the one-unit `report generate` run behind build/RMHE08/report.json; the harness used is .pi/scratch/ma.py, which compiles through recompile.compile_unit's own path)
* `802b2978-fn-802b2978-90ed` - Scratch that produced these numbers lives in the worktree's `.pi/scratch/` (gitignored): `score.py` (compile + objdiff-cli score), `sweep2.py` (variants x flag sets), `listdiff.py` (row-level `diff_kind`), `sbs.py` (side-by-side). `recompile.py --measure` fails in a fresh worktree (`unitutil.OBJDIFF` is not ...
* `802f140c-fn-802f140c-1b09` - e 11 that are 100 % were already 100 % without it. It is a source pragma, so `configure.py`'s flags are untouched. ## Measured (per symbol, `recompile.py ef/eft035.cpp --main . --measure <symbol>`) / symbol / % / note / / --- / --- / --- / / fn_802F250C, fn_802F25BC, fn_802F288C, fn_
* `803066f0-worker` - python tools/units/recompile.py auto/803066F0_fn_803066F0.c --measure fn_803066F0 (now `eft041_model_create`) (objdiff-cli explicit -1/-2 mode, real ninja command line, object compiled into this worktree) + a raw ELF section-by-section comparison (build/tmp/cmpsect.py) against MAIN's target object.
* `8030681c-fn-8030681c-1cb2` - Scratch harness used here (gitignored, not committed): `build/tmp/scratch/dasm.py` (annotated disassembly with map-name call targets), `build/tmp/scratch/target.txt` (`objdump -dr` of the split target object), `build/tmp/scratch/score.py` (all 58 symbols' official `fuzzy_match_percent` in one `report generate` call — ...; cost: 58 measurements
* `8032c920-fn-8032c920-d533` - 24 byte-identical**; unit 16.46 % fuzzy, 8.03 % matched code, `.text` 5132 B. * The ten non-identical rows and their measured residuals are in the unit's file header. * Two file-wide pragmas are load-bearing and measured: `#pragma peephole off` (retail keeps `and` + `cmpwi` unfused
* `8034c1d0-fn-8034c1d0-9060` - (address -> registered unit + owner header), `.pi/scratch/scores.py` (per-function report dump).
* `80366618-fn-80366618-a8a1` - `tools/units/recompile.py` cannot compile on this host: `absolutize()` turns the command's `cmd /c` token into `C:\c` (because `os.path.join(main, "/c")` resolves to the C: drive here), so `cmd` starts with no `/c` and returns 0 without writing an object. `build/tmp/m.py` and `build/tmp/mparts.py` are local copies ...
* `80555374-fn-80555374-2d57` - `python build/tmp/score.py [all]` - one compile + one objdiff report: every function's official score, written count, 100 % count, mean.
* `camellia-match-process` - s log (working doc, will become a skill) Goal: `Camellia/camellia.c` matches the original object exactly (per-function objdiff, instruction level), without touching flags to flatter a diff. This file is the running record of *how*, so it can be turned into a skill at the end. Scratch/e
* `configure-py-perf` - s slow (read-only diagnosis) Date: diagnosis run on Python 3.12.2, Windows, repo on `D:`. No repo files were changed; `objdiff.json` / `build.ninja` were regenerated (gitignored build output). ## Measured wall time `python configure.py` (configure mode, `> /dev/null`): **1.24 – 1.68
* `constructnetworkwiimediator-15cb` - Measured in a scratch TU with the unit's real command line (`.pi/scratch/t_new.cpp`, `-O3`, `#pragma exceptions on`): `T* p = new T();` produces the 24-byte record **byte-identically**,
* `decompiler-80366618-fn-80366618-a8a1` - python build/tmp/m.py ef/eft053.cpp --measure <symbol> (recompile.py with its `absolutize` repaired - see the tooling note)
* `initnetworksessionstable-d599` - python tools/units/recompile.py Network/initNetworkSessionStable --measure initNetworkSessionStable (100.0, fresh object) + a direct-compile probe harness for the flag matrix (build/tmp/tryflag.py, the unit's real command line + one extra flag) + ninja build/RMHE08/report.json (main/Network/initNetworkSessionStable ...
* `merger for worker/menu-item-8b55 (fold of worker/802a5444-fn-802a5444-7041 into the landed 0x8029F3C8 half)` - "kind": "done-in-this-fold", "why": "new owner header for fn_8027D738 (the branch's include/ content, taken with the measured u32 spelling). Its consumer path forced three declaration views to their owner's spelling." } ], "finished_at": "2026-09-26T05:05:00", "flags_probed": [
* `network-pat-abstraction` - about an unowned table. Ownership first (`splits.txt` parse), then emission. --- ## (d) Proposed playbook row + `decompiler.md` paragraph ### Proposed row for `.agents/skills/mwcc-unit-matching/references/playbook.md` Highest existing row is **75**, so this is **76**. `markdo
* `pipeline-experiment-report` - (`recompile.py --measure` compiles one unit from any worktree — its ~15-minute scratch harness was pure waste).
* `pipeline-phase2-initnet` - My own scratch harness (batch files under `.pi/tmp/rv/`) cost ~15 minutes and two bugs (pragma-state labels inverted; a size difference I first blamed on `-MMD`). `tools/units/recompile.py --measure <unit>` exists and compiles one unit from any worktree without ninja — the profile should point reviewers at it instead ...; cost: 15 minutes
* `pl-act-09c6` - (`build/tmp/pl.py table`); the unit number comes from `objdiff-cli report generate -p .`, which is the scale the campaign's `report.json` uses. `functionRelocDiffs=none` is required to reproduce the brief's per-symbol
* `pl-act-09c6.round1` - Scratch harnesses used for the sweep (gitignored, in `build/tmp/`): `try.py` (apply a variant to a copy of the baseline, compile, measure), `m.py` (compile once, measure a symbol list + the unit), `dd.py` (instruction-level diff target vs ours), `unitmeasure.py`, plus `v_bc48*.py`, `v_gate*.py`, `v_a57c.py` and ...
* `recompile-include-order` - measurer (`build/tmp/mw.py`) to work around it.
* `rename-batch-2-proposal` - it The syntax error reproduces from MAIN alone, with no worktree in the picture: ` $ build/tools/sjiswrap.exe build/compilers/Wii/1.3/mwcceppc.exe <800FF8D4's exact cflags, -lang=c++> \ -MMD -c .pi/scratch/800BFFD4.cpp -o .pi/scratch/out800b ### mwcceppc.exe Compiler: # I
* `runtime-1974` - / `.pi/scratch/rso/probe.py` / compile -> copy -> `report generate` probe, official metric, ~0.6 s/variant /; cost: 0.6 s
* `worker-800d7f54-fn-800d7f54-d7be` - python .pi/scratch/measure_all.py (recompile.py + report generate, one object)
* `worker-8021e1ec-fn-8021e1ec-3692` - python tools/units/recompile.py lobby/fn_8021E1EC --main . ; python build/tmp/score.py lobby/fn_8021E1EC (objdiff report generate over a one-unit project - the official fuzzy_match_percent)

## 2. Seed a fresh worktree with `orig/RMHE08/**` and `build/compilers`, so a split runs without hand-copying them from MAIN.

<!-- tooling-key: seed-worktree -->
**Votes.** 35  |  **Cost.** -

**Status.** done

**Evidence.**

* `800408a8-fn-800408a8-1276` - `dtk.exe` + this worktree's config; the worktree has no `orig/RMHE08`, so `orig/RMHE08/{sys,files,disc}`
* `80054c64-fn-80054c64-12e9` - MAIN (the worktree has no `orig/`); `build/compilers` and `build/binutils` are junctions to MAIN too.
* `8005abd8-disp-beta-tex-fp3vecp4vec2-96b3` - worktree has no `orig/`), which is expected.
* `8008452c-fn-8008452c-7740` - A fresh worktree has **no `orig/` payload and no `build/RMHE08/`**. `configure.py` + `ninja` need both, so I junctioned `orig/RMHE08/{files,sys,disc}` and `build/RMHE08/asm` to MAIN's copies and copied the four small `orig/RMHE08/*.bin` files. Junctions are not tracked by git and `git status` stays clean, but `cmd ...
* `8008f6e8-fn-8008f6e8-256f` - **Tudiscover was not usable** in the worktree (no `orig/RMHE08/sys/main.dol` and no
* `8009b140-fn-8009b140-f978` - This worktree had no `orig/RMHE08` (only `.gitkeep`) and no compiler toolchain, so `orig/RMHE08/sys`, `orig/RMHE08/disc`, `orig/RMHE08/files/mh3.sel` and `orig/RMHE08/*.bin` (6.9 MB; the 2.6 GB `files/` tree is not needed to split/build) were copied in from MAIN, as were `build/compilers` and `build/binutils` (189 ...
* `8009b374-fn-8009b374-de28` - A worker worktree ships with no `orig/` and no compilers, which is why this reached the orchestrator.
* `8009cdbc-fn-8009cdbc-4012` - `config/RMHE08/build.sha1`). The worktree had no `orig/RMHE08/**` at all, so `main.dol`,
* `800c5db8-fn-800c5db8-5898` - im it or the two objects define the same symbols twice. ## How to reproduce a measurement `sh # the worktree has no orig/ binary, so the target object is the split object for this exact range: mkdir -p build/RMHE08/obj/ef cp <MAIN>/build/RMHE08/obj/auto/800C5DB8_fn_800C5DB8.o buil
* `800d79b4-fn-800d79b4-0aa0` - Target provenance: the worktree seeded no `orig/` binary, so `orig/RMHE08/sys` and `orig/RMHE08/files`
* `800e3cbc-fn-800e3cbc-f64b` - The worktree has no `orig/` binary by default, so the target is the split object for this exact range. The worktree was set up with a copy of `orig/RMHE08/sys/main.dol` + `orig/RMHE08/files/mh3.sel` and junctions to MAIN's `build/compilers` / `build/binutils`; then:
* `800fe978-fn-800fe978-474d` - out/orig copy: the worktree has no `orig/`, so MAIN's `orig/RMHE08/sys/main.dol` and `orig/RMHE08/files/*.sel` were copied in (gitignored).
* `8010bde4-fn-8010bde4-5cd8` - The worktree had no `orig/` junction, so `configure.py` emitted a stub `build.ninja` (the source section is gated on `build/RMHE08/config.json`). I copied MAIN's `orig/RMHE08/sys/main.dol` and `orig/RMHE08/files/mh3.sel` into the worktree's `orig/` (gitignored) and ran `ninja build/RMHE08/config.json` to split there ...
* `801173ac-fn-801173ac-857b` - Worktree made buildable: `orig/RMHE08/sys` + `files/mh3.sel` copied from MAIN (SHA-1 checked:
* `8011d448-fn-8011d448-2b15` - The worktree had no `orig/RMHE08` and no `build/compilers`/`build/binutils`; they are junctions to MAIN's (MAIN untouched, `sha1sum orig/RMHE08/sys/main.dol` = `bf4850739478caaedfe675949eb7c28595a7fde9`, the hash `config/RMHE08/config.yml` states). `python configure.py` emits no unit rules in a worktree without ...
* `8012e968-fn-8012e968-1b75` - A worker worktree has no `orig/` of its own, and both the full `ninja` and `tools/splits/tudiscover.py` need it (the first to split, the second to read `.sdata2`/extab values). `orig/RMHE08/sys/main.dol` (sha1 `BF4850739478CAAEDFE675949EB7C28595A7FDE9`, matching `config.yml`) and `orig/RMHE08/files/mh3.sel` were ...
* `8012ec74-fn-8012ec74-5b4b` - `orig/RMHE08/{sys,disc,*.bin}` copied and `orig/RMHE08/files`, `build/{compilers,binutils,_vmx}` junctioned from MAIN (MAIN untouched); `build/RMHE08/asm` junctioned from MAIN for `tudiscover`; `python configure.py` run in the worktree. No scratch was written to MAIN's root.
* `801679b0-fn-801679b0-4ac8` - This worktree had no `orig/` DOL and no compilers, so the sanctioned source-build path (`configure.py` + `ninja build/RMHE08/obj/...`) was seeded by **copying** `orig/RMHE08/sys/main.dol`, `orig/RMHE08/files/mh3.sel` and `build/compilers` (167 MB) from MAIN - no junction into MAIN's tree, so a teardown cannot reach ...
* `80170fa8-fn-80170fa8-6600` - A fresh worktree has no `build/`, no `build.ninja` and no `orig/`, so `ninja` cannot run the split there. What worked:
* `80171194-fn-80171194-74cf` - only `.gitkeep`, so `orig/RMHE08/sys/main.dol` and `orig/RMHE08/files/mh3.sel` were copied in from MAIN
* `80178128-fn-80178128-e8f1` - worktree: MAIN's `orig/RMHE08/sys/main.dol` + `orig/RMHE08/files/mh3.sel` were copied into the worktree
* `80178378-fn-80178378-59b3` - Worktree made buildable without touching MAIN: junctions for `orig/RMHE08/{sys,files,disc}`,
* `8019ed34-fn-8019ed34-bacc` - retired split objects (worktree has no `orig/RMHE08/sys/main.dol`, so full `ninja` is not
* `801b4458-fn-801b4458-f427` - The worktree had no build tree; I junctioned `build/compilers`, `build/binutils` and `orig/RMHE08` from MAIN to run the full `ninja build/RMHE08/ok` (`main.dol: OK`). The junctions are outside git.
* `801b7020-fn-801b7020-4f67` - `ninja` attempt (before that copy) tried to re-download `build/compilers` **through the junction into
* `8026ffbc-fn-8026ffbc-2de4` - `build/compilers`, `build/binutils`, `build/tools` copied from MAIN; `orig/RMHE08/sys/main.dol` copied; `orig/RMHE08/files` and `orig/RMHE08/disc` are junctions - they must be created with the **absolute Windows** target (`cmd /c mklink /J ... C:\...\mhtri-dtk\orig\RMHE08\files`), because the git-bash `/c/...` ...
* `802e7408-fn-802e7408-dde9` - `python tools/splits/dump_asm.py` needs `orig/RMHE08/files/mh3.sel` (copy it in) and `build/RMHE08/` to exist; a worktree has neither.
* `8030681c-fn-8030681c-1cb2` - The worktree needs `orig/RMHE08/**` and `build/compilers` (both gitignored) — copied from MAIN here; `ninja tools` fetches binutils/objdiff. Without the DOL, `tudiscover` and the split fail.
* `80429b94-fn-80429b94-7c99` - A git worktree has no `orig/RMHE08/sys/main.dol` (orig is empty), so `ninja build/RMHE08/ok` cannot run here. `python configure.py` works; measurement uses `recompile.py` against MAIN. The land step owns the real split/link proof.
* `8055c894-fn-8055c894-0851` - `orig/RMHE08/sys/main.dol` had to be copied into the worktree for `tudiscover` - it is
* `805632bc-fn-805632bc-74c1` - (`orig/RMHE08/sys/main.dol` had to be copied into the worktree for `tudiscover` - it is
* `decompiler-802f140c-fn-802f140c-1b09` - MAIN's orig/RMHE08/sys/main.dol and orig/RMHE08/files/ were emptied at ~08:04-08:05 during this session (MAIN/orig/RMHE08/files is 4 KB). A pristine copy survives in mhtri-dtk.ws-802e4978-fn-802e4978-506b (main.dol sha1 bf4850739478caaedfe675949eb7c28595a7fde9, files 2.6 GB) - it must not be torn down before MAIN is ...
* `quest-quest-entry-2a09` - the fastest shape-search loop found this session: a standalone probe TU compiled with the unit's own flags through a 4-line shell script (`build/compilers/Wii/1.3/mwcceppc.exe` + the cflags copied out of `build.ninja`), several candidate functions in one file, then one objdump. 12 candidates in one compile instead of ...
* `worker-800a99b4-fn-800a99b4-8785` - The worker worktree has no orig/RMHE08/sys/main.dol, so `python configure.py` there writes only the top-level rules and `ninja -t commands build/RMHE08/src/ef/ef_emitterform.o` still answers 'unknown target'. Measurement was therefore run through a scratch wrapper (build/tmp/m.py) that reuses recompile.py's own code ...
* `worker-800d45ac-fn-800d45ac-3f8b` - python tools/units/recompile.py nw_resource --main <worktree> --measure <symbol>, and build/tmp/nwmeasure.py (one compile, one objdiff report over all 111 symbols). The default recompile.py invocation uses MAIN as the toolchain+target root, but MAIN has no ninja rule or target object for a proposal unit, so --main ...

## 3. Make `recompile.py --measure` work for a proposal unit: MAIN has no ninja rule or target object for it, so every measurement needs `--main <worktree>`.

<!-- tooling-key: recompile-worktree-target -->
**Votes.** 31  |  **Cost.** -

**Status.** done

**Evidence.**

* `80056f24-fn-80056f24-7e93` - `recompile.py --measure` cannot run for a proposal unit on the merged-`main` tool yet (MAIN has no ninja rule and no split target for the range). Measurement used the fix already on branch
* `8005aa28-fn-8005aa28-9fa1` - ols at 100 % / **8** / / unit `.text` bytes / 432 (ours) / 432 (target) / Per symbol (official `fuzzy_match_percent`, `recompile.py --measure`): / symbol / bytes / % / / --- / --- / --- / / `fn_8005AA28` / 8 / 100.0 / / `fn_8005AA30` (now `IsValid__Q34nw4r3g3d6ResMatCFv`) / 20 / 100.0 / / `fn_8005AA44` / 160 / 100.0 / / `fn_800
* `8008452c-fn-8008452c-7740` - matches and moves the cut. ## Bodies: 31 of 202, 26 byte-exact Measured one symbol at a time with `python tools/units/recompile.py g3d/g3d_state.cpp --measure <symbol>` (all paired, against MAIN's retired per-function auto objects - MAIN has no split object for the range yet, so every run
* `8008a664-fn-8008a664-7a76` - d in the source. `stylelint --diff main` adds no section 6.5 violation for this unit. ## Measure `python tools/units/recompile.py g3d/g3d_resanmchr.cpp --measure <symbol>` in the worktree (MAIN has no split object yet, so the target is MAIN's retired `auto_*_text.o`, `[fallback]`; same or
* `8008f6e8-fn-8008f6e8-256f` - inting at MAIN's retired `auto_fn_8008F6E8_text.o` and `auto_03_8008F8C8_text.o`. - Measured with `python tools/units/recompile.py g3d/g3d_resanmfog.cpp --measure <symbol>` (fallback path; MAIN has no split object until the registration lands). The object's `.text` 0x1FC / `extab` 0x8
* `800908fc-fn-800908fc-ab7b` - nds. Command line: MAIN's real g3d command line (sibling `g3d/fn_8005AA28`, same `config.libs` block) via `tools/units/recompile.py`, plus a 24-symbol batch driver (`build/tmp/measure_all.py`, scratch). * **100.00 %: 23 of 24** - fn_800908FC (now `res_anm_scn_get_res_light_set_by_ref_number`), fn_80090AC0, fn_80090ADC (now `res_anm_scn_get_res_anm_amb_light_by_ref_number`), fn_80090CA0, fn_80090
* `80098d5c-fn-80098d5c-7a57` - `python tools/units/recompile.py <unit> --measure <symbol>` (MAIN has no split object for either unit yet,
* `800a388c-fn-800a388c-e2cb` - ext 0x800A388C..0x800A40F4`. `.data` is *not* claimed (see below). * No `.ctors`/`.dtors`. ## Measurements (all with `recompile.py --measure`; MAIN has no split object for the new unit, so the target is MAIN's retired per-symbol object - `[fallback]`, same original bytes) / symbol / bytes
* `800be154-fn-800be154-b8b2` - MAIN has no target object and no ninja rule for a proposal unit, so `recompile.py <unit> --measure`
* `800c9540-fn-800c9540-06a5` - MAIN has no target object and no ninja rule for a proposal unit, so `recompile.py <unit> --measure`
* `800d45ac-fn-800d45ac-3f8b` - `recompile.py <unit> --measure` with its default `--main` cannot run for a proposal unit: MAIN has no ninja rule and no target object for it, so `ninja -t commands` in MAIN fails. The measurement was run with `--main <worktree>` after `python configure.py` + `ninja build/RMHE08/config.json` + `ninja ...
* `800d77b0-fn-800d77b0-1f40` - orig/ + build/tools, register, then python configure.py && ninja build/RMHE08/src/g3d/fn_800D77B0.o python tools/units/recompile.py g3d/fn_800D77B0 --measure fn_800D77B0 --main <worktree> python tools/units/recompile.py g3d/fn_800D77B0 --measure fn_800D79A0 --main <worktree> ` `--main <w
* `800e8e60-fn-800e8e60-b72c` - MAIN has no target object for an unsplit range, so the worktree was made self-sufficient: the 6.7 MB `orig/RMHE08/sys/main.dol` (plus `disc/`, `files/*.sel`) was copied in, `python configure.py` + `ninja build/RMHE08/config.json` ran one split in the worktree, and `build/compilers`/`build/binutils` were junctioned ...
* `800f6520-fn-800f6520-fe14` - /RMHE08/obj/ef/eft_res.o` - MAIN has no registration or ninja rule for the unit yet, which is also why the brief's own `recompile.py ef/eft_res --measure <symbol>` needs `--main <worktree>` here. The two orig junctions (`sys`, `files`, `disc`) had to be created by hand in the worktree before
* `800f95a4-fn-800f95a4-7240` - al is the same report run against a combined target built with `powerpc-eabi-ld -r` over the 40 distinct gap objects. `recompile.py <unit> --measure` cannot run: MAIN has no target object and no ninja rule for a proposal unit. `python tools/units/stylelint.py --diff main` reports no new se
* `80105314-fn-80105314-d472` - `recompile.py` resolves MAIN's ninja and target object; MAIN does not have this unit, so every measurement used `--main <worktree>` after `python configure.py && ninja build/RMHE08/src/ef/fn_80105314.o`. The worktree's `orig/RMHE08/{sys,files,disc}` junctions were created by hand (`mklink /J`).
* `80170fa8-fn-80170fa8-6600` - tk.exe dol split --no-update -j 8 build/tmp/split-config.yml build/RMHE08 python configure.py python <MAIN>/tools/units/recompile.py enemy/fn_80170FA8.cpp (now `enemy/em012_prog.cpp`) \ --main <worktree> --measure <symbol> ` `--main <worktree>` is required: the default resolves the target object from MAIN, which
* `land-registration-union` - land: the registration append-union + the `recompile.py --measure` chained-arg fix Task: teach `tools/units/land.py` to resolve the one conflict class blocking eight branches, bring the untracked resolver into the
* `worker-80047398-fn-80047398-1d13` - python .pi/scratch/m.py all (worktree): reads MAIN's real compile command for the registered sibling main.cpp (same lib/flags), rewrites it onto this unit with tools/units/recompile.py's rewrite()/absolutize(), compiles, then scores every symbol with objdiff `report generate` (the official fuzzy_match_percent) ...
* `worker-8004c9a0-fn-8004c9a0-3509` - python build/tmp/m.py <src> (worktree): reads MAIN's real cflags_main command line (ninja -t commands build/RMHE08/src/fn_80040598.o), rewrites it onto this unit with tools/units/recompile.py's rewrite()/absolutize(), compiles, then scores equip_record_wear with objdiff `report generate` (the official fuzzy_match_percent) ...
* `worker-8009b140-fn-8009b140-f978` - python tools/units/recompile.py g3d/g3d_gpu.cpp --measure <symbol> (worktree object, real g3d lib command line; target = MAIN build/RMHE08/obj/auto_fn_8009B140_text.o / auto_fn_8009B2CC_text.o, the retired per-symbol splits, since MAIN has no split object for the range yet). Cross-checked with the official report ...
* `worker-800f2a94-fn-800f2a94-899d` - python build/tmp/m.py [symbol] in the worktree: it reads the real compile command from MAIN's ninja for the registered sibling sound/fn_800D7F54.cpp, rewrites it onto this unit with recompile.rewrite(), then scores every symbol with objdiff 'report generate' (the official fuzzy_match_percent) against MAIN's retired ...
* `worker-801121dc-eft019-set-fpq34nw4r4math4-c02b` - MAIN has no target object and no ninja rule for a proposal unit, so recompile.py <unit> --measure cannot run: build/tmp/eft019/measure.py (untracked) takes the ef lib's real command line from the sibling ef/eft009.cpp (ninja -t commands), rewrites source/object/includes to this worktree, compiles with MAIN as cwd ...
* `worker-8011d448-fn-8011d448-2b15` - python tools/units/recompile.py enemy/fn_8011D448.cpp --measure <symbol> (official report metric; MAIN has no split object for this unit yet, so the target is the retired auto_fn_*/auto_03_* object that owns each symbol - same original bytes)
* `worker-8012e968-fn-8012e968-1b75` - python tools/units/recompile.py enemy/fn_8012E968.cpp --measure <symbol> (the official report metric; target object build/RMHE08/obj/auto_fn_8012E968_text.o for fn_8012E968 and auto_03_8012EC3C_text.o for the other two - MAIN has no split object for this unit until the registration lands). The unit-level numbers are ...
* `worker-8015d860-fn-8015d860-be97` - python tools/units/recompile.py enemy/fn_8015D860.cpp --measure <symbol> (the report's fuzzy_match_percent; the tool falls back to MAIN's retired auto units because MAIN has no split object for the range yet - the same original bytes; after this worktree's re-split the worktree's build/RMHE08/obj/enemy/fn_8015D860.o ...
* `worker-80165fc8-fn-80165fc8-6733` - python tools/units/recompile.py enemy/fn_80165FC8 --measure <symbol> (the report's fuzzy_match_percent; MAIN has no split object for the range yet, so the tool falls back to MAIN's retired single-symbol auto_fn_*_text.o objects - the same original bytes; after this worktree's re-split the worktree's ...
* `worker-80181c88-fn-80181c88-b1fd` - s_probed": [], "matched_bytes": [ 3844.2, 4308 ], "matched_functions": 20, "measured_with": "python tools/units/recompile.py enemy/fn_80181C88.cpp (now `enemy/em015_prog.cpp`) --measure <symbol>", "merge": { "conflicts": { "config/RMHE08/splits.txt": "pure append, unioned (our block only) + the .ctors frag
* `worker-801ccbc4-fn-801ccbc4-8b9b` - d)", "verdict": "inconclusive" } ], "matched_bytes": [ 6364, 30408 ], "measured_with": "python tools/units/recompile.py enemy/fn_801CCBC4.cpp (now `enemy/em005_act.cpp`) --measure <symbol>", "object": "<worktree>/build/RMHE08/src/enemy/fn_801CCBC4.o", "residual": "Registration + 45 of 58 rows written, ev
* `worker-8020c588-fn-8020c588-2e86` - build/tools/objdiff-cli.exe diff -p . -u main/lobby/fn_8020C588 --format json -o <out> (this worktree's own split target object). `recompile.py <unit> --measure <symbol>` cannot be used yet: MAIN has no build/RMHE08/obj/lobby/fn_8020C588.o, so it falls back to the retired single-symbol split objects and reports `no ...
* `worker-802c474c-fn-802c474c-734d` - 802C5ACC)", "verdict": "reject" } ], "matched_bytes": [ 1812, 5572 ], "measured_with": "python tools/units/recompile.py ai/fn_802C474C.cpp (now `ai/ai_npc.cpp`) --measure <symbol>", "object": "<worktree>/build/RMHE08/src/ai/fn_802C474C.o", "residual": "Five of eleven rows are not byte-identical and

## 4. `recompile.py` should put the worktree's `-i` includes before MAIN's, so a worktree header edit is not shadowed by MAIN's copy.

<!-- tooling-key: include-order-shadow -->
**Votes.** 10  |  **Cost.** -

**Status.** done

**Evidence.**

* `800ff8d4-fn-800ff8d4-a0bf` - `recompile.rewrite` appends the worktree's `-i` paths after MAIN's, and this MWCC searches `-i` in order, so a worktree edit to an existing header (`include/nw4r/math.h`) is shadowed by MAIN's copy. Worked around by prepending the worktree includes in the scratch measurer (`build/tmp/mw.py`, gitignored). A ...
* `80103d28-fn-80103d28-616b` - paths *after* MAIN's `-i include`, so a shared-header edit in a worktree is shadowed by MAIN's copy and
* `maintenance-feedback-bae7` - = `e7f788771`, fork point `6d470392b643`. **One commit** on the branch, touching `tools/units/*.py` only - no `src/`, `include/`, `config/`, `docs/` or `configure.py` change. ## What changed, and the evidence for each 1. **`recompile.py` - `recompile.py <unit>` without `--measure` no
* `menu-item-8b55` - 57 framed functions; each run is exactly the gap between the bracketing auto objects). **Only the branch's `src/` and `include/` content was taken.** Its `configure.py` block and its second `Object(NonMatching, "menu/menu_item.cpp")` line are the duplicate registration and were droppe
* `merger for worker/menu-item-8b55 (fold of worker/802a5444-fn-802a5444-7041 into the landed 0x8029F3C8 half)` - `for name in newly: base = name.split("__", 1)[0]` rebinds band_ownership_warnings' `base` parameter, so its direction-2 check then runs `git show <a symbol name>:include/unsplit/<band>.h`, gets nothing back and reports EVERY pre-existing declaration of a touched band header as newly added. This batch legitimately ...
* `net-nwc24` - ape is left in either unit (`land.rule7_defer_growth()` -> `[]`); the units now define and reference only real names. `include/unsplit/OS.h` was added (declaration-only glue for `OSRegisterVersion` / `OSDisableInterrupts` / `OSRestoreInterrupts`, which `nwc24_msg.c` calls and no regist
* `net-stack-7efe` - irs with its target row. References checked with symedit.py: none of them had an in-repo reference at rename time.", "include/unsplit/NHTTP.h: the four `.data` literal groups, `.rodata` 0x80574CE8 and the NHTTP_os_RVL assert group declared extern (no owner).", "include/unsplit/NWC24
* `recompile-include-order` - `recompile.py`'s include order — the worktree's headers now win Worker fix, 2026-09-23. Found by `.pi/notes/800ff8d4-fn-800ff8d4-a0bf.md` ("Tooling" section). ## The bu
* `review-maintenance` - suite. Finding 2 is a one-line message fix worth folding into the same pass. Findings 3-7 do not block. ## 1. defect: `recompile.py <unit>` without `--measure` crashes with `KeyError: 'provenance'` - where: `tools/units/recompile.py:1137` (added by `f2e673c37`) - rule: the tool must beh
* `tooling-wave-2026-09-28` - bjdiff-size-gap` (8, the top open item) / `tools/objdiff/pairgap.py` (877 lines) + 51-check selftest / / `2c10d0473` / `recompile.py --measure` reads MAIN's target object (2 + 1) / `tools/units/recompile.py` + selftest 110 -> 145 / / `49486a501` / the reviewer's per-unit pointer / `.agent

## 5. Teach `m2c` (or filter) the Wii paired-single `psq_l`/`psq_st` saves: it renders them as `xxsel`/`vmrghb` garbage, so the first shape is unusable.

<!-- tooling-key: m2c-paired-single -->
**Votes.** 10  |  **Cost.** -

**Status.** done

**Evidence.**

* `80073398-fn-80073398-c8a2` - pass. The blocker is specific: its inner loops are **MWCC-vectorised** - the target loads a 48-byte block with `lq`/`psq_l`, runs six `vextduwvlx` extractions and stores with `psq_st`, i.e. the source shape that produced them is not a plain `for` loop over `pMtxIDs`. `fn_80073
* `800a99b4-fn-800a99b4-8785` - tterform's whole unit and ef_particle's constructors + ramps: with the peephole on, MWCC rewrites retail's `li r0,N; psq_lx fX,r1,r0,0,0` to `psq_l fX,N(r1)` and fuses `extsh`+`cmpwi` to the record form `extsh.`. Scoped per function: `fn_800AB058` (now `ef_particle_get_color`)/`fn_800AB220` (now `ef_particle_get_alpha`) need it back
* `800b99e8-fn-800b99e8-fb65` - recover the `xsmaddadp`/`xxsel`/`vmrghb`/`vperm` core and reports it as `M2C_ERROR`. They need the
* `800c9dd0-fn-800c9dd0-b110` - pragma peephole off` **This is the one thing a fresh session must not lose.** Retail's FPR restore is ` li r0,136 ; psq_lx f31,r1,r0,0,0 (0x13e1000c) ` and with the peephole *on* MWCC rewrites that pair to the displacement form `psq_l f31,136(r1),0,0`. Measured on **Wii
* `800cb948-fn-800cb948-bc4f` - `m2c` gives a usable first shape for both functions (`python tools/units/m2cinput.py <obj> -f <sym>`, then `tools/m2c/m2c.py -t ppc-mwcc-c`), but it renders the Wii paired-single save/restore as `xxsel`/`vmrghb` garbage - those are MWCC's `psq_st`/`psq_lx` and are compiler-generated, never written by hand.
* `80178378-fn-80178378-59b3` - The five M2C_ERROR drafts (`fn_801784D0` (now `em015_swim_in`), `fn_80179070` (now `em015_leap`), `fn_8017A0BC` (now `em015_spin`), `fn_8017BDC4` (now `em015_thunder_ball`), `fn_8017DF9C` (now `em015_reposition`)) are the ones with paired-single (`vmrghb`/`ps_*`) in their tail — check them against the docs/matching.md paired-single stopping rule before spending a session on them. ## Merge of main (202
* `802e4978-fn-802e4978-506b` - / `fn_802E5764` (now `cockpit_name_tags_draw`) / 688 / 0 / VMX/paired-single body (`m2c` flags `xscmpgedp`/`xsmsubasp`/`xxsel`) / / `fn_802E5E90` (now `cockpit_supply_box_draw`) / 1500 / 0 / VMX body (`xxsel`), 8-arm icon grid /
* `m2c-paired-single` - The optional submodule alternative (if the submodule were ever forked) would be two lines in `m2c/arch_ppc.py`: add `"psq_lx"`/`"psq_stx"` to `instrs_load`/`instrs_store` (they already appear in `INSTRS_R0_AS_ZERO` and the `psq_imms` arg logic, so the parse expects them but the maps lack them). It is not needed for ...
* `session-2026-09-26` - measure.py (61 votes - the driver 61 workers had each handwritten); worktree seeding with the DOL + toolchain (#2/#5, with the copy-vs-junction proof); the compile gate in land.py (#1 for the fixer's item); the rule-2 warning text; unionresolve.py moved into the repo + `land.py land --branch` (one command, refuses ...
* `worker-800ff8d4-fn-800ff8d4-a0bf` - fn_80100088 (632 B) - paired-single/VMX body (m2c returns M2C_ERROR on xsmsubasp/xxsel/xscmpgtdp).

## 6. Teach objdiff (or the report) to pair symbols with a >50 % size gap: it declines them, so they read as 0 % and hide real unpaired code.

<!-- tooling-key: objdiff-size-gap -->
**Votes.** 9  |  **Cost.** -

**Status.** done

**Evidence.**

* `8009b374-fn-8009b374-de28` - (candidate size >50 % off), so those three were scored with objdiff's diff mode (0.0). The landed split object pairs by name and will give the report metric.
* `800cd584-fn-800cd584-3fa5` - ate from `em`'s `+0xEC` sub-object (`fn_800A8A08` (now `ef_random_float`)), maps it onto a circle (`0.66 ± 0.34·t`), builds a position/rotation pair (`fn_800A99B4` (now `CalcVelocity__Q34nw4r2ef11EmitterFormFP3VecP6EfWorkP3VecP3VecP3VecP3Vec`)) and hands it to `pm`'s virtual method at vtable `+0x14` with the id `fn_800A9FB0` (now `CalcLife__Q34nw4r2ef11EmitterFormFUsfP6EfWork`) resolves. ## The one non-obvious source shape (the assert ma
* `camellia-verification` - Camellia matching verification — 2026-09-20, objdiff-cli 2.7.1 ## Verdict **`Camellia/camellia.c` does NOT match.** The unit's code fuzzy match is **1.49 %**, and 6 of its 10 functions match **0 %**. The prior
* `flipcheck-row36` - tb_...`/`@eti_...`. On `sys_mem`, target index 16 is `fn_8004054C` and ours is `fn_800404BC (now `__nwa__FUl`)`. Index-based comparison pairs different symbols. The check therefore pairs by **symbol name** (and treats a name as exported if *any* of our entries with that name carries the flag). 2.
* `loop-6` - "RELOCATION: DWCi_natNegTickIdleSockets - MWCC auto-inlined the 4-byte thunk, so ours emitted `bl DWCi_natNegPollReplies`; `#pragma dont_inline on`/`off` scoped to that one function restores the target's `bl DWCi_natNegPollRepliesOnce` (playbook 61, unit flags untouched). A/B measured: without the pragma the reloc is ...
* `net-stack-7efe` - d functions, 2 NHTTP_os_RVL, 4 d_nhttp callees, 5 NHTTP literals, 12 NWC24 rows, 2 NWC24 io rows) so every written body pairs with its target row. References checked with symedit.py: none of them had an in-repo reference at rename time.", "include/unsplit/NHTTP.h: the four `.data`
* `net-style-review` - elfsect.py`: section sizes, raw bytes, relocation *names* (ours vs the target's), symbol address order. * `python tools/objdiff/symdiff.py -u <unit>`, `build/RMHE08/report.json`: per-symbol scores. * `python tools/units/stylelint.py` (full) and `--json`: rules 1-11 for the scope; per-fi
* `tooling-wave-2026-09-28` - **The top item's premise was wrong.** objdiff does NOT decline a pair on size. A row with **no `fuzzy_match_percent` key is 0 %** (12 777 of 20 507 rows; zero carry an explicit `0.0`), and the value is matched / target instructions - so 125 of the tree's 146 >50 %-gap pairs carry exactly ONE matched instruction ...
* `verifyunit-land-gate` - / §4.5 symbol present on one side only is a mismatch / `size_gap_problems` names every symbol present on both sides that objdiff declines to pair (a >50 % size gap), i.e. the row that reads as untouched /

## 7. Do not junction `build/compilers` (or another build input) into MAIN: ninja can write or re-download through the junction.

<!-- tooling-key: junction-unsafe -->
**Votes.** 7  |  **Cost.** -

**Status.** done

**Evidence.**

* `8013acc4-fn-8013acc4-77f3` - This worktree was made buildable by junctioning MAIN's read-only `orig/RMHE08/sys`, `files` and `disc` (+ copying the four small `.bin`s) and copying `build/compilers`; MAIN's `orig/` was not
* `80147ce0-fn-80147ce0-0896` - junctions to MAIN's read-only copies (SHA-1 verified: `orig/RMHE08/sys/main.dol` `bf4850739478caaedfe675949eb7c28595a7fde9` matches `config/RMHE08/config.yml`).
* `80170fa8-fn-80170fa8-6600` - nja` cannot run the split there. What worked: `sh # toolchain: claims.py seeded build/tools; compilers/binutils were junctioned from MAIN (read-only) cmd /c mklink /J build\compilers <MAIN>\build\compilers cmd /c mklink /J build\binutils <MAIN>\build\binutils # split from a scratch config that points at MA
* `80177608-fn-80177608-693c` - Worktree junctions used: `orig/RMHE08/{sys,files}` and `build/compilers` into MAIN (read-only).
* `801b7020-fn-801b7020-4f67` - `ninja` attempt (before that copy) tried to re-download `build/compilers` **through the junction into
* `8056bbf0-fn-8056bbf0-8919` - the worktree was re-set up (copy `build/{compilers,binutils,tools}`, junction only the read-only
* `worker-80182d5c-fn-80182d5c-1689` - Worktree made buildable with junctions to MAIN's read-only orig/RMHE08 and build/compilers (MAIN untouched; `ninja` in the worktree reported `build/RMHE08/main.dol: OK`, i.e. the SHA-1 check passed). The FULL ninja was run after the shared-header edits: the whole tree builds and links byte-identically, so the four ...

## 8. Score a unit's symbols in one `objdiff report generate` call instead of N per-symbol measurements (one report gives all of them, ~40 s).

<!-- tooling-key: score-with-one-report -->
**Votes.** 6  |  **Cost.** ~29 min (58 measurements)

**Status.** done

**Evidence.**

* `800d45ac-fn-800d45ac-3f8b` - `recompile.py <unit> --measure` with its default `--main` cannot run for a proposal unit: MAIN has no ninja rule and no target object for it, so `ninja -t commands` in MAIN fails. The measurement was run with `--main <worktree>` after `python configure.py` + `ninja build/RMHE08/config.json` + `ninja ...
* `800e46e8-fn-800e46e8-d0e3` - `python build/tmp/unitreport.py auto/800E46E8_fn_800E46E8` (one compile + one `objdiff report generate` over a one-unit project - the same code path as the official report):
* `8027d684-fn-8027d684-bb95` - `recompile.compile_unit` and runs ONE `objdiff report generate` over a one-unit project whose target is the worktree's own split object (`build/RMHE08/obj/Pl/fn_8027D684.o`) - that scores all 138 symbols in one
* `8030681c-fn-8030681c-1cb2` - Scratch harness used here (gitignored, not committed): `build/tmp/scratch/dasm.py` (annotated disassembly with map-name call targets), `build/tmp/scratch/target.txt` (`objdump -dr` of the split target object), `build/tmp/scratch/score.py` (all 58 symbols' official `fuzzy_match_percent` in one `report generate` call — ...; cost: 58 measurements
* `score-with-one-report` - > Score a unit's symbols in one `objdiff report generate` call instead of N per-symbol measurements > (one report gives all of them, ~40 s).; cost: 40 s
* `worker-800ef7d8-fn-800ef7d8-4d79` - python build/tmp/unitreport.py sound/fn_800EF7D8.cpp (one compile + one objdiff report generate, the official metric); python tools/units/recompile.py sound/fn_800EF7D8.cpp --main <worktree> --measure <symbol> for a single symbol

## 9. **`tools/units/recompile.py --measure` reads the *target* object out of MAIN's `build/`** ...

<!-- tooling-key: novel-tools-units-recompile-py-measure-reads-the-targe -->
**Votes.** 2  |  **Cost.** -

**Status.** open

**Evidence.**

* `constructnetworkwiimediator-15cb` - **`tools/units/recompile.py --measure` reads the *target* object out of MAIN's `build/`** (`C:\...\mhtri-dtk\build\RMHE08\obj\Network\constructNetworkWiiMediator.o`) even when run inside a worktree that has its own identical copy. It cost me a double-take and a `sha1sum` comparison before I trusted the 100.0 %; a ...
* `initnetworksessionstable-d599` - **`recompile.py --measure` reads the *target* object out of MAIN's `build/`** even inside a worktree with its own copy (its own output line names `C:\...\mhtri-dtk\build\RMHE08\obj\...`). It cost a double-take before trusting the 100.0 %; already filed by the mediate lane — third vote.

## 10. **A patch-one-function sweep wrapper was filed as missing and IS NOT - corrected after a reviewer proved it.** `tools/flags/shapesearch.py -u <unit> -f ...

<!-- tooling-key: novel-a-patch-one-function-sweep-wrapper-was-filed-as- -->
**Votes.** 2  |  **Cost.** -

**Status.** open

**Evidence.**

* `orchestrator-tooling` - **A patch-one-function sweep wrapper was filed as missing and IS NOT - corrected after a reviewer proved it.** `tools/flags/shapesearch.py -u <unit> -f <function>` already generates variants, compiles each with the unit's real ninja command line and ranks them; `tryvar.py` is the flag-side twin. The NHTTP lane wrote ...
* `review-net-nhttp` - **The per-function sweep wrapper the lane asked for exists.** `tools/flags/shapesearch.py -u <unit> -f <function>` is exactly "generate variants, compile each with the unit's real ninja command line, score and rank" (its docstring says so), and `tools/flags/tryvar.py` is the flag-side twin; both are already in the ...

## 11. `configure.py` on a worktree without `orig/` emits a stub `build.ninja`; warn or fail loudly instead of building a tree that cannot split.

<!-- tooling-key: configure-stub-ninja -->
**Votes.** 2  |  **Cost.** -

**Status.** done

**Evidence.**

* `800a99b4-fn-800a99b4-8785` - The worktree has an empty `orig/`, so `python configure.py` there writes only the top-level rules and `ninja -t commands build/RMHE08/src/ef/ef_emitterform.o` still says "unknown target" (it needs the DOL to generate the per-unit rules). The measurement therefore ran through a scratch wrapper, `build/tmp/m.py` ...
* `8010bde4-fn-8010bde4-5cd8` - The worktree had no `orig/` junction, so `configure.py` emitted a stub `build.ninja` (the source section is gated on `build/RMHE08/config.json`). I copied MAIN's `orig/RMHE08/sys/main.dol` and `orig/RMHE08/files/mh3.sel` into the worktree's `orig/` (gitignored) and ran `ninja build/RMHE08/config.json` to split there ...

## 12. `tools/mwcc-debugger/` is the one tool in this repository that can answer "which optimizer pass did that?" instead of guessing, and its value grows every time ...

<!-- tooling-key: novel-tools-mwcc-debugger-is-the-one-tool-in-this-repo -->
**Votes.** 2  |  **Cost.** -

**Status.** open

**Evidence.**

* `mwcc-debugger-gaps` - `tools/mwcc-debugger/` is the one tool in this repository that can answer "which optimizer pass did that?" instead of guessing, and its value grows every time a lane uses it and finds it short. **This file is that channel: one bullet per gap, and `python tools/units/tooling.py` ranks these rows against every other ...
* `mwlink-debugger-gaps` - `tools/mwlink_debugger.py` is the one tool in this repository that can answer "why does the *link* say that?" instead of guessing - which unit was kept and where it landed, how its symbols resolved, whether the map really describes the ELF, which phase printed a diagnostic - and its value grows every time a lane uses ...

## 13. datagap.py / flipcheck.py do not know about the linker's own .init rows: a claim ending at the next symbol's start absorbs the linker's *fill* (8 B of the 768 ...

<!-- tooling-key: tooling-datagap-py -->
**Votes.** 1  |  **Cost.** ~40 min (40 min)

**Status.** open

**Evidence.**

* `worker-init-section-e5b4` - datagap.py / flipcheck.py do not know about the linker's own .init rows: a claim ending at the next symbol's start absorbs the linker's *fill* (8 B of the 768 B target object here), so datagap reports `target-extra .init` and flipcheck reports NOT READY on a unit that is Object(Matching) and 100 % on every symbol ...; cost: 40 min

## 14. A 'callers of' query. tools/units/callees.py answers 'callees of' only; I built a 30-line whole-DOL caller index over build/RMHE08/asm (parse '# 0xADDR..' + ...

<!-- tooling-key: tooling-callees-py -->
**Votes.** 1  |  **Cost.** ~7 s (7 s)

**Status.** open

**Evidence.**

* `recon-d068` - A 'callers of' query. tools/units/callees.py answers 'callees of' only; I built a 30-line whole-DOL caller index over build/RMHE08/asm (parse '# 0xADDR..' + '.fn NAME', then 'bl X' and 'X@ha/@l/@sda21') in 7 s and it carried every xref in this dossier. It should be a tool.; cost: 7 s

## 15. build/RMHE08/asm is stale relative to symbols.txt: a renamed callee still prints its OLD label, so grep-ing the asm for a new name silently returns nothing ...

<!-- tooling-key: tooling-build-rmhe08-asm-is-stale-relative -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `recon-d068` - build/RMHE08/asm is stale relative to symbols.txt: a renamed callee still prints its OLD label, so grep-ing the asm for a new name silently returns nothing. Either regenerate the dump when the map changes or make the asm emit addresses only.

## 16. flipcheck.py reports READY for a unit whose flip cannot link: it checks the claim against our own object and the target object's bytes, but never asks whether ...

<!-- tooling-key: tooling-flipcheck-py -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `resfile-flip` - flipcheck.py reports READY for a unit whose flip cannot link: it checks the claim against our own object and the target object's bytes, but never asks whether any OTHER linked object references a symbol only the target object defines. Measured: g3d/g3d_resfile READY (3 sections match, no row-36 risk) and `ninja ...

## 17. GAP - no tool reads a vtable out of the DOL and lists its slots with their owners. vtableaudit answers only owned-but-unemitted, so the 114-slot census and ...

<!-- tooling-key: tooling-gap -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `worker/network-pat-class-4f7c` - GAP - no tool reads a vtable out of the DOL and lists its slots with their owners. vtableaudit answers only owned-but-unemitted, so the 114-slot census and the 62-slot work list were produced by a hand-written .data relocation diff twice in two sessions; a `vtableaudit --at <addr>` would answer the whole of priority ...

## 18. MEASUREMENT: `tools/objdiff/symdiff.py -u <unit> <symbol>` is the fast loop (per-row before/after without regenerating the whole report), but the unit-level ...

<!-- tooling-key: tooling-symdiff-py -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `worker/ui-cockpit-quest-8c20` - MEASUREMENT: `tools/objdiff/symdiff.py -u <unit> <symbol>` is the fast loop (per-row before/after without regenerating the whole report), but the unit-level number only exists in `build/RMHE08/report.json`, so the official metric costs a full report regeneration. A `symdiff`-style one-shot unit total would remove ...

## 19. MERGE LANE (second main move) - the cheap discriminator that answers 'is this landing mine to merge or main's own content?' is the include closure, not the ...

<!-- tooling-key: tooling-merge-lane-second-main -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `worker/ui-hud-layout-b64e` - MERGE LANE (second main move) - the cheap discriminator that answers 'is this landing mine to merge or main's own content?' is the include closure, not the score: this landing changed six files and only symbols.txt overlapped, and the row-count assertion (65693 == main's) plus the rename-pair set check (33 applied, 0 ...

## 20. MERGE LANE - main advanced DURING the merge, and the first commit message mis-attributes it (correction here, because a merge commit cannot be amended). At ...

<!-- tooling-key: tooling-agents-md -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `worker/ui-hud-layout-b64e` - MERGE LANE - main advanced DURING the merge, and the first commit message mis-attributes it (correction here, because a merge commit cannot be amended). At `git merge main` time main's tip was d99bf76d7, whose committed CLAUDE.md / docs/matching.md / references/playbook.md legitimately did NOT yet carry playbook ...

## 21. RENAMES: 38 rows renamed through tools/symbols/symedit.py with the referrer sweep done by a script over src/ + include/. The sweep must NOT be a blind token ...

<!-- tooling-key: tooling-symedit-py -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `worker/ui-cockpit-quest-8c20` - RENAMES: 38 rows renamed through tools/symbols/symedit.py with the referrer sweep done by a script over src/ + include/. The sweep must NOT be a blind token replace: `fn_802EBED8` (now `quest_marker_draw`) is ALSO a FILE name (`src/hud/fn_802EBED8.cpp` (now `hud/cockpit_quest.cpp`), `include/hud/fn_802EBED8.h` (now `hud/cockpit_quest.h`)), so the first pass rewrote 24 `#include ...

## 22. STYLELINT: `--diff` compares per-(rule,file) FINDING COUNTS, so a lane that writes bodies pays for every `fn_` identifier it defines or calls (each definition ...

<!-- tooling-key: tooling-stylelint -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `worker/ui-cockpit-quest-8c20` - STYLELINT: `--diff` compares per-(rule,file) FINDING COUNTS, so a lane that writes bodies pays for every `fn_` identifier it defines or calls (each definition and each call site is a finding). Nothing in the tool reports which of the added findings are new *symbols* rather than new call sites of already-counted ...

## 23. The same reader settles 'is this range a TU's or the linker's?' - a first-class rule-12 question - in one command: mwlink_debugger.py trace <unit that ...

<!-- tooling-key: tooling-mwlink-debugger-py -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `worker-init-section-e5b4` - The same reader settles 'is this range a TU's or the linker's?' - a first-class rule-12 question - in one command: mwlink_debugger.py trace <unit that references it> names the input file per symbol (`Linker Generated Symbol File` here, as it does for _stack_addr/_SDA_BASE_). Worth one line in the rule-12/Data ...

## 24. the schema row itself invited the second defect: the brief renders CONFIG_REQUEST_SCHEMA, and there is no kind for 'another unit's unrenamed symbol blocks ...

<!-- tooling-key: tooling-the-schema-row-itself -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `worker/ui-hud-layout-b64e` - the schema row itself invited the second defect: the brief renders CONFIG_REQUEST_SCHEMA, and there is no kind for 'another unit's unrenamed symbol blocks me'. The conformant shape is a `shared-file` item naming the owner's source file (what the register keys on), which is what this outbox now carries - worth stating ...

## 25. There is no supported way for a lane to patch a build input the way this fix needs (a post-compile symbol rename/globalise on the MWCC object), so the ...

<!-- tooling-key: tooling-objsym-py -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `resfile-flip` - There is no supported way for a lane to patch a build input the way this fix needs (a post-compile symbol rename/globalise on the MWCC object), so the measurement could only be produced by hand: objcopy --redefine-sym + a byte edit of the .symtab st_info, then a manual mwldeppc invocation against ...

## 26. this outbox uses `filed`/`what`/`blocks`, which NO tool reads: tools/units/backlog.py builds the register from `config_requests` (kind `range` needs ...

<!-- tooling-key: tooling-backlog-py -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `quest-quest-entry-2a09` - this outbox uses `filed`/`what`/`blocks`, which NO tool reads: tools/units/backlog.py builds the register from `config_requests` (kind `range` needs section+start+end, and tools/units/handoff.py holds the one schema) and 305 of 314 outboxes use it. So the .data item filed here never reached the backlog register - it ...

## 27. TOOL BUG - tools/objdiff/unitscore.py crashes on a unit the report gives no `matched_code` (`summary_line`: TypeError: unsupported operand type(s) for * ...

<!-- tooling-key: tooling-unitscore-py -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `worker/network-pat-class-4f7c` - TOOL BUG - tools/objdiff/unitscore.py crashes on a unit the report gives no `matched_code` (`summary_line`: TypeError: unsupported operand type(s) for *: 'float' and 'NoneType'), which is exactly this unit's shape (one 93 % fuzzy function). `or 0` beside matched_code, as total_code already has, fixes it.

## 28. TOOL BUG - vtableaudit --diff has no rename mapping, so a unit rename reads as an ADDED rule-10 violation: key `run:<unit>:<section>:<address>` ...

<!-- tooling-key: tooling-vtableaudit-py -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `worker/network-pat-class-4f7c` - TOOL BUG - vtableaudit --diff has no rename mapping, so a unit rename reads as an ADDED rule-10 violation: key `run:<unit>:<section>:<address>` (tools/units/vtableaudit.py:928, `violation_keys`). Seven ADDED keys for one rename, same addresses; the lint handles the same rename via `git diff -M`. It blocks this ...

## 29. TOOL HALF - a request whose kind is not a schema kind is triaged as a file that does not exist. This outbox used to carry a `kind: naming` entry ...

<!-- tooling-key: tooling-backlog-py-3 -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `worker/ui-hud-layout-b64e` - TOOL HALF - a request whose kind is not a schema kind is triaged as a file that does not exist. This outbox used to carry a `kind: naming` entry; `_add_request`'s else branch does `target = norm_file(file or target or what or kind)`, so the bare kind name `naming` becomes the target, and `backlog.py triage` then ...

## 30. TOOL HALF - this outbox's own two requests were registered CONTENT-FREE, and one swallowed another lane's finding. tools/units/backlog.py `_add_request`'s ...

<!-- tooling-key: tooling-backlog-py-2 -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `worker/ui-hud-layout-b64e` - TOOL HALF - this outbox's own two requests were registered CONTENT-FREE, and one swallowed another lane's finding. tools/units/backlog.py `_add_request`'s `range` branch reads only section/start/end/evidence, so a request filed as a `range` with its content in `why` becomes the item `range-redraw-dcf4ab` in ...

## 31. tools/units/recompile.py refuses `.c`/`.cpp` mismatches for this unit, so every measurement here is `ninja build/RMHE08/src/quest/quest_entry.o` + ...

<!-- tooling-key: tooling-recompile-py -->
**Votes.** 1  |  **Cost.** -

**Status.** open

**Evidence.**

* `quest-quest-entry-2a09` - tools/units/recompile.py refuses `.c`/`.cpp` mismatches for this unit, so every measurement here is `ninja build/RMHE08/src/quest/quest_entry.o` + `tools/objdiff/symdiff.py -u quest/quest_entry <symbol>`. The 17.32505 figure is the report row from `ninja build/RMHE08/report.json`.
