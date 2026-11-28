# Monster Hunter Tri project instructions

The project reconstructs the Wii USA release, `RMHE08`. Success means that the linked DOL matches the original byte for byte, including relocations and section layout. Choose the scope, branch and checkout to suit the task. Consult the [setup and build instructions](README.md) and the [tool inventory](docs/tools.md).

## Project rules

- Treat `orig/RMHE08/` as read-only, including when it is a link. The original `sys/main.dol` has SHA-1 `bf4850739478caaedfe675949eb7c28595a7fde9`. Preserve the pinned hash, original inputs and build-output ignores. Never run a repository-wide clean.
- Keep scratch under the checkout's `.pi/tmp/`. Use native paths. Preserve other people's changes and files outside the checkout.
- Leave changes for review unless the owner authorizes a commit. The former campaign's standing grant applied to that campaign. Never push or rewrite history. The project remote is `InusualZ/mhtri-decomp`.
- Change compiler settings only with concrete code-generation evidence. Apply proven flags at the library level and record the instruction or size evidence in the unit header. Preserve pinned tool versions.
- Work from the retail binary and permitted references. The shared Ghidra project and memory dump provide read-only leads. Verify names, signatures and layout against the binary, legitimate SDK evidence or measurement. The owner forbids leaked SDK source. See the [analysis notes](docs/memory-dump.md) and [owner rulings](docs/pipeline.md).
- Inspect narrowly scoped rows in the symbol map. Use `python tools/symbols/symedit.py rename OLD NEW --dry-run` before applying a rename. Update the definition and its references together and check ownership and dependents.
- Follow the fifteen [type, ownership and naming rules in section 6.5](docs/plan.md). Put evidence in the unit header under RANGE, FLAGS, NAMES, RESIDUALS and SHAPES as applicable. Keep function comments brief and descriptive. Use UTF-8 and LF.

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

## Commits

Use an imperative subject in the form `<category>: <message>`, with at most 120 characters in the message. Categories follow the affected area, such as `game/<module>`, `tools/<area>`, `config/<what>`, `docs/<topic>`, `agents/policy` and `repo/<area>`. An optional body lists structural changes and measurements. Keep generated churn separate and commit only the reviewed scope. Check subjects with `python tools/git/commitlint.py --message "<subject>"`.
