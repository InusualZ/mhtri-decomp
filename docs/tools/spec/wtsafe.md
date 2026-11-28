# Worktree integrity and seeding

Use `python tools/units/wtsafe.py --check` to compare the primary checkout's original inputs with the hashes in `config/RMHE08/config.yml`. A missing or changed input returns exit status 1.

From a second checkout, `python tools/units/wtsafe.py --seed-from <source-checkout>` copies the missing build tools, original DOL and selector files, and available m2c files. Add `--with-objects` to copy split objects and generated split metadata. Existing files are kept. The command reports any inputs missing from the source checkout.

The separate `--unlink DIR` operation removes junctions and symbolic links under the named directory. The [worktree library](lib-worktree.md) also provides junction-aware removal for callers that manage disposable worktrees.
