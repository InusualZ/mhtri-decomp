"""Worktree link handling and original-file integrity checks.
Spec: docs/tools/spec/lib-worktree.md. CLI: none."""
from __future__ import annotations

import hashlib
import os
import shutil
import subprocess

from tools.lib import proc
from tools.lib import repo as librepo


# --- reparse points ----------------------------------------------------------------------------------------------

def is_reparse_point(path: str) -> bool:
    """A junction or symlink - a removal must unlink it, never recurse through it."""
    try:
        st = os.lstat(path)
    except OSError:
        return False
    return os.path.islink(path) or bool(getattr(st, "st_reparse_tag", 0))


def _unlink_one(path: str) -> None:
    """Delete a link itself: `os.rmdir` on a junction removes the reparse point, never the target."""
    try:
        os.rmdir(path)
    except OSError:
        os.unlink(path)


def unlink_reparse_points(root: str) -> list[str]:
    """Delete every junction/symlink at or under `root` as a link (dropped from the walk the moment it is met,
    so nothing is traversed through). Returns what was removed."""
    removed: list[str] = []
    for dirpath, dirnames, filenames in os.walk(root, topdown=True, followlinks=False):
        for name in list(dirnames):
            p = os.path.join(dirpath, name)
            if is_reparse_point(p):
                _unlink_one(p)
                dirnames.remove(name)
                removed.append(p)
        for name in filenames:
            p = os.path.join(dirpath, name)
            if is_reparse_point(p):
                _unlink_one(p)
                removed.append(p)
    return removed


def make_junction(link: str, target: str) -> bool:
    """Point `link` at `target`: a Windows directory junction (`mklink /J`, no admin rights), a directory
    symlink elsewhere. Both paths are absolutised (`mklink` resolves a relative target against its cwd)."""
    link, target = os.path.abspath(link), os.path.abspath(target)
    if os.name == "nt":
        r = proc.run(["cmd", "/c", "mklink", "/J", link, target], cwd=os.path.dirname(link))
        return r.returncode == 0 and os.path.exists(link)
    try:
        os.symlink(target, link, target_is_directory=True)
        return True
    except OSError:
        return False


# --- worktree removal ----------------------------------------------------------------------------------------------

