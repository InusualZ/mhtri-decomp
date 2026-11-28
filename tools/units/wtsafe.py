"""Remove a worktree without letting a junction reach outside it, and prove `orig/` survived (`lib.worktree`).
Spec: docs/tools/spec/wtsafe.md. CLI: python tools/units/wtsafe.py [--check] [--unlink DIR];
tests: tools/tests/units/test_wtsafe.py."""
from __future__ import annotations
import sys, pathlib; sys.path.insert(0, str(next(p for p in pathlib.Path(__file__).resolve().parents if (p / "tools" / "__init__.py").is_file())))

import os

from tools.lib import cli
from tools.lib import repo as librepo
from tools.lib import worktree
from tools.lib.worktree import is_reparse_point, sha1, unlink_reparse_points  # noqa: F401  (the old names)

TOOL = cli.Tool("wtsafe", "docs/tools/spec/wtsafe.md", description=(__doc__ or "").splitlines()[0], common=())
REPO = str(librepo.PACKAGED_ROOT)
CONFIG = os.path.join("config", "RMHE08", "config.yml")
_make_junction = worktree.make_junction


def main_worktree(start: str | None = None) -> str:
    """MAIN as git sees it from `start` (default: this file's tree) - the tree whose `orig/` is pinned."""
    return worktree.main_worktree(start or os.path.dirname(os.path.abspath(__file__)), fallback=REPO)


def remove_worktree(path: str, repo: str | None = None) -> list[str]:
    return worktree.remove_worktree(path, repo)


def ground_truth(repo: str | None = None) -> dict[str, str]:
    return librepo.ground_truth(repo or main_worktree())


def verify_orig(repo: str | None = None, want: dict[str, str] | None = None) -> list[tuple[str, str, str]]:
    return worktree.verify_orig(repo or main_worktree(), want)


def snapshot(repo: str | None = None) -> str:
    return worktree.snapshot(repo or main_worktree())


def main() -> int:
    ap = TOOL.parser()
    ap.add_argument("--check", action="store_true", help="verify orig/ against its pinned hashes")
    ap.add_argument("--unlink", metavar="DIR", help="unlink the reparse points under DIR")
    ap.add_argument("--seed-from", metavar="CHECKOUT", help="copy missing build essentials into the current worktree")
    ap.add_argument("--with-objects", action="store_true", help="include split target objects when seeding")
    a = ap.parse_args()
    if a.seed_from:
        src = librepo.worktree_root(a.seed_from)
        dst = librepo.worktree_root()
        for item, count in worktree.seed_essentials(src, dst, a.with_objects).items():
            print("%s: %s" % (item, count))
        return 0
    if a.unlink:
        for p in unlink_reparse_points(a.unlink):
            print("unlinked %s" % p)
        return 0
    main_wt = main_worktree()
    bad = verify_orig(main_wt)
    for rel, want, got in bad:
        print("CHANGED %s want %s got %s" % (rel, want, got))
    print("orig/ (%s): %d pinned file(s), %s" % (main_wt, len(ground_truth(main_wt)), "intact" if not bad else "CHANGED"))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
