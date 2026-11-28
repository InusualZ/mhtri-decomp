# Landing implementation

The [command guide](land.md) describes direct verification. The CLI resolves the current checkout, `base.py` snapshots its evidence, `gate.py` evaluates the checks in `rows/`, and `flow.py` handles the optional scoped commit through `candidate.py`, which materializes the named Git tree, checks the verified commit and publishes it with a guarded ref update.
