"""The tree rows: ground truth, the batch base, the batch-path guard and scratch, conflict markers, branch guards.
Spec: docs/tools/spec/landing.md. CLI: none (a module of the `land.py` gate)."""
from __future__ import annotations

import os
import subprocess
import sys

import tools.git.prepcommit as pc
from tools.lib.git import Git
from tools.units.landing import common
from tools.units.landing.common import (Batch, KIND_BOOKKEEPING, changed_paths, changed_status, git, outside_batch,
    scratch_paths)


def conflict_marker_files(main: str, paths: list[str]) -> list[tuple[str, int, str]]:
    """The batch's own files that carry a git conflict marker, as `(path, line, marker)`.

    A committed conflict marker is the cheapest defect to catch and one of the more expensive ones to find
    late: the build reports it as a syntax error in whichever file carries it, so a full compile buys one
    line's worth of news, and the marker survives review because it looks like ordinary text.  Only the two
    markers a conflict writes are looked for - `=======` on its own is a legal banner comment, so a file
    full of those is not evidence of anything.
    """
    found: list[tuple[str, int, str]] = []
    for rel in paths:
        path = os.path.join(main, rel)
        if not os.path.isfile(path):
            continue
        try:
            with open(path, "r", encoding="utf-8", errors="replace") as fh:
                for number, line in enumerate(fh, 1):
                    head = line.lstrip()
                    for marker in ("<<<<<<<", ">>>>>>>"):
                        if head.startswith(marker + " ") or head.rstrip() == marker:
                            found.append((rel, number, marker))
        except OSError:
            continue
    return found


