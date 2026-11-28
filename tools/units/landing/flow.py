"""Verify and commit exactly the named paths in a disposable checkout.
Spec: docs/tools/spec/landing.md. CLI: none."""
from __future__ import annotations

import contextlib
import os
from pathlib import Path
import subprocess
import sys

from tools.units.landing import candidate, gate
from tools.units.landing.common import changed_status, is_scratch, read_base
from tools.units.landing.message import clear_land_message, land_message_path, message_body_with_subject, message_error
from tools.units.landing.stage import land_stageable
from tools.units.landing.rows.tree import preflight_foreign, preflight_report


def failing_row(problems: list[str]) -> str | None:
    return problems[0].split(" [", 1)[0] if problems else None


def land(main: str, units: list[str], base: str | None, no_build: bool,
         allow_regression: list[str] | None = None, subject: str | None = None,
         already_applied: bool = False, no_selftests: bool = False) -> int:
    """Commit the verified Git tree while preserving the caller's other work."""
    root = Path(main).resolve()
    clear_land_message(main)
    try:
        if message_error(subject):
            raise ValueError(message_error(subject))
        foreign = preflight_foreign(main)
        if foreign:
            raise ValueError(preflight_report(main, foreign))
        head = candidate.git(root, "rev-parse", "HEAD")
        branch = candidate.git(root, "rev-parse", "--symbolic-full-name", "HEAD")
        baseline = read_base(main)
        if (baseline.get("worktree") != os.path.normcase(os.path.realpath(main))
                or baseline.get("base") != head or (base and base != head)):
            raise ValueError("record the pre-change baseline in this checkout at its current HEAD")
        for marker in ("MERGE_HEAD", "CHERRY_PICK_HEAD", "REVERT_HEAD", "rebase-merge", "rebase-apply"):
            if Path(candidate.git(root, "rev-parse", "--path-format=absolute", "--git-path", marker)).exists():
                raise ValueError("finish the Git operation in progress before landing")
        index_tree = candidate.git(root, "write-tree")
        paths = land_stageable(units, changed_status(main), main=main)
        if not paths:
            raise ValueError("no changed path belongs to the named units or paths")
        with candidate.checkout(root, head, paths, baseline) as (dest, tree):
            failures = []
            with contextlib.redirect_stdout(sys.stderr):
                rc = gate.verify(str(dest), units, head, dry_run=False, no_build=no_build,
                                 allow_regression=allow_regression, problems=failures,
                                 no_selftests=no_selftests, message=subject)
            if rc:
                raise ValueError("; ".join(failures) or "the proposed commit failed verification")
            # The gate can generate build output. Refuse changed source or newly visible inputs.
            changed = candidate.git(dest, "diff", "--name-only", tree, "--")
            added = candidate.git(dest, "ls-files", "--others", "--exclude-standard", "-z")
            extras = [p for p in added.split("\0") if p and not is_scratch(p)]
            if changed or extras:
                raise ValueError("verification changed candidate inputs: " + ", ".join(changed.splitlines() + extras))
            msg = Path(land_message_path(str(dest)))
            if subject:
                msg.write_text(message_body_with_subject(msg.read_text(encoding="utf-8"), subject), encoding="utf-8")
            candidate.git(dest, "commit", "-F", str(msg))
            commit = candidate.git(dest, "rev-parse", "HEAD")
            if candidate.git(dest, "rev-parse", "HEAD^{tree}") != tree or candidate.git(dest, "rev-parse", "HEAD^") != head:
                raise ValueError("the commit hook changed the verified tree or parent")
            candidate.publish(root, head, branch, commit, paths, index_tree)
        print("LANDED %s %s" % (commit[:9], ",".join(units)))
        return 0
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        print("REFUSED %s | %s" % (",".join(units), exc))
        return 1
