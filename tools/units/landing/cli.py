"""Verify or commit a measured change in the selected checkout.
Spec: docs/tools/spec/landing.md. CLI: land.py record-base|verify|land."""
from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys

from tools.units.landing import common, gate, state
from tools.units.landing.base import record_base
from tools.units.landing.common import SELF_REPO
from tools.units.landing.flow import land


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--selftest", action="store_true")
    commands = parser.add_subparsers(dest="cmd")
    record = commands.add_parser("record-base", help="record pre-change evidence")
    record.add_argument("--units", help="comma-separated translation units")
    record.add_argument("--json", action="store_true")
    verify = commands.add_parser("verify", help="verify the applied change")
    commit = commands.add_parser("land", help="verify and commit the applied change")
    for cmd in (verify, commit):
        cmd.add_argument("--units", required=True, help="comma-separated units or paths")
        cmd.add_argument("--base", help="revision of the recorded baseline")
        cmd.add_argument("--no-build", action="store_true", help="skip the final baseline refresh")
        cmd.add_argument("--no-selftests", action="store_true")
        for option in ("allow-regression", "allow-rule10", "allow-rule12", "allow-orphan", "unit-rename"):
            cmd.add_argument("--" + option, action="append", default=[])
    verify.add_argument("--dry-run", action="store_true")
    commit.add_argument("--message")
    commit.add_argument("--already-applied", action="store_true")
    args = parser.parse_args()
    if args.selftest:
        return selftest()
    if not args.cmd:
        parser.print_help()
        return 0
    tree = common.worktree_root()
    units = [u.strip() for u in (args.units or "").split(",") if u.strip()]
    if args.cmd == "record-base":
        data = record_base(tree, units)
        print(json.dumps(data, indent=2) if args.json else "base %s (%s)" % (data["base"], data["subject"]))
        return 0
    if not units:
        parser.error("--units needs at least one unit or path")
    state.set_unit_renames(args.unit_rename, units)
    state.set_allow_rule10(args.allow_rule10)
    state.set_allow_rule12(args.allow_rule12)
    state.set_allow_orphan(args.allow_orphan)
    if args.cmd == "verify":
        return gate.verify(tree, units, args.base, args.dry_run, args.no_build,
                           args.allow_regression, no_selftests=args.no_selftests)
    return land(tree, units, args.base, args.no_build, args.allow_regression, subject=args.message,
                already_applied=args.already_applied, no_selftests=args.no_selftests)


#: The gate's tests (`--selftest` forwards to them until WP6 retires the flag).
TESTS = ("tools/tests/units/test_land.py",)


def selftest() -> int:
    """`land.py --selftest`: run the re-homed test modules (`tools/tests/units/test_land.py` and
    `tools/tests/units/landing/`), one subprocess each; the first failure's exit status is the answer."""
    tests = list(TESTS) + sorted(
        "tools/tests/units/landing/" + f for f in os.listdir(os.path.join(SELF_REPO, "tools", "tests", "units", "landing"))
        if f.startswith("test_") and f.endswith(".py"))
    code = 0
    for rel in tests:
        p = subprocess.run([sys.executable, os.path.join(SELF_REPO, *rel.split("/"))])
        code = code or p.returncode
    return code