def remove_worktree(path: str, repo: str | None = None) -> list[str]:
    """Unlink the reparse points under `path`, then `git worktree remove --force` it (from `repo`, so the
    removal never depends on a cwd inside the tree being deleted). Returns the links removed; a git failure is
    not raised (the `orig/` snapshot is the caller's proof)."""
    removed = unlink_reparse_points(path)
    subprocess.run(["git", "worktree", "remove", "--force", path], cwd=repo, check=False,
                   stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return removed


# --- the orig/ guard ---------------------------------------------------------------------------------------------

def main_worktree(start: str, fallback: str | None = None) -> str:
    """The primary worktree (the first `git worktree list` entry) seen from `start`; `fallback` (default
    `start`) when git cannot answer. A lane teardown resolves it before removing anything."""
    fallback = os.path.abspath(fallback or start)
    try:
        p = proc.run(["git", "worktree", "list", "--porcelain"], cwd=start)
    except OSError:
        return fallback
    if p.returncode == 0:
        for line in (p.stdout or "").splitlines():
            if line.startswith("worktree "):
                path = line[len("worktree "):].strip()
                return os.path.abspath(path) if path else fallback
    return fallback


def sha1(path: str) -> str:
    h = hashlib.sha1()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def verify_orig(repo: str, want: dict[str, str] | None = None) -> list[tuple[str, str, str]]:
    """`[(path, want, got)]` for every pinned original (from `config.yml`) that is missing or changed."""
    want = librepo.ground_truth(repo) if want is None else want
    bad = []
    for rel, expected in sorted(want.items()):
        p = os.path.join(repo, rel)
        got = "MISSING" if not os.path.exists(p) else sha1(p)
        if got != expected:
            bad.append((rel, expected, got))
    return bad


def snapshot(repo: str) -> str:
    """One line per pinned original - the before/after pair a removal is checked against."""
    return "\n".join("%s %s" % (sha1(os.path.join(repo, r)), r) if os.path.exists(os.path.join(repo, r))
                     else "MISSING %s" % r for r in sorted(librepo.ground_truth(repo)))


SEED_COPY_DIRS = (os.path.join("build", "tools"), os.path.join("build", "compilers"), os.path.join("build", "binutils"))
ORIG_REL = os.path.join("orig", "RMHE08")
ESSENTIAL_DIRS = SEED_COPY_DIRS + (os.path.join("build", "_vmx"),)
OBJ_REL = (os.path.join("build", "RMHE08", "obj"), os.path.join("build", "RMHE08", "config.json"),
           os.path.join("build", "RMHE08", "ldscript.lcf"))
M2C_REL = os.path.join("tools", "m2c")


def _seed_directory(path: str) -> None:
    """Create a destination directory only when all of its components are ordinary directories."""
    if os.path.normcase(os.path.realpath(path)) != os.path.normcase(os.path.abspath(path)):
        raise ValueError("refusing to seed through a linked destination: %s" % path)
    os.makedirs(path, exist_ok=True)


def copy_missing_files(src: str, dst: str) -> int:
    """Copy every regular file under `src` into `dst`, skipping what exists. -> files copied."""
    copied = 0
    for dirpath, _dirnames, filenames in os.walk(src):
        rel = os.path.relpath(dirpath, src)
        target_dir = dst if rel == "." else os.path.join(dst, rel)
        _seed_directory(target_dir)
        for name in sorted(filenames):
            s, d = os.path.join(dirpath, name), os.path.join(target_dir, name)
            if os.path.lexists(d):
                continue
            shutil.copy2(s, d)
            copied += 1
    return copied


def copy_tree_missing(src: str, dst: str) -> int:
    """Copy `src` into `dst` recursively, skipping what exists and never walking a reparse point."""
    n = 0
    for root_dir, dirs, files in os.walk(src):
        dirs[:] = [d for d in dirs if not is_reparse_point(os.path.join(root_dir, d))]
        rel = os.path.relpath(root_dir, src)
        target = dst if rel == "." else os.path.join(dst, rel)
        _seed_directory(target)
        for name in files:
            s, d = os.path.join(root_dir, name), os.path.join(target, name)
            if os.path.lexists(d) or is_reparse_point(s):
                continue
            shutil.copy2(s, d)
            n += 1
    return n


def seed_essentials(main: str, wt: str, with_obj: bool = False) -> dict:
    """Seed a plain worktree with the essentials only (never writing MAIN, never the whole 1.5 GB build): the
    toolchain and `_vmx` by copy, `orig/RMHE08/sys/main.dol` and `files/*.sel`, the `tools/m2c` submodule's files
    (its `.git` file is left out, so the worktree's `git status` is unchanged), and with `with_obj` the split
    objects. Existing files are kept. -> `{item: files copied}`, plus `missing` for what MAIN itself lacks."""
    if os.path.normcase(os.path.realpath(main)) == os.path.normcase(os.path.realpath(wt)):
        raise ValueError("refusing to seed MAIN from MAIN (%s)" % main)
    out: dict = {}
    missing: list[str] = []
    for rel in ESSENTIAL_DIRS:
        src = os.path.join(main, rel)
        if os.path.isdir(src):
            out[rel.replace(os.sep, "/")] = copy_missing_files(src, os.path.join(wt, rel))
        else:
            missing.append(rel.replace(os.sep, "/"))
    dol = os.path.join(ORIG_REL, "sys", "main.dol")
    wanted = [dol] + [os.path.join(ORIG_REL, "files", n) for n in sorted(
        os.listdir(os.path.join(main, ORIG_REL, "files"))) if n.endswith(".sel")] \
        if os.path.isdir(os.path.join(main, ORIG_REL, "files")) else [dol]
    n = 0
    for rel in wanted:
        s, d = os.path.join(main, rel), os.path.join(wt, rel)
        if not os.path.isfile(s):
            missing.append(rel.replace(os.sep, "/"))
        elif not os.path.lexists(d):
            _seed_directory(os.path.dirname(d))
            shutil.copy2(s, d)
            n += 1
    out["orig/RMHE08"] = n
    src = os.path.join(main, M2C_REL)
    if os.path.isfile(os.path.join(src, "m2c.py")):
        n = 0
        for root_dir, dirs, files in os.walk(src):
            dirs[:] = [d for d in dirs if d not in (".git", "__pycache__")
                       and not is_reparse_point(os.path.join(root_dir, d))]
            rel = os.path.relpath(root_dir, src)
            target = os.path.join(wt, M2C_REL) if rel == "." else os.path.join(wt, M2C_REL, rel)
            _seed_directory(target)
            for name in files:
                d = os.path.join(target, name)
                if name != ".git" and not os.path.lexists(d):
                    shutil.copy2(os.path.join(root_dir, name), d)
                    n += 1
        out[M2C_REL.replace(os.sep, "/")] = n
    else:
        missing.append(M2C_REL.replace(os.sep, "/"))
    if with_obj:
        for rel in OBJ_REL:
            s, d = os.path.join(main, rel), os.path.join(wt, rel)
            if os.path.isdir(s):
                out[rel.replace(os.sep, "/")] = copy_tree_missing(s, d)
            elif os.path.isfile(s):
                if not os.path.lexists(d):
                    _seed_directory(os.path.dirname(d))
                    shutil.copy2(s, d)
                out[rel.replace(os.sep, "/")] = 1
            else:
                missing.append(rel.replace(os.sep, "/"))
    out["missing"] = missing
    return out
