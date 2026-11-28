"""Exercise a 3,000-path scoped commit and preserve the caller's index on a publication race."""
import sys, pathlib; sys.path.insert(0, str(next(p for p in pathlib.Path(__file__).resolve().parents if (p / "tools" / "__init__.py").is_file())))
import os
import unittest.mock as mock

from tools.lib import proc, testing
from tools.tests.units.landing.test_gate_golden import BULK_N, Scenario, capture, git

TIER = "fixture"

BULK = Scenario("layout-bulk", "bulk", ["configure.py", "include/Bulk", "src/Bulk"])


def _via_land(main, units, base, dry_run=False, no_build=False, allow_regression=None, no_selftests=False, **_kw):
    from tools.units.landing import candidate, flow
    # The small fixture has stub compiler commands and an empty ninja graph.
    def configure_fixture(source, dest):
        import shutil
        shutil.copytree(source / "build", dest / "build", dirs_exist_ok=True)
        (dest / "build.ninja").touch()
    with mock.patch.object(candidate, "configure", configure_fixture):
        return flow.land(main, units, base, no_build, allow_regression, no_selftests=no_selftests)


def _count(paths, prefix):
    return sum(1 for p in paths if p.startswith(prefix))


def test_long_path_batch_lands(c):
    """1,500 renames (3,000 pathspec entries) land: one commit holding every new path and no old one."""
    with testing.temp_dir() as root, testing.argv_limit() as limit:
        got = capture(_via_land, BULK, root=root)
        tree = git(root, "ls-tree", "-r", "--name-only", "HEAD").split()
        status = git(root, "status", "--porcelain", "--untracked-files=all", "--", "src", "include").split("\n")
    c.check("the long-path batch lands (exit 0)", got["exit"], 0)
    c.check("... every gate row passed", sorted({r[1] for r in got["rows"] or []}), ["PASS"])
    c.check("... the commit holds all %d new paths" % BULK_N, _count(tree, "src/Bulk/"), BULK_N)
    c.check("... and none of the old ones", _count(tree, "include/Bulk/"), 0)
    c.check("... the batch is fully committed", [s for s in status if s.strip()], [])
    c.check("... no launch was refused by the simulated limit", limit.refused, [])


def test_failed_publication_preserves_index_and_head(c):
    from tools.units.landing import candidate
    with testing.temp_dir() as root:
        fx = testing.GitFixture(root).init()
        fx.commit({"src/u.c": "base\n", "docs/work.md": "base\n"}, "base")
        head = git(root, "rev-parse", "HEAD").strip()
        branch = git(root, "rev-parse", "--symbolic-full-name", "HEAD").strip()
        before = git(root, "write-tree").strip()
        pathlib.Path(root, "docs/work.md").write_text("another staged edit\n", encoding="utf-8")
        git(root, "add", "docs/work.md")
        c.raises("concurrent staging refuses publication", ValueError, candidate.publish,
                 pathlib.Path(root), head, branch, head, ["src/u.c"], before)
        c.check("the index is intact", git(root, "diff", "--cached", "--name-only").strip(), "docs/work.md")
        c.check("HEAD is intact", git(root, "rev-parse", "HEAD").strip(), head)


def test_commit_pathspec_leaves_an_unrelated_staged_file(c):
    """Over the argv budget the commit still commits ONLY the batch's paths: an unrelated staged file stays staged."""
    from tools.units.landing import stage
    with testing.temp_dir() as root:
        fx = testing.GitFixture(root).init()
        names = ["src/Net/file_%03d.cpp" % i for i in range(40)]
        fx.commit({n: "base\n" for n in names + ["tools/units/other.py"]}, "base")
        for n in names + ["tools/units/other.py"]:
            with open(os.path.join(root, *n.split("/")), "w", encoding="utf-8", newline="\n") as fh:
                fh.write("edit\n")
        git(root, "add", "--", "tools/units/other.py")
        msg = os.path.join(root, ".git", "land_msg.txt")
        with open(msg, "w", encoding="utf-8") as fh:
            fh.write("game/net: the batch\n")
        with mock.patch.object(proc, "ARGV_BUDGET", 100):
            stage.stage_batch(root, names)
            p = stage.commit_pathspec(root, msg, names)
        c.check("the stdin pathspec commit succeeds", p.returncode, 0)
        c.check("... it read the pathspec from stdin", "--pathspec-file-nul" in p.args, True)
        c.check("... every batch path is committed", git(root, "diff", "--name-only", "HEAD~1", "HEAD").split(), names)
        c.check("... the unrelated staged file is NOT committed", git(root, "show", "HEAD:tools/units/other.py"),
                "base\n")
        c.check("... and is still staged", git(root, "diff", "--cached", "--name-only").split(),
                ["tools/units/other.py"])


if __name__ == "__main__":
    raise SystemExit(testing.run(globals()))