def _exists_at(main: str, base: str | None, entry: str) -> bool:
    """True when `entry` is a file or directory in `base`'s tree (`git cat-file -e <base>:<entry>`)."""
    if not base:
        return False
    try:
        return subprocess.run(["git", "cat-file", "-e", "%s:%s" % (base, entry)], cwd=main,
                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0
    except OSError:
        return False


def is_batch_path(main: str, entry: str, base: str | None = None) -> bool:
    """True when a `--units` entry names a repo PATH the batch stages, not a translation unit.

    A unit is named at an extensionless path (`<module>/<name>`, or `src/<module>/<name>` - `norm_unit`
    strips the source extension) whose source file is `<name>.c`/`.cpp`, so the bare name is **not** a file
    in the tree.  Three signals therefore say "path": the entry still carries a file extension, the tree
    has something at that exact path - which `.gitignore`, `LICENSE`, `Makefile` and a directory like `docs`
    do, and a unit never does - or the batch BASE's tree has it.  The last is for a batch that DELETES (or
    renames away) an extension-less file such as `tools/git/hooks/post-commit`: the gate runs after the
    apply, where the file no longer exists, so the tree test alone read it as a unit and demanded an
    `Object(...)` line and an outbox for it (2026-09-28, the hook removal).
    """
    if os.path.splitext(entry)[1]:
        return True
    if os.path.exists(os.path.join(main, entry)):
        return True
    # A source-looking file OUTSIDE `src/` (a playbook demo `docs/matching/043-x.cpp`, a fixture) is a path too:
    # `norm_unit` strips its `.cpp` before it reaches here, but a unit's source always lives under `src/`.
    if not entry.startswith("src/"):
        for ext in (".cpp", ".cp", ".c"):
            if os.path.isfile(os.path.join(main, entry + ext)) or _exists_at(main, base, entry + ext):
                return True
    return _exists_at(main, base, entry)


def unit_rows(main: str, units: list[str], base: str | None = None) -> list[str]:
    """The unit-shaped subset of a `--units` list: translation units, not paths the batch stages.

    `is_batch_path` draws the line for every unit-shaped gate row (outbox, branch, registration, compile,
    target drift), so this is the one place that decision is made.  The outbox row used to run over the raw
    `--units` list instead, so a batch whose `--units` named a HEADER
    (`include/Network/network_state.h`) had `outbox_units` look for that path as if it were a unit and demand
    `residual`/`flags_probed` from a non-unit record - a BOOKKEEPING refusal while every real gate row passed
    (2026-09-28, cost one round-trip and was landed with `--no-outbox`).
    """
    return [u for u in units if not is_batch_path(main, u, base)]


def scratch_note(paths: list[str]) -> str:
    """The line that NAMES tolerated scratch - a tolerated path is never silently dropped."""
    noun = "path" if len(paths) == 1 else "paths"
    return ("NOTE: %d tool scratch %s outside this batch - named here, never staged, never a refusal: %s"
            % (len(paths), noun, ", ".join(paths)))


# A foreign path whose *name* looks like a lane's scratch names the likely cause, so the pre-flight's report
# is actionable the moment it is printed - not after a 5-minute build.  A lane launched with its cwd set to
# MAIN leaves exactly these behind (`.tmp-mwcc/upstream/` was the 2026-09-27 case).
LANE_SCRATCH_MARKERS = (".tmp-", ".ws-", "tmp-")


def likely_cause(path: str, main: str | None = None) -> str | None:
    """A named cause for a foreign path that looks like lane scratch - `None` when the name says nothing.

    Deliberately name-based and conservative: this only *suggests* a cause in the pre-flight report, it never
    changes the verdict.  What it names is the failure this lane exists for - a lane launched in MAIN rather
    than in its slot.  A refused `config.yml` (with `main`) names the hook's own reason.
    """
    if main is not None and path == common.CONFIG_PATH:
        return ("config.yml may change only in block_relocations/add_relocations: %s"
                % common.config_verdict(main)["reason"])
    parts = path.replace("\\", "/").split("/")
    if any(p.startswith(m) for p in parts for m in LANE_SCRATCH_MARKERS):
        return "temporary output in the checkout; inspect its contents before committing"
    if "upstream" in parts:
        return "an upstream checkout is present in the working tree"
    return None


def preflight_foreign(main: str) -> list[dict]:
    """Foreign paths already in `main` **before** the build, each with a likely cause.  Read-only.

    The same information the post-build refusal prints (`land`'s `paths outside the batch appeared during the
    build`), delivered *before* the expensive work: a refusal that arrives after a 5-minute build is the same
    information, late.  It does not change the verdict - a path that appears during the build is still refused
    afterwards - it just makes the common case (a foreign path already there) cost a second, not minutes.
    """
    rows = changed_status(main)
    outside = outside_batch([path for _code, path in rows], main=main)
    scratch = set(scratch_paths(outside))
    recorded = common.read_base(main)
    covered = common.original_link_paths(main, recorded)
    if recorded.get("original_link") and not covered:
        outside.append("orig/RMHE08")
    return [{"path": p, "cause": likely_cause(p, main)} for p in dict.fromkeys(outside)
            if p not in scratch and p not in covered]


def preflight_report(main: str, foreign: list[dict] | None = None) -> str | None:
    """The pre-flight report line(s), or `None` when the tree already holds no foreign path."""
    foreign = preflight_foreign(main) if foreign is None else foreign
    if not foreign:
        return None
    lines = ["PRE-FLIGHT | %d path(s) outside this batch are already in %s BEFORE the build:"
             % (len(foreign), main)]
    for row in foreign:
        lines.append("  %s%s" % (row["path"], "  <- %s" % row["cause"] if row["cause"] else ""))
    lines.append("  the post-build gate would refuse these too; review their scope before continuing")
    return "\n".join(lines)


# --- the rows -------------------------------------------------------------------------------------------------

def ground_truth_row(b: Batch) -> None:
    """1. `build.sha1` still states the original DOL's hash (`prepcommit.ground_truth_error`), read in the tree
    the gate judges (`b.main`), not in the tree the tool's code happens to live in."""
    truth = pc.ground_truth_error(os.path.join(b.main, pc.ORIGINAL_DOL),
                                  os.path.join(b.main, "config", "RMHE08", "build.sha1"))
    b.check("ground truth (build.sha1 == the DOL's hash)", not truth, "; ".join(truth))


def base_row(b: Batch) -> None:
    """2. main has not moved since the batch base, and a base was recorded at all (BOOKKEEPING)."""
    head = git(["rev-parse", "HEAD"], b.main).strip()
    checkout = os.path.normcase(os.path.realpath(b.main))
    if b.base and (b.recorded.get("worktree") != checkout or b.recorded.get("base") != b.base):
        b.check("baseline belongs to this checkout and revision", False,
                "snapshot for %s at %s, expected %s at %s"
                % (b.recorded.get("worktree"), b.recorded.get("base"), b.main, b.base),
                kind=KIND_BOOKKEEPING,
                remedy="record the baseline in this checkout before applying the change")
        return
    if b.base:
        matches = head == b.base
        if not matches and b.extra.get("comparison_base") == b.base:
            matches = common.run(["git", "merge-base", "--is-ancestor", b.base, head], b.main).returncode == 0
        b.check("checkout matches the selected baseline", matches,
                "HEAD %s differs from recorded base %s" % (head[:8], b.base[:8]),
                info="base %s in %s" % (b.base[:8], b.main), kind=KIND_BOOKKEEPING,
                remedy="select the recorded ancestor explicitly for committed changes")
    else:
        b.check("batch base recorded", False, "no base: run `land.py record-base` when the batch opens",
                kind=KIND_BOOKKEEPING,
                remedy="run `python tools/units/land.py record-base` when the batch opens, then re-run the "
                       "landing")


def paths_row(b: Batch) -> None:
    """3. every changed path belongs to a batch; tool scratch is tolerated, named and left in place."""
    rows = common.verification_status(b.main, b.extra.get("comparison_base"))
    b.paths = [path for _, path in rows]
    bad = outside_batch(b.paths, main=b.main, base=b.base or "HEAD")
    b.scratch = scratch_paths(bad)
    covered = common.original_link_paths(b.main, b.recorded)
    bad = [p for p in bad if p not in b.scratch and p not in covered]
    if b.recorded.get("original_link") and not covered:
        bad.append("orig/RMHE08 (recorded input link changed)")
    if b.scratch:
        # tolerated, but NAMED: the guard's intent is a loud refusal for foreign work, and a path it refuses
        # must never have been staged by this gate - so tolerated scratch is reported, not swallowed.
        print(scratch_note(b.scratch), file=sys.stderr)
        staged = set(git(["diff", "--cached", "--name-only"], b.main).splitlines())
        for path in sorted(staged.intersection(b.scratch)):
            print("scratch already staged: " + path, file=sys.stderr)
    retired = sorted(set(common.retired_paths(b.main)) | {p for status, p in rows
                     if p.startswith(common.RETIRED_PREFIXES) and status != "D" and os.path.exists(os.path.join(b.main, p))})
    why = []
    if bad:
        why.append("not allowed in a batch: %s" % ", ".join(bad))
    if retired:
        why.append("added under a retired root (include/ is gone - a header lives beside its source under src/, "
                   "owner's ruling 2026-10-05): %s" % ", ".join(retired))
    b.check("every changed path belongs to a batch", not bad and not retired, "; ".join(why),
            info=("tool scratch present: %s" % ", ".join(b.scratch)) if b.scratch else "")


def conflict_marker_row(b: Batch) -> None:
    """3b. no batch file carries a git conflict marker (scoped to the batch's own stageable files)."""
    outside = set(outside_batch(b.paths, main=b.main, base=b.base or "HEAD"))
    markers = conflict_marker_files(b.main, [p for p in b.paths if p not in outside and not common.is_scratch(p)])
    b.check("no batch file carries a git conflict marker", not markers,
            "; ".join("%s:%d %s" % (p, n, m) for p, n, m in markers[:6]),
            remedy="resolve the conflict in that file and re-commit it - a marker is not source, and the build "
                   "only reports it as a syntax error, in a file that need not be the one the merge touched")


def report_base_row(b: Batch) -> None:
    """2b. the base's `report.json` was rebuilt at `record-base` (`base.rebuild_report`) without failing and without
    changing the tree (BOOKKEEPING). No row when it was, or when the base predates the rebuild (WP4)."""
    if b.recorded.get("worktree") and "targets_before" not in b.recorded:
        b.check("baseline contains split-target fingerprints", False, "snapshot predates target fingerprints",
                kind=KIND_BOOKKEEPING, remedy="run record-base in the pre-change checkout")
        return
    built = b.recorded.get("report_build")
    if b.unit_units and b.base and not built and not b.recorded.get("report"):
        b.check("pre-change scores were recorded", False, "the recorded baseline has no measured report",
                kind=KIND_BOOKKEEPING, remedy="configure and build the pre-change checkout, then record its baseline")
        return
    if not built or (built.get("returncode") == 0 and not built.get("dirtied")):
        return
    why = ("`ninja build/RMHE08/report.json` exited %d: %s" % (built.get("returncode"), built.get("detail", ""))
           if built.get("returncode") != 0 else
           "the rebuild changed tracked or untracked paths: %s" % ", ".join(built.get("dirtied", [])[:6]))
    b.check("the batch base's report.json was rebuilt at record-base", False, why, kind=KIND_BOOKKEEPING,
            remedy="make `ninja build/RMHE08/report.json` succeed on MAIN at the base (and leave the tree clean), "
                   "then re-run the landing - it re-records the base; a base whose scores are not its own tree's "
                   "judges the batch against the wrong numbers")
