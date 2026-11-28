# Verify and commit a scoped change

From the checkout being measured, record a baseline before editing. Name related units together to capture their baseline objects and unresolved references.

```sh
python tools/units/land.py record-base --units hud/example,menu/example
python tools/units/land.py verify --units hud/example,menu/example
```

The snapshot in `.pi/land-base.json` identifies its checkout and revision. For already committed edits, pass the recorded SHA to `verify --base SHA`. The verifier compares that ancestor with the measured checkout. A copied snapshot, an unrelated revision or an implicit baseline whose HEAD has moved fails verification. The verifier checks the original DOL hash, changed paths, conflict markers, map ownership, naming, build and registration, undefined references, data closure, target drift, per-symbol scores and a fresh linked hash. The optional `--dry-run` executes the pre-build checks.

When a commit is authorized, list each unit and its supporting paths. For example, `land --units src/ef/eft043.cpp,src/ef/shared.h` includes those two files. A directory includes its changed descendants. Unrelated staged and unstaged edits stay in the caller's checkout.

The command verifies a disposable Git worktree containing exactly the proposed files on top of the recorded HEAD. A missing dependency fails there. A passing commit advances the caller's branch and updates only the selected index entries. A concurrent index or branch change requires a retry. Named paths use their working copies. The compatibility flag `--already-applied` uses the same explicit scope.

Run `record-base` before editing or rebuilding affected splits. It saves split-object fingerprints and the measured report. A linked `orig/RMHE08` is accepted when its recorded target, input inventory and pinned hashes still match. Older snapshots without split fingerprints must be regenerated at their pre-change revision.
