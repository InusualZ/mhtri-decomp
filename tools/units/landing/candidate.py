"""Materialize the named Git tree for verification and publish only its verified commit.
Spec: docs/tools/spec/landing.md. CLI: none."""
from __future__ import annotations

import contextlib
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

from tools.lib import worktree
from tools.units.landing.common import BASE_FILE


def git(root, *args, paths=None, index=None, data=None):
    env = dict(os.environ, GIT_LITERAL_PATHSPECS="1")
    if index is not None:
        env["GIT_INDEX_FILE"] = str(index)
    if paths is not None:
        if not paths:
            raise ValueError("empty commit path list")
        args = (*args, "--pathspec-from-file=-", "--pathspec-file-nul")
        data = "".join(p + "\0" for p in paths)
    p = subprocess.run(["git", *args], cwd=root, env=env, input=data, capture_output=True,
                       encoding="utf-8", errors="strict")
    if p.returncode:
        raise ValueError(p.stderr.strip() or p.stdout.strip() or "git %s failed" % args[0])
    return p.stdout.rstrip("\n")


def configure(main, candidate):
    """Recreate the selected graph, resolving external tool paths against the original checkout."""
    manifest = main / "build.ninja"
    if not manifest.exists() or not (candidate / "configure.py").exists():
        return
    # Ninja's generator writes the argument vector as one continued variable. Use the original
    # argv when available so quoted paths, including Windows paths with spaces, round-trip.
    text = re.sub(r"\$\r?\n[ \t]*", "", manifest.read_text(encoding="utf-8"))
    argv = re.search(r"^# configure argv: (.*)$", text, re.M)
    fallback = re.search(r"^configure_args = (.*)$", text, re.M)
    args = json.loads(argv.group(1)) if argv else (fallback.group(1).split() if fallback else [])
    defaults = {"--compilers": "compilers", "--binutils": "binutils", "--dtk": "tools/dtk",
                "--objdiff": "tools/objdiff-cli", "--sjiswrap": "tools/sjiswrap"}
    if os.name == "nt":
        for option in ("--dtk", "--objdiff", "--sjiswrap"):
            defaults[option] += ".exe"
    for i, arg in enumerate(args):
        key, sep, value = arg.partition("=")
        if key == "--build-dir" and (value if sep else args[i + 1]) != "build":
            raise ValueError("the landing verifier requires the build/ output directory")
        if key in (*defaults, "--ninja", "--wrapper"):
            absolute = str((main / (value if sep else args[i + 1])).resolve())
            if sep:
                args[i] = key + "=" + absolute
            else:
                args[i + 1] = absolute
    for key, rel in defaults.items():
        path = main / "build" / rel
        if path.exists() and not any(a.partition("=")[0] == key for a in args):
            args.extend([key, str(path)])
    subprocess.run([sys.executable, "configure.py", *args], cwd=candidate, check=True)


def local_path(root: Path, rel: str) -> Path:
    path = root / rel
    if path.resolve() != path:
        raise ValueError("refusing to write through a linked checkout path: %s" % path)
    return path


@contextlib.contextmanager
def checkout(main, head, paths, baseline):
    scratch = local_path(main, ".pi/tmp")
    scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=scratch, prefix="land-") as temp:
        dest = Path(temp) / "tree"
        git(main, "worktree", "add", "--quiet", "--detach", "--no-checkout", str(dest), head)
        try:
            git(dest, "read-tree", head)
            # Stage from the caller's working directory into the disposable index.
            git(main, "--git-dir=" + git(dest, "rev-parse", "--absolute-git-dir"),
                "--work-tree=" + str(main), "add", "-A", paths=paths)
            tree = git(dest, "write-tree")
            git(dest, "checkout-index", "--all", "--force")
            if baseline:
                copy = dict(baseline, worktree=os.path.normcase(os.path.realpath(dest)),
                            original_link=None, dirty_at_base=[])
                path = local_path(dest, BASE_FILE)
                path.parent.mkdir(exist_ok=True)
                path.write_text(json.dumps(copy), encoding="utf-8")
            # Materialize only ignored inputs. Generated code and object files must be built here.
            for rel in ("orig/RMHE08/sys/main.dol", "orig/RMHE08/files/mh3.sel"):
                if (main / rel).is_file():
                    out = local_path(dest, rel)
                    out.parent.mkdir(exist_ok=True, parents=True)
                    if not out.exists():
                        shutil.copyfile(main / rel, out)
            submodule = main / "tools/m2c"
            if (submodule / "m2c.py").is_file():
                # Only committed contents of the registered submodule belong to the candidate.
                git(dest, "-c", "protocol.file.allow=always", "-c", "submodule.tools/m2c.url=" + str(submodule),
                    "submodule", "update", "--init", "--", "tools/m2c")
            if baseline.get("report_sha256"):
                raw = (main / ".pi/land-report.json").read_bytes()
                if hashlib.sha256(raw).hexdigest() != baseline["report_sha256"]:
                    raise ValueError("the recorded report changed; record the pre-change baseline again")
                report = local_path(dest, "build/RMHE08/baseline.json")
                report.parent.mkdir(parents=True, exist_ok=True)
                report.write_bytes(raw)
            configure(main, dest)
            yield dest, tree
        finally:
            worktree.unlink_reparse_points(str(dest))
            git(main, "worktree", "remove", "--force", str(dest))


def index_path(main):
    return Path(git(main, "rev-parse", "--path-format=absolute", "--git-path", "index"))


def publish(main, head, branch, commit, paths, before_index):
    """Preserve unrelated index entries and move the ref only if the measured parent is still current."""
    index = index_path(main)
    lock = Path(str(index) + ".lock")
    with lock.open("xb"):
        pass
    moved = False
    try:
        if git(main, "rev-parse", "--symbolic-full-name", "HEAD") != branch:
            raise ValueError("the selected branch changed during verification")
        shutil.copyfile(index, lock)
        if git(main, "write-tree", index=lock) != before_index:
            raise ValueError("the Git index changed during verification; retry with the current index")
        git(main, "reset", "-q", commit, paths=paths, index=lock)
        git(main, "update-ref", "-m", "land: verified scoped change", branch, commit, head)
        moved = True
        try:
            os.replace(lock, index)
        except OSError as exc:
            raise ValueError(f"commit {commit} landed; the prepared index is at {lock}: {exc}") from exc
    finally:
        if not moved:
            lock.unlink(missing_ok=True)
