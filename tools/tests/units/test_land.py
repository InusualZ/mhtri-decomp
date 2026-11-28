"""land: the gate's tests, re-homed from `land.py --selftest` (WP4) - the guard, staging, the rows' decisions,
the real `land`/`land --branch` on fixture repos, the resolver and the CLI wiring."""
import sys, pathlib; sys.path.insert(0, str(next(p for p in pathlib.Path(__file__).resolve().parents if (p / "tools" / "__init__.py").is_file())))
import contextlib
import io
import json
import os
import shutil
import subprocess
import tempfile
import unittest.mock as mock

import tools.units.dataclosure as dg
import tools.units.verifyunit as vu
from tools.lib import proc, testing
from tools.units.landing import api as L

TIER = "fixture"



# branch_commits() counts `main..branch`, not `<batch base>..branch`: a worker's branch is cut when the
# unit is claimed, so in a multi-batch round it predates the base the orchestrator later records. Real
# temp repos, because the check is entirely about git reachability. The unit is spelled extensionless and
# then called with the extension: the branch must be found under either spelling (the 2026-09-23 fix).
unit = "Pl/pl_act"


def repo_git(path, *args):
    p = subprocess.run(["git", "-c", "user.email=selftest@example.invalid", "-c", "user.name=selftest",
                        "-c", "commit.gpgsign=false", *args], cwd=path, capture_output=True, text=True, encoding="utf-8", errors="replace")
    if p.returncode != 0:
        raise RuntimeError("git %s: exit %d (0x%08X): %s" % (" ".join(args), p.returncode, p.returncode & 0xFFFFFFFF,
                                                               p.stderr.strip()))
    return p.stdout.strip()

def repo_commit(path, msg):
    with open(os.path.join(path, "f.txt"), "a", encoding="utf-8") as fh:
        fh.write(msg + "\n")
    repo_git(path, "add", "-A")
    repo_git(path, "commit", "-q", "-m", msg)


def fake_verify_with(write, gate_code=0, gate_problems=()):
    """A `verify` stand-in: `write(main)` is "the build", then the gate's verdict and its problems."""

    def fake_verify(main, units, base, dry_run, no_build, allow_regression=None, check_outbox=True,
                    release_claims=True, problems=None, branch=None, no_selftests=False, warnings=None, seam_moves=None, message=None):
        write(main)
        if problems is not None:
            problems.extend(gate_problems)
        L.write_land_message(main, "land: batch\n\nledger: (fixture)\n")
        return gate_code

    return fake_verify

def land_fixture(tmp, verify_stand_in, stage_scratch=False):
    """A repo on `main` with one batch file changed; run the real `land` under the stand-in."""
    repo_git(tmp, "init", "-q")
    repo_git(tmp, "checkout", "-q", "-b", "main")
    os.makedirs(os.path.join(tmp, "src"), exist_ok=True)
    with open(os.path.join(tmp, "src", "batch.c"), "w", encoding="utf-8") as fh:
        fh.write("base\n")
    _write_files(tmp, {".gitignore": ".pi/\n"})
    repo_git(tmp, "add", "-A")
    repo_git(tmp, "commit", "-q", "-m", "base")
    base_sha = repo_git(tmp, "rev-parse", "HEAD")
    L.record_base(tmp)
    with open(os.path.join(tmp, "src", "batch.c"), "w", encoding="utf-8") as fh:
        fh.write("the batch\n")
    if stage_scratch:
        # exactly what the landing flow's own `git add -A` was measured doing: the scratch in the index
        with open(os.path.join(tmp, "d910.json"), "w", encoding="utf-8") as fh:
            fh.write("staged by another step\n")
        repo_git(tmp, "add", "-A")
    buf, err = io.StringIO(), io.StringIO()
    with mock.patch.object(L.gate, "verify", verify_stand_in), \
            contextlib.redirect_stdout(buf), contextlib.redirect_stderr(err):
        code = L.land(tmp, ["batch"], None, no_build=True, subject="x")
    return code, buf.getvalue(), err.getvalue(), base_sha

def write_scratch(main):
    with open(os.path.join(main, "d910.json"), "w", encoding="utf-8") as fh:
        fh.write("during the build\n")

def write_foreign(main):
    # outside the batch's expected set, and the file the gate exists to protect: a foreign SOURCE edit may
    # live under `src/`/`include/`/`configure.py` (those are the batch's own paths by design) - what this
    # guard refuses is work the batch could not have produced, e.g. the ground truth.
    os.makedirs(os.path.join(main, "config", "RMHE08"), exist_ok=True)
    with open(os.path.join(main, "config", "RMHE08", "build.sha1"), "w", encoding="utf-8") as fh:
        fh.write("someone else's edit\n")

def write_foreign_root(main):
    with open(os.path.join(main, "NOTES.md"), "w", encoding="utf-8") as fh:
        fh.write("a foreign file the batch did not receive\n")

def write_both(main):
    write_scratch(main)
    write_foreign(main)


def already_applied_repo(tmp):
    repo_git(tmp, "init", "-q")
    repo_git(tmp, "checkout", "-q", "-b", "main")
    os.makedirs(os.path.join(tmp, "src", "Pl"), exist_ok=True)
    with open(os.path.join(tmp, "src", "Pl", "pl_act.c"), "w", encoding="utf-8") as fh:
        fh.write("base\n")
    with open(os.path.join(tmp, ".gitignore"), "w", encoding="utf-8") as fh:
        fh.write(".pi/\n")
    repo_git(tmp, "add", "-A")
    repo_git(tmp, "commit", "-q", "-m", "base")
    with open(os.path.join(tmp, "src", "Pl", "pl_act.c"), "w", encoding="utf-8") as fh:
        fh.write("the batch, applied before record-base\n")
    L.record_base(tmp)          # the ordering mistake: the batch is already in the tree
    return repo_git(tmp, "rev-parse", "HEAD")


# outbox_units() must look where brief.py wrote: the claim's branch minus worker/, not slug(unit)
entry = {"unit": "Pl/pl_act", "worker": "a", "finished_at": "2026-01-01T00:00:00", "unit_percent": 50.0,
         "symbols": [{"name": "fn_1", "percent": 50.0}], "residual": "none",
         "measured_with": "recompile.py", "config_requests": [], "flags_probed": [], "blockers": []}


def _write_tree(tmp, files):
    for rel, text in files.items():
        path = os.path.join(tmp, *rel.split("/"))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(text)
    repo_git(tmp, "add", "-A")
    repo_git(tmp, "commit", "-q", "-m", "write tree")

band_fixture = {
    "config/RMHE08/symbols.txt": (
        "fn_8019E9AC = .text:0x801993E0; // type:function size:0x10\n"
        "em_act_ck__FP11_ENEMY_WORKUcUc = .text:0x801993E4; // type:function size:0x8\n"
        "fn_ALREADY = .text:0x80010000; // type:function size:0x10\n"
        "fn_WIDENED = .text:0x80010014; // type:function size:0x8\n"
        "fn_OTHER = .text:0x80020000; // type:function size:0x8\n"),
    "config/RMHE08/splits.txt": (
        "Sections:\n\t.text       type:code align:32\n\n"
        "existing/unit.cpp:\n\t.text       start:0x80010000 end:0x80010010\n"),
    "configure.py": "config.libs = [\n]\n",
    "src/unsplit/enemy.h": (
        "#ifndef B1\n#define B1\n"
        "void fn_8019E9AC(void);\n"
        "void fn_OTHER(void);\n"
        "void fn_ALREADY(void);\n"
        "#endif\n"),
    "src/unsplit/widen.h": "#ifndef B2\n#define B2\nvoid fn_WIDENED(void);\n#endif\n",
    # a C++ callee declared by its clean spelling while symbols.txt holds the mangling
    "src/unsplit/cxx.h": "#ifndef B4\n#define B4\nu32 em_act_ck(struct _ENEMY_WORK*, u8);\n#endif\n",
}


SECTION = "Sections:\n\t.text       type:code align:32\n\n"
ANCHOR_SPLIT = "anchor.cpp:\n\t.text       start:0x80000000 end:0x80000800\n"
TAIL_SPLIT = "tail.cpp:\n\t.text       start:0x80010000 end:0x80011000\n"
CONF_HEAD = 'config.libs = [\n    {\n        "lib": "menu",\n        "objects": [\n'
CONF_ANCHOR = '            Object(NonMatching, "anchor.cpp"),\n'
CONF_TAIL = '            Object(NonMatching, "tail.cpp"),\n'
CONF_FOOT = '        ],\n    },\n]\n'

def _registration_files(extra_splits="", extra_conf="", anchor_split=ANCHOR_SPLIT,
                        anchor_conf=CONF_ANCHOR):
    return {
        "config/RMHE08/splits.txt": SECTION + anchor_split + extra_splits + "\n" + TAIL_SPLIT,
        "configure.py": CONF_HEAD + anchor_conf + extra_conf + CONF_TAIL + CONF_FOOT,
        "src/anchor.cpp": "int a(void) { return 0; }\n",
        "src/tail.cpp": "int t(void) { return 0; }\n",
        ".gitignore": ".pi/\n",
    }




def _land_verify_ok(main, units, base, dry_run, no_build, allow_regression=None,
                    check_outbox=True, release_claims=True, problems=None, branch=None,
                    no_selftests=False, warnings=None, seam_moves=None, message=None):
    L.write_land_message(main, "land: %s\n\nledger: (fixture)\n" % ",".join(units))
    return 0


def test_batch_paths_stage_and_subject(c):
    """The batch-path guard, unit renames, batch paths vs units, conflict markers, staging, the decision, messages."""
    check = c.check
    check("inside the batch: a unit source", L.outside_batch(["src/Pl/pl_act.cpp"]), [])
    check("inside the batch: splits.txt", L.outside_batch(["config/RMHE08/splits.txt"]), [])
    check("outside the batch: orig", L.outside_batch(["orig/RMHE08/sys/main.dol"]), ["orig/RMHE08/sys/main.dol"])
    check("outside the batch: build", L.outside_batch(["build/RMHE08/main.dol"]), ["build/RMHE08/main.dol"])
    check("outside the batch: ground truth", L.outside_batch(["config/RMHE08/build.sha1"]),
          ["config/RMHE08/build.sha1"])
    check("outside the batch: the campaign state files", L.outside_batch([".pi/claims.json"]), [".pi/claims.json"])

    # the flip-readiness row's input: which units configure.py turns Matching (2026-09-29). Real temporary repo.
    with testing.temp_dir() as tmp:
        def _f(*a):
            subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=tmp, check=True,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

        def _conf(*rows):
            with open(os.path.join(tmp, "configure.py"), "w", newline="") as fh:
                fh.write("".join('    Object(%s, "%s"),' % r + chr(10) for r in rows))
        _f("init", "-q")
        _conf(("NonMatching", "Pl/pl_act.cpp"), ("Matching", "OS/a.c"))
        _f("add", "-A")
        _f("commit", "-q", "-m", "base")
        check("flipped_units: nothing flipped", L.flipped_units(tmp), [])
        _conf(("Matching", "Pl/pl_act.cpp"), ("Matching", "OS/a.c"))
        check("flipped_units: names only the unit that gained Matching", L.flipped_units(tmp), ["Pl/pl_act"])
        _conf(("NonMatching", "Pl/pl_act.cpp"), ("Matching", "OS/a.c"), ("Matching", "New/b.cpp"))
        check("flipped_units: a new Matching unit counts", L.flipped_units(tmp), ["New/b"])
    check("flipcheck_problems: no units, no work", L.flipcheck_problems(".", []), [])
    L.set_unit_renames(["Network/fn_803D3CE8=Network/NetworkSessionManager", "bad"])
    check("unit renames: the declared pair is recorded, junk ignored",
          L.state.UNIT_RENAMES, {"Network/fn_803D3CE8": "Network/NetworkSessionManager"})
    check("unit renames: a snapshot key follows the new name",
          L.rename_snapshot_keys({"Network/fn_803D3CE8": {"x": 1}, "OS/a": {"y": 2}}),
          {"Network/NetworkSessionManager": {"x": 1}, "OS/a": {"y": 2}})
    L.set_unit_renames(["E/a=E/c", "E/b=E/c", "E/gone="])
    check("unit renames: several OLDs share one NEW, OLD= is kept as a drop",
          L.state.UNIT_RENAMES, {"E/a": "E/c", "E/b": "E/c", "E/gone": ""})
    check("unit renames: a fold merges its OLDs' entries under NEW (refs unioned), OLD= drops the entry",
          L.rename_snapshot_keys({"E/a": {"source": "1", "refs": ["x"]}, "E/b": {"source": "2", "refs": ["y"]},
                                "E/c": {"source": "3", "refs": ["z"]}, "E/gone": {"refs": ["q"]}}),
          {"E/c": {"source": "3", "refs": ["x", "y", "z"]}})
    L.set_unit_renames(["E/donor=E/x", "E/donor=E/y", "E/solo=E/z"])
    check("unit renames: one OLD onto several NEWs is copied to each; only single-target OLDs reach the data row",
          (L.state.UNIT_RENAMES, L.rename_snapshot_keys({"E/donor": {"refs": ["d"]}, "E/x": {"refs": ["a"]}})),
          ({"E/solo": "E/z"}, {"E/x": {"refs": ["a", "d"]}, "E/y": {"refs": ["d"]}}))
    L.set_unit_renames(["E/d=E/x"], ["E/d", "E/x"])
    check("unit renames: a donor that survives the batch keeps its own entry beside the copy",
          L.rename_snapshot_keys({"E/d": {"refs": ["d"]}}), {"E/x": {"refs": ["d"]}, "E/d": {"refs": ["d"]}})
    L.set_unit_renames(None)
    check("unit renames: none declared leaves the snapshot alone",
          L.rename_snapshot_keys({"OS/a": {"y": 2}}), {"OS/a": {"y": 2}})

    # a batch that DELETES an extension-less file: after the apply the tree no longer has it, so only the
    # BASE's tree can say it was a path (`tools/git/hooks/post-commit`, 2026-09-28). Real temporary repo.
    with testing.temp_dir() as tmp:
        def _g(*a):
            subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=tmp, check=True,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        _g("init", "-q")
        os.makedirs(os.path.join(tmp, "tools", "git", "hooks"))
        open(os.path.join(tmp, "tools", "git", "hooks", "post-commit"), "w").write("#!/bin/sh\n")
        open(os.path.join(tmp, "tools", "git", "hooks", "pre-commit"), "w").write("#!/bin/sh\n")
        _g("add", "-A")
        _g("commit", "-q", "-m", "base")
        base = L.git(["rev-parse", "HEAD"], tmp).strip()
        os.remove(os.path.join(tmp, "tools", "git", "hooks", "post-commit"))
        hook = "tools/git/hooks/post-commit"
        check("a deleted extension-less file is gone from the tree", os.path.exists(os.path.join(tmp, hook)), False)
        check("... and without the base it is misread as a unit (the bug)", L.is_batch_path(tmp, hook), False)
        check("... with the base it is a batch path", L.is_batch_path(tmp, hook, base), True)
        check("unit_rows drops the deleted hook given the base",
              L.unit_rows(tmp, [hook, "Pl/pl_act"], base), ["Pl/pl_act"])
        check("a unit name that is not a path is still a unit at the base",
              L.is_batch_path(tmp, "menu/arena_result", base), False)
        check("an extension-less file that exists is still a path",
              L.is_batch_path(tmp, "tools/git/hooks/pre-commit", base), True)
        check("a directory at the base is a path", L.is_batch_path(tmp, "tools/git", base), True)
        check("an unresolvable base changes nothing", L.is_batch_path(tmp, hook, "0" * 40), False)

    # ALLOWED_FILES: the root documents a docs/tooling batch edits are allowed, an unknown root file is not
    check("inside the batch: README.md", L.outside_batch(["README.md"]), [])
    check("inside the batch: LICENSE", L.outside_batch(["LICENSE"]), [])
    check("inside the batch: .gitattributes and .flake8", L.outside_batch([".gitattributes", ".flake8"]), [])
    check("inside the batch: the CI example", L.outside_batch([".github.example/workflows/build.yml"]), [])
    check("outside the batch: an unknown root file", L.outside_batch(["notes.txt"]), ["notes.txt"])
    check("outside the batch: .gitmodules", L.outside_batch([".gitmodules"]), [".gitmodules"])

    # a `--units` entry that names a repo PATH is not a unit: it has no `Object(...)` line, no splits.txt
    # block and no `build/RMHE08/src/<unit>.o` target, so the unit-shaped rows must skip it. The extension
    # signal alone missed the extension-less ones - a batch naming `.gitignore` or `LICENSE` was refused by
    # the registration row with a message about a source file registered in name only (2026-09-27).
    with testing.temp_dir() as tmp:
        open(os.path.join(tmp, ".gitignore"), "w").write("build/\n")
        open(os.path.join(tmp, "LICENSE"), "w").write("CC0\n")
        open(os.path.join(tmp, "Makefile"), "w").write("all:\n")
        os.makedirs(os.path.join(tmp, "docs"))
        check("a hidden file is a batch path, not a unit", L.is_batch_path(tmp, ".gitignore"), True)
        check("an extension-less file at the root is a batch path", L.is_batch_path(tmp, "LICENSE"), True)
        check("a Makefile is a batch path", L.is_batch_path(tmp, "Makefile"), True)
        check("a directory the batch stages is a batch path", L.is_batch_path(tmp, "docs"), True)
        check("a tool script is a batch path", L.is_batch_path(tmp, "tools/units/land.py"), True)
        check("a unit is not a path - the bare name is not a file in the tree",
              L.is_batch_path(tmp, "menu/arena_result"), False)
        check("... with or without the `src/` prefix",
              L.is_batch_path(tmp, "src/menu/arena_result"), False)
        check("... and a deeper unit path is still a unit",
              L.is_batch_path(tmp, "Network/initNetworkSessionStable"), False)
        os.makedirs(os.path.join(tmp, "docs", "matching"))
        open(os.path.join(tmp, "docs", "matching", "043-demo.cpp"), "w").write("int f();")
        os.makedirs(os.path.join(tmp, "src", "Network"))
        open(os.path.join(tmp, "src", "Network", "unit_x.cpp"), "w").write("int g();")
        check("a demo .cpp outside src/ (its extension stripped by norm_unit) is a batch path",
              L.is_batch_path(tmp, "docs/matching/043-demo"), True)
        check("... a unit whose source is under src/ is still a unit", L.is_batch_path(tmp, "Network/unit_x"), False)
        check("... including the src/ spelling", L.is_batch_path(tmp, "src/Network/unit_x"), False)

        # a committed conflict marker: the build only reports it as a syntax error, so it is worth a row of
        # its own. `=======` alone is a banner, not evidence.
        open(os.path.join(tmp, "conflicted.c"), "w").write(
            "int a;\n<<<<<<< HEAD\nint b;\n=======\nint c;\n>>>>>>> other\n")
        open(os.path.join(tmp, "banner.c"), "w").write("/* ======= */\nint d;\n")
        open(os.path.join(tmp, "clean.c"), "w").write("int e;\n")
        check("a conflict marker is found, with its line and spelling",
              L.conflict_marker_files(tmp, ["conflicted.c"]),
              [("conflicted.c", 2, "<<<<<<<"), ("conflicted.c", 6, ">>>>>>>")])
        check("a banner of `=======` alone is not a marker", L.conflict_marker_files(tmp, ["banner.c"]), [])
        check("a clean file has none", L.conflict_marker_files(tmp, ["clean.c"]), [])
        check("a path that is not a file is skipped, not an error",
              L.conflict_marker_files(tmp, ["gone.c", "docs"]), [])
        check("... and the scan covers the batch's files together",
              len(L.conflict_marker_files(tmp, ["clean.c", "conflicted.c", "banner.c"])), 2)

    # the pre-flight names the likely cause of a foreign path whose name looks like lane scratch (the
    # `.tmp-mwcc/upstream` incident); an ordinary foreign file gets no invented cause
    check("preflight: `.tmp-*` names the mis-launch cause",
          "temporary output" in (L.likely_cause(".tmp-mwcc/upstream/x.c") or ""), True)
    check("preflight: `.ws-*` also names lane scratch",
          "temporary output" in (L.likely_cause(".ws-foo/f.txt") or ""), True)
    check("preflight: a bare `upstream` names a leftover clone",
          "upstream checkout" in (L.likely_cause("upstream/x.c") or ""), True)
    check("preflight: an ordinary foreign file gets no invented cause", L.likely_cause("NOTES.md"), None)

    # `land` stages the batch's own files only: a tracked change is the batch, but an untracked file that is
    # not a named unit's source is another stream's in-flight work (the round's `tools/units/playbook.py`)
    rows = [(" M", "src/Pl/pl_act.cpp"), ("??", "src/Pl/pl_act.cpp"), ("??", "tools/units/playbook.py"),
            ("??", "tools/units/land.py"), ("??", "include/Foo.h"), ("??", "src/Other/other.cpp"),
            (" M", "configure.py"), ("??", "build/RMHE08/main.dol")]
    check("a tracked batch file is staged", "src/Pl/pl_act.cpp" in L.land_stageable(["Pl/pl_act"], rows), True)
    check("an untracked unit source is staged", "src/Pl/pl_act.cpp" in L.land_stageable(["Pl/pl_act"], rows), True)
    check("another worker's untracked tool is not",
          "tools/units/playbook.py" in L.land_stageable(["Pl/pl_act"], rows), False)
    check("unnamed sources and headers stay outside the commit",
          ("include/Foo.h" in L.land_stageable(["Pl/pl_act"], rows)
           or "src/Other/other.cpp" in L.land_stageable(["Pl/pl_act"], rows)), False)
    check("a unit named by its own path is staged",
          "tools/units/land.py" in L.land_stageable(["tools/units/land.py"], rows), True)
    check("name a shared file to include it", "configure.py" in L.land_stageable(["Pl/pl_act", "configure.py"], rows), True)
    check("build output is never staged", "build/RMHE08/main.dol" in L.land_stageable(["Pl/pl_act"], rows), False)
    # the incident: a *tracked* `tools/` change is another stream's work unless the batch names it
    check("another worker's tracked tool edit is not staged",
          "tools/units/langcheck.py" in L.land_stageable(["Pl/pl_act"], [(" M", "tools/units/langcheck.py")]), False)
    check("a tool the batch names is still staged",
          "tools/units/land.py" in L.land_stageable(["tools/units/land.py"], [(" M", "tools/units/land.py")]), True)

    # the 2026-09-24 hazard: a path that was already dirty when the batch base was recorded is another
    # stream's work, not batch material, even though it sits inside the allowed set - a prepared `docs/plan.md`
    # rode `85ddd7b6` and a `src/RSO/runtime.c` header rode `890631e8`. The snapshot comes from `record_base`.
    foreign_rows = [(" M", "docs/plan.md"), (" M", "src/RSO/runtime.c"), (" M", "src/Pl/pl_act.cpp"),
                    (" M", "configure.py")]
    dirty_at_base = {"docs/plan.md", "src/RSO/runtime.c"}
    check("a path dirty at the batch base is not staged",
          "docs/plan.md" in L.land_stageable(["Pl/pl_act"], foreign_rows, dirty_at_base), False)
    check("... and neither is a foreign unit header",
          "src/RSO/runtime.c" in L.land_stageable(["Pl/pl_act"], foreign_rows, dirty_at_base), False)
    check("a path the batch names is staged even if dirty at the base",
          "src/Pl/pl_act.cpp" in L.land_stageable(["Pl/pl_act"], foreign_rows, {"src/Pl/pl_act.cpp"}), True)
    check("an unnamed shared file stays outside the commit",
          "configure.py" in L.land_stageable(["Pl/pl_act"], foreign_rows, dirty_at_base), False)
    check("scope is explicit even without a dirty snapshot",
          "docs/plan.md" in L.land_stageable(["Pl/pl_act"], foreign_rows), False)

    # the one-command path: the gate's verdict is the decision, so a red gate can never reach `git commit`
    check("a failed gate refuses the commit", L.land_decision(False, ["src/Pl/pl_act.cpp"]),
          ("refuse", "the gate failed - nothing staged or committed"))
    check("a green gate with nothing to stage refuses", L.land_decision(True, []),
          ("refuse", "the gate passed but no batch path is stageable - nothing to commit"))
    check("a green gate with a batch commits", L.land_decision(True, ["src/Pl/pl_act.cpp"]),
          ("commit", ""))

    # the 2026-09-24 incident: a `--message "$(cat /tmp/msg1.txt)"` whose file lived at a different `/tmp`
    # expanded to the empty string, `if subject:` dropped the override, and the batch landed under the gate's
    # fallback subject instead of the one the worker wrote (`71c244f9`). An empty or blank argument is refused
    # before the gate runs; omitting --message still asks for the gate's default subject; a real one lands.
    check("no --message uses the gate's default subject", L.message_error(None), None)
    empty_err = L.message_error("")
    check("an empty --message is refused", empty_err is not None, True)
    check("... and the refusal names --message", "--message" in (empty_err or ""), True)
    check("... and names it empty", "is empty" in (empty_err or ""), True)
    blank_err = L.message_error("  \t\n ")
    check("a whitespace-only --message is refused", blank_err is not None, True)
    check("... and the refusal names --message", "--message" in (blank_err or ""), True)
    check("... and names it whitespace-only", "whitespace-only" in (blank_err or ""), True)
    check("a real --message is accepted", L.message_error("ef: land fn_800FAE08 (41/41 symbols)"), None)
    check("a real --message replaces the gate subject and keeps its body",
          L.message_body_with_subject("land: Pl/pl_act\n\nledger: closed 1 -> 2\n",
                                    "ef: land fn_800FAE08 (41/41 symbols)"),
          "ef: land fn_800FAE08 (41/41 symbols)\n\nledger: closed 1 -> 2\n")

    # 4d. the gate's own subject row (CLAUDE.md's commit convention). `land_subject` composes the subject
    # every landing is written under, and the row runs `commitlint.py` over it - the tool, never a second copy
    # of the rules. The demonstration uses the REAL tool against a fixture tree (`--root` pins the member set
    # to the fixture, not this checkout), so its verdict is the convention's, not a stub's restatement.
    check("a unit under src/ composes a game/<module> subject",
          L.land_subject(["Network/network_transport"]), "game/network: land Network/network_transport")
    check("subject: a batch of configure.py alone is config/flags, not a game member",
          L.land_subject(["configure.py"]), "config/flags: land configure.py")
    check("a tool path composes the grouping category",
          L.land_subject(["tools/units/land.py"]), "tools/units: land tools/units/land.py")
    check("no units still yields a conventional subject",
          L.land_subject([]), "repo/batch: land a batch")

    with testing.temp_dir() as lint_root:
        for rel in ("tools/units/land.py", "tools/units/stylelint.py", "tools/git/commitlint.py"):
            path = os.path.join(lint_root, *rel.split("/"))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            open(path, "w", encoding="utf-8").close()
        cl_tool = os.path.join(L.SELF_REPO, "tools", "git", "commitlint.py")
        check("the real commitlint.py exists for the row to call", os.path.exists(cl_tool), True)

        # a good composed subject passes: `tools/land` is a member now (the script is `tools/units/land.py`)
        good_ok, good_detail = L.subject_lint(lint_root, "tools/land: land tools/units/land.py", tool=cl_tool)
        check("the row PASSES a good composed subject", good_ok, True)
        check("... and a pass carries no detail", good_detail, "")

        # ... and a bad one is refused. `land_subject` reads the first segment after `tools/`, so a unit
        # under an invented grouping composes a category no member matches.
        bad_subject = L.land_subject(["tools/land2/tool.py"])
        check("a unit under an invented grouping composes a bad subject",
              bad_subject, "tools/land2: land tools/land2/tool.py")
        bad_ok, bad_detail = L.subject_lint(lint_root, bad_subject, tool=cl_tool)
        check("the row REFUSES a bad composed subject", bad_ok, False)
        check("... and the refusal carries commitlint's own finding, not a restatement",
              "not a known `tools` member" in bad_detail, True)

        # exit 2 is "nothing checked" - the row treats it as a failure, never a pass
        class _NothingChecked:
            returncode, stdout, stderr = 2, "commitlint: nothing was checked", ""
        stub_ok, stub_detail = L.subject_lint(lint_root, "tools/land: x", tool=cl_tool,
                                            runner=lambda args: _NothingChecked())
        check("the row treats exit 2 (nothing checked) as a failure", stub_ok, False)
        check("... and says the lint did not run", "nothing was checked" in stub_detail, True)

        # 4e. the row lints the message the landing COMMITS: the caller's `--message` when there is one, the
        # composed subject only without one. The real tool again, pinned to the fixture by wrapping the row's
        # `subject_lint` (the fixture's own tools/git/commitlint.py is an empty placeholder).
        from tools.units.landing.rows import subject as subject_rows
        os.makedirs(os.path.join(lint_root, "src", "Network"))
        open(os.path.join(lint_root, "src", "pad_connect.cpp"), "w", encoding="utf-8").close()
        real_lint = subject_rows.subject_lint

        def row(units, message=None):
            b = L.Batch(main=lint_root, units=units, unit_units=units, base=None, recorded={}, message=message)
            with mock.patch.object(subject_rows, "subject_lint",
                                   lambda main, text: real_lint(main, text, tool=cl_tool)):
                subject_rows.subject_row(b)
            return [(r.name, r.status) for r in b.checks], b

        rows, b = row(["pad_connect"])
        check("without --message a root-level unit's composed subject passes (its stem is a game member)",
              rows, [(subject_rows.COMPOSED_ROW, "PASS")])
        check("... and the composed subject is game/<stem>", b.subject, "game/pad_connect: land pad_connect")
        rows, _ = row(["tools/land2/tool.py"])
        check("without --message a bad composed subject still refuses", rows, [(subject_rows.COMPOSED_ROW, "FAIL")])
        rows, b = row(["tools/land2/tool.py"], message="game/network: land the transport")
        check("with --message the row lints the message, not the (bad) composed subject",
              rows, [(subject_rows.MESSAGE_ROW, "PASS")])
        check("... and the composed subject is still the body's placeholder first line",
              b.subject, "tools/land2: land tools/land2/tool.py")
        rows, b = row(["Network/network_transport"], message="game/nosuchmodule: land it")
        check("a bad --message refuses even when the composed subject would pass",
              rows, [(subject_rows.MESSAGE_ROW, "FAIL")])
        check("... and the refusal carries commitlint's finding",
              "not a known `game` member" in b.checks[0].detail, True)
        rows, _ = row(["Network/network_transport"], message="game/network: land it\nbody with no blank line")
        check("the --message body is linted too (no blank line refuses)", rows, [(subject_rows.MESSAGE_ROW, "FAIL")])
        rows, _ = row(["Network/network_transport"], message="game/network: land it\n\nthe body")
        check("a --message with a separated body passes", rows, [(subject_rows.MESSAGE_ROW, "PASS")])

    # the warning that keeps a foreign staged edit visible: `land` leaves it alone and names it
    check("the foreign-index warning names the path",
          L.foreign_warning(["tools/units/langcheck.py"]),
          "WARNING: the index holds 1 path outside this batch - left staged, not committed: "
          "tools/units/langcheck.py")
    check("... and pluralises two", L.foreign_warning(["a", "b"]).count("paths"), 1)


def test_row_details(c):
    """The suite row's detail, tool scratch, the compile gate, registration, drift and the re-measure."""
    check = c.check
    # the gate's "all tool selftests pass" row: `tools/selftest.py --json` is parsed so the refusal NAMES the
    # failing tool - `command_detail`'s head would show the table header, not the reason.
    def _stp(code, stdout):
        return subprocess.CompletedProcess(["selftest"], code, stdout, "")

    check("a green selftest row is silent", L.selftest_detail(_stp(0, "")), "")
    _red = json.dumps({"failures": [{"name": "tools/flags/infer"}], "stale_parks": [],
                       "tree_clean": True})
    check("a red selftest row names the failing tool",
          "tools/flags/infer" in L.selftest_detail(_stp(1, _red)), True)
    _stale = json.dumps({"failures": [], "stale_parks": ["tools/units/wtsafe"], "tree_clean": True})
    check("... and a stale park", "stale park: tools/units/wtsafe" in L.selftest_detail(_stp(1, _stale)), True)
    _dirty = json.dumps({"failures": [], "stale_parks": [], "tree_clean": False,
                         "tree_offenders": ["?? tools/x"]})
    check("... and a selftest that changed the tree",
          "changed the tree" in L.selftest_detail(_stp(1, _dirty)), True)
    check("unparseable output falls back to the head",
          "boom" in L.selftest_detail(_stp(1, "boom")), True)
    # the refusal also carries the failing tool's last lines, and a green run still names its flakes
    _tail = json.dumps({"failures": [{"name": "tools/units/claims", "status": "fail", "returncode": 1,
                                      "tail": "Traceback\nPermissionError: [WinError 5]"}],
                        "flaky": [{"name": "tools/agents/ideas", "first_status": "fail",
                                   "first_failure": "FAIL ids raced"}], "tree_clean": True})
    _blk = L.selftest_tails(_stp(1, _tail))
    check("selftest_tails: the failing tool's last lines", "PermissionError: [WinError 5]" in _blk, True)
    check("... named with its tool and exit", "FAILED: tools/units/claims (fail, exit 1)" in _blk, True)
    check("... and the flake is a WARNING with its first failure",
          "WARNING selftest FLAKY: tools/agents/ideas" in _blk and "FAIL ids raced" in _blk, True)
    check("selftest_tails: nothing for output that is not the JSON", L.selftest_tails(_stp(1, "boom")), "")

    # the 2026-09-25 `d910.json` defect. An objdiff `diff` dump from the repo root is outside the guard's
    # allowed set, so `outside_batch` still classifies it - the tolerance is a deliberate carve-out *at the
    # tolerance site*, never a loosening of the guard - and the carve-out is narrow: the `d`/`t` + digits +
    # `.json` shape in the repo root only. A `d`-shaped name elsewhere, or any other path, is still refused.
    check("scratch: an objdiff dump is scratch", L.is_scratch("d910.json"), True)
    check("scratch: the target-side dump too", L.is_scratch("t910.json"), True)
    check("scratch: a single digit", L.is_scratch("d0.json"), True)
    check("scratch: uppercase is not the measured shape", L.is_scratch("D910.json"), False)
    check("scratch: not a suffix of another name", L.is_scratch("d910.json.bak"), False)
    check("scratch: not a letter-only name", L.is_scratch("dx.json"), False)
    check("scratch: no letter", L.is_scratch("910.json"), False)
    check("scratch: no dot", L.is_scratch("d.json"), False)
    check("scratch: not under a subdirectory", L.is_scratch("src/d910.json"), False)
    check("scratch: a source file is not scratch", L.is_scratch("src/Pl/pl_act.cpp"), False)
    check("scratch: the shared file is not scratch", L.is_scratch("configure.py"), False)
    check("scratch: the guard still classifies it outside the batch",
          L.outside_batch(["d910.json"]), ["d910.json"])
    check("scratch: it is named in the note", "d910.json" in L.scratch_note(["d910.json"]), True)
    check("scratch: the note says it is not a refusal",
          "never a refusal" in L.scratch_note(["d910.json"]), True)
    check("scratch: the note pluralises", L.scratch_note(["d910.json", "t910.json"]).count("paths"), 1)
    check("scratch: the subset keeps order",
          L.scratch_paths(["d910.json", "src/a.c", "t12.json"]), ["d910.json", "t12.json"])
    # the crossing point itself: the gate must never stage a path it did not receive from the batch
    check("scratch: a scratch path is never stageable",
          "d910.json" in L.land_stageable(["Pl/pl_act"], [("??", "d910.json")]), False)
    check("scratch: the batch's own file in the same rows still is",
          L.land_stageable(["Pl/pl_act"], [("??", "d910.json"), (" M", "src/Pl/pl_act.cpp")]),
          ["src/Pl/pl_act.cpp"])
    check("scratch: a staged scratch path is not stageable either",
          "d910.json" in L.land_stageable(["Pl/pl_act"], [("A ", "d910.json")]), False)

    # the compile gate (2026-09-26): `ninja build/RMHE08/ok` is structurally blind to a `NonMatching` unit's
    # object (it is never linked), so a unit that does not compile reached `main` twice in one session with
    # `ok` green. The check is scoped by object target: only a `FAILED:` output that is one of the batch's own
    # `build/RMHE08/src/<unit>.o` targets refuses. A foreign dirty object failing passes and is named.
    check("compile: a unit's object target is build/RMHE08/src/<unit>.o",
          L.compile_targets(["Pl/fn_80273B14"]), ["build/RMHE08/src/Pl/fn_80273B14.o"])
    check("compile: a unit spelled with its extension still yields one target",
          L.compile_targets(["Pl/fn_80273B14.cpp"]), ["build/RMHE08/src/Pl/fn_80273B14.o"])
    check("compile: duplicates collapse", L.compile_targets(["Pl/pl_act", "Pl/pl_act.cpp"]),
          ["build/RMHE08/src/Pl/pl_act.o"])
    check("compile: no units yields no targets", L.compile_targets([]), [])
    check("compile: FAILED outputs are read from ninja's stderr", L.failed_compile_outputs(
        "FAILED: build/RMHE08/src/Pl/pl_act.o\nrun 1\nFAILED: build/RMHE08/src/RSO/runtime.o\nrun 2"),
        ["build/RMHE08/src/Pl/pl_act.o", "build/RMHE08/src/RSO/runtime.o"])
    check("compile: a target failed twice is named once", L.failed_compile_outputs(
        "FAILED: build/RMHE08/src/Pl/pl_act.o\nFAILED: build/RMHE08/src/Pl/pl_act.o"),
        ["build/RMHE08/src/Pl/pl_act.o"])
    check("compile: a Windows path separator is normalised", L.failed_compile_outputs(
        "FAILED: build\\RMHE08\\src\\Pl\\pl_act.o"), ["build/RMHE08/src/Pl/pl_act.o"])
    check("compile: a batch unit's own failure is the batch's", L.batch_compile_failures(
        ["Pl/pl_act"], "FAILED: build/RMHE08/src/Pl/pl_act.o"), (["Pl/pl_act"], []))
    check("compile: a foreign dirty object's failure is NOT the batch's", L.batch_compile_failures(
        ["Pl/pl_act"], "FAILED: build/RMHE08/src/RSO/runtime.o"),
        ([], ["build/RMHE08/src/RSO/runtime.o"]))
    check("compile: a mixed run names both, refuses on the batch's unit", L.batch_compile_failures(
        ["Pl/pl_act"], "FAILED: build/RMHE08/src/RSO/runtime.o\nFAILED: build/RMHE08/src/Pl/pl_act.o"),
        (["Pl/pl_act"], ["build/RMHE08/src/RSO/runtime.o"]))
    check("compile: a target that only shares a prefix is foreign", L.batch_compile_failures(
        ["Pl/pl_act"], "FAILED: build/RMHE08/src/Pl/pl_act2.o"),
        ([], ["build/RMHE08/src/Pl/pl_act2.o"]))

    class FakeProc:
        """A `subprocess.CompletedProcess`-shaped stand-in for the selftest's fake ninja."""

        def __init__(self, code, out="", err=""):
            self.returncode, self.stdout, self.stderr = code, out, err

    with testing.temp_dir() as tmp:
        open(os.path.join(tmp, "build.ninja"), "w").close()
        calls = []

        def fake_runner(args):
            calls.append(args)
            return FakeProc(1, "", "FAILED: build/RMHE08/src/Pl/pl_act.o\n(10248) does not match")

        ok, detail = L.compile_check(tmp, ["Pl/pl_act"], runner=fake_runner)
        check("compile gate: a batch unit that does not compile is REFUSED", ok, False)
        check("... and the batch unit is named", "Pl/pl_act" in detail, True)
        check("... and it ran one `ninja -k 0`", calls, [["ninja", "-k", "0"]])

        ok, detail = L.compile_check(
            tmp, ["Pl/pl_act"],
            runner=lambda args: FakeProc(1, "FAILED: build/RMHE08/src/RSO/runtime.o\n"))
        check("compile gate: it PASSES when only FOREIGN dirty work is broken", ok, True)
        check("... and the foreign failure is named, not counted", "foreign" in detail, True)
        check("... and it never reads as the batch's", "Pl/pl_act" in detail, False)

        ok, detail = L.compile_check(tmp, ["Pl/pl_act"], runner=lambda args: FakeProc(0))
        check("compile gate: a clean compile passes", ok, True)

        ok, detail = L.compile_check(
            tmp, ["Pl/pl_act"], runner=lambda args: FakeProc(2, "ninja: error: unknown target\n"))
        check("compile gate: an unattributable ninja failure is not read as a pass", ok, False)
        check("... and the reason is in the detail", "unknown target" in detail, True)

    with testing.temp_dir() as no_build:
        ok, detail = L.compile_check(no_build, ["Pl/pl_act"], runner=lambda args: FakeProc(1, "x"))
        check("compile gate: without build.ninja the configure.py gate owns it", ok, True)

    # the registration gate (2026-09-26): a source file committed without its `configure.py` line and
    # `splits.txt` block is registered in name only and absent from the build; `ok` stays green because a
    # `NonMatching` object is never linked, and the compile gate cannot see it because there is no
    # `build/RMHE08/src/<unit>.o` target to scope to. `vu.registration_problems` owns the three axes.
    check("registration: a unit in all three places passes",
          vu.registration_problems(
              ["Pl/pl_act"],
              'Object(NonMatching, "Pl/pl_act.cpp")\n',
              "Sections:\nPl/pl_act.cpp:\n\t\t.text start:0x1 end:0x2\n",
              "build build\\RMHE08\\src\\Pl\\pl_act.o: mwcc_sjis\n"),
          [])
    check("registration: a source-only unit REFUSES",
          vu.registration_problems(["Pl/pl_act"], "", "Sections:\n", "build a.o: rule\n") != [],
          True)
    check("registration: it names all three axes",
          len(vu.registration_problems(["Pl/pl_act"], "", "Sections:\n", "build a.o: rule\n")), 3)
    check("registration: an Object line with no splits block still refuses",
          vu.registration_problems(["Pl/pl_act"],
                                   'Object(NonMatching, "Pl/pl_act.cpp")\n',
                                   "Sections:\n",
                                   "build build\\RMHE08\\src\\Pl\\pl_act.o: mwcc_sjis\n") != [],
          True)
    check("registration: a unit missing from a stale build.ninja still refuses",
          vu.registration_problems(["Pl/pl_act"],
                                   'Object(NonMatching, "Pl/pl_act.cpp")\n',
                                   "Sections:\nPl/pl_act.cpp:\n\t\t.text start:0x1 end:0x2\n",
                                   "") != [],
          True)

    # the split-target drift (the merger's strongest form): target objects come from the DOL split, so a
    # unit the batch does not name whose object moved is a `splits.txt` change that re-ranged a neighbour.
    check("drift: an unchanged tree has no drift",
          vu.target_drift_problems({"a": "1", "b": "2"}, {"a": "1", "b": "2"}, []), [])
    check("drift: the batch's own unit may move",
          vu.target_drift_problems({"a": "1"}, {"a": "2"}, ["a"]), [])
    check("drift: a re-ranged neighbour REFUSES",
          any("re-ranged" in p
              for p in vu.target_drift_problems({"a": "1", "n": "2"}, {"a": "1", "n": "3"}, ["a"])),
          True)

    # the independent per-symbol re-measure: a `fuzzy_match_percent`-absent function is 0%, not 100%, and
    # the unit arithmetic that proves the reading must refuse when the two disagree (SKILL 5.2/5.3).
    check("re-measure: an absent fuzzy key is 0%, so the arithmetic reproduces",
          vu.arithmetic_crosscheck(
              {"total_code": 200, "fuzzy_match_percent": 50.0},
              {"a": {"size": "100", "fuzzy_match_percent": 100.0}, "b": {"size": "100"}})[0],
          True)
    check("re-measure: a unit fuzzy that only reproduces if absent=100 REFUSES",
          vu.arithmetic_crosscheck(
              {"total_code": 200, "fuzzy_match_percent": 100.0},
              {"a": {"size": "100", "fuzzy_match_percent": 100.0}, "b": {"size": "100"}})[0],
          False)
    check("re-measure: a 100% claim whose bytes differ REFUSES",
          any("not identical" in p for p in vu.symbol_problems(
              {"a": {"fuzzy_match_percent": 100.0}}, {"a": {"fuzzy_match_percent": 100.0}},
              {"a": {"target_size": 16, "candidate_size": 16, "in_target": True,
                     "in_candidate": True, "identical": False}})[0]),
          True)
    check("re-measure: a report not reproducible from a fresh generate REFUSES",
          any("not reproducible" in p for p in vu.symbol_problems(
              {"a": {"fuzzy_match_percent": 100.0}}, {"a": {"fuzzy_match_percent": 50.0}},
              {"a": {"target_size": 16, "candidate_size": 16, "in_target": True,
                     "in_candidate": True, "identical": True}})[0]),
          True)


def test_message_file_and_regression(c):
    """The message file, regression_rows and the per-symbol rule."""
    check = c.check
    with testing.temp_dir() as tmp:
        os.makedirs(os.path.join(tmp, ".git"), exist_ok=True)
        stale = L.write_land_message(tmp, "land: old batch\n")
        check("a green gate writes the message", os.path.exists(stale), True)
        check("a failed gate removes it", L.clear_land_message(tmp), stale)
        check("... and it is gone", os.path.exists(stale), False)
        check("clearing a missing message is a no-op", L.clear_land_message(tmp), None)

    with testing.temp_dir() as tmp:
        # regression_rows() reads a report_changes.json fixture
        fixture = os.path.join(tmp, "changes.json")
        json.dump({"units": [
            {"name": "src/Pl/pl_act.cpp", "measures": {"matched_code": {"old": 100, "new": 90}}},
            {"name": "src/Pl/pl_skill.cpp", "measures": {"matched_code": {"old": 90, "new": 90}}},
            {"name": "main/auto_eft004_set_pl__FP4_PLWUcfffUl_text", "measures": {"matched_code": {"old": 10, "new": 1}}},
        ]}, open(fixture, "w"))
        rows = L.regression_rows(fixture)
        check("a regression is caught", len(rows), 1)
        check("the auto_ scaffold is ignored", any("auto_" in r[0] for r in rows), False)
        check("a registered auto/* unit is still tracked",
              L.regression_rows(fixture) != [] and all("main/auto/" not in r[0] for r in rows), True)
        check("a flat measure is not a regression", any(r[1] == "matched_code" and r[2] == 90 for r in rows), False)
        check("a missing changes file is not a crash", L.regression_rows(os.path.join(tmp, "nope.json")), [])

    # the per-SYMBOL regression rule (2026-09-25). A unit's `fuzzy` is an average over its symbols, so an
    # already-registered unit that is EXTENDED - a widened splits range, a head joined to its tail - falls in
    # average as weaker new bodies join it. The old gate called that a regression and refused two legitimate
    # extensions in one day (g3d_resshp: `no symbol or unit regressed: ... unit fuzzy 99.96 -> 99.26`). The
    # rule is now symbol by symbol: only a symbol the previous report HELD can regress, and a symbol it did
    # not hold is NEW and never refuses a batch.
    def old_unit_avg_regression(before, after):
        """The pre-2026-09-25 rule, kept as the oracle the fix must beat: any unit average or symbol drop."""
        rows = []
        for unit, av in after.items():
            pv = before.get(unit)
            if not pv:
                continue
            af, bf = pv.get("fuzzy"), av.get("fuzzy")
            if isinstance(af, (int, float)) and isinstance(bf, (int, float)) and bf < af - 1e-9:
                rows.append((unit, "unit fuzzy", af, bf))
            for sym, bp in (pv.get("symbols") or {}).items():
                ap = (av.get("symbols") or {}).get(sym)
                if isinstance(ap, (int, float)) and ap < bp - 1e-9:
                    rows.append((unit, sym, bp, ap))
        return rows

    # the shape the gate refused: the 21-symbol head at 99.96 % widened to the 58-function TU at 99.26 %,
    # every head symbol re-measured unchanged and 37 weaker bodies added (fn_8009A1E0 among them at 70.28).
    head = {"main/g3d/g3d_resshp": {"fuzzy": 99.95968, "matched_code": 964,
                                    "symbols": {"fn_80099724": 98.5714}}}
    extended = {"main/g3d/g3d_resshp": {"fuzzy": 99.26, "matched_code": 2108,
                                        "symbols": {"fn_80099724": 98.5714, "fn_8009A1E0": 70.28,
                                                    "fn_8009A244": 55.0, "fn_8009A2D0": 31.5}}}
    check("a unit average that fell only because it grew is not a regression",
          L.report_regressions(head, extended, []), ([], []))
    check("... but the old unit-average rule did fire on it",
          old_unit_avg_regression(head, extended) != [], True)
    check("... and unit_grew reads the new symbols as growth",
          L.unit_grew(head["main/g3d/g3d_resshp"], extended["main/g3d/g3d_resshp"]), True)

    # an existing symbol's own score dropping must still refuse, naming the symbol and both numbers
    regressed = {"main/g3d/g3d_resshp": {"fuzzy": 98.5, "matched_code": 2108,
                                         "symbols": {"fn_80099724": 91.25, "fn_8009A1E0": 70.28}}}
    check("an existing symbol that dropped is a regression",
          L.report_regressions(extended, regressed, []),
          ([("main/g3d/g3d_resshp", "fn_80099724", 98.5714, 91.25)], []))
    check("... and the new symbol beside it is never named",
          L.report_regressions(extended, regressed, [])[0][0][1], "fn_80099724")
    # growth plus a real drop is still a refusal: the symbol row wins, the average row does not double it
    grew_and_dropped = {"main/g3d/g3d_resshp": {"fuzzy": 95.0, "matched_code": 2400,
                                                "symbols": {"fn_80099724": 90.0, "fn_NEW": 20.0}}}
    check("an extension that ALSO regressed a held symbol still refuses, once, on the symbol",
          L.report_regressions(extended, grew_and_dropped, []),
          ([("main/g3d/g3d_resshp", "fn_80099724", 98.5714, 90.0)], []))

    # a unit that did NOT grow and whose average fell (matched bytes lost, no held symbol dropped) still
    # refuses at the unit level - the one place a per-symbol row cannot name the loss
    shrunk = {"main/g3d/g3d_resshp": {"fuzzy": 90.0, "matched_code": 900,
                                      "symbols": {"fn_80099724": 98.5714}}}
    check("a unit that shrank and lost its average still refuses",
          L.report_regressions(head, shrunk, []),
          ([("main/g3d/g3d_resshp", "unit fuzzy", 99.95968, 90.0)], []))
    check("... and unit_grew is false for it",
          L.unit_grew(head["main/g3d/g3d_resshp"], shrunk["main/g3d/g3d_resshp"]), False)

    # the happy paths: unchanged measurements, and a unit the previous report never held, are not regressions
    check("an unchanged unit is not a regression", L.report_regressions(head, head, []), ([], []))
    check("a brand-new unit is not a regression", L.report_regressions({}, extended, []), ([], []))
    check("an empty snapshot on both sides is not a regression", L.report_regressions({}, {}, []), ([], []))

    # --allow-regression still authorises exactly the unit it names, and nothing else
    check("an authorised drop leaves the unauthorised list empty",
          L.report_regressions(extended, regressed, ["g3d_resshp"])[0], [])
    check("... and is reported as authorised",
          L.report_regressions(extended, regressed, ["g3d_resshp"])[1],
          [("main/g3d/g3d_resshp", "fn_80099724", 98.5714, 91.25)])
    check("an allowance that does not name the unit does not authorise",
          len(L.report_regressions(extended, regressed, ["SomeOther/file.cpp"])[0]), 1)
    check("... and nothing is authorised by it",
          L.report_regressions(extended, regressed, ["SomeOther/file.cpp"])[1], [])


def test_pathspec_commit(c):
    """The pathspec commit leaves another stream's staged edit alone."""
    check = c.check
    # `land` commits with a pathspec. `git commit` with none takes the whole index, which is how another
    # stream's staged `tools/units/langcheck.py` landed under two unrelated unit commits on 2026-09-23
    # (`85f3d4b5`, `d50fdd32`). The proof is a real repo, run through the real `land_stageable` and the real
    # commit helper: the batch's paths are committed, the foreign edit is not, and it is still staged
    # afterwards. A rename's deletion is part of the batch, so both of its paths go in the pathspec.
    with testing.temp_dir() as tmp:
        repo_git(tmp, "init", "-q")
        repo_git(tmp, "checkout", "-q", "-b", "main")
        for name in ("src/batch.c", "src/old.c", "tools/units/langcheck.py"):
            os.makedirs(os.path.dirname(os.path.join(tmp, name)), exist_ok=True)
            with open(os.path.join(tmp, name), "w", encoding="utf-8") as fh:
                fh.write("base\n")
        repo_git(tmp, "add", "-A")
        repo_git(tmp, "commit", "-q", "-m", "base")
        with open(os.path.join(tmp, "src/batch.c"), "w", encoding="utf-8") as fh:
            fh.write("the batch\n")
        repo_git(tmp, "mv", "src/old.c", "src/new.c")   # a rename: its deletion belongs to the batch too
        with open(os.path.join(tmp, "tools/units/langcheck.py"), "w", encoding="utf-8") as fh:
            fh.write("another stream\n")
        repo_git(tmp, "add", "tools/units/langcheck.py")  # foreign, staged by another worker
        rows = L.changed_status(tmp)
        check("a rename reports both of its paths",
              ("src/old.c" in [p for _c, p in rows] and "src/new.c" in [p for _c, p in rows]), True)
        stageable = L.land_stageable(["batch", "old", "new"], rows)
        check("the tracked tool edit is not part of the batch", "tools/units/langcheck.py" in stageable, False)
        check("the foreign staged edit is named", L.staged_elsewhere(tmp, stageable), ["tools/units/langcheck.py"])
        L.stage_batch(tmp, stageable)
        msg_file = os.path.join(tmp, "msg.txt")
        with open(msg_file, "w", encoding="utf-8") as fh:
            fh.write("land: the batch\n")
        p = L.commit_pathspec(tmp, msg_file, stageable)
        check("the pathspec commit succeeds", p.returncode, 0)
        check("the batch's file is committed", repo_git(tmp, "show", "HEAD:src/batch.c"), "the batch")
        check("the rename's new path is committed",
              L.run(["git", "cat-file", "-e", "HEAD:src/new.c"], tmp).returncode, 0)
        check("the rename's deletion is committed",
              L.run(["git", "cat-file", "-e", "HEAD:src/old.c"], tmp).returncode != 0, True)
        check("the foreign edit is NOT committed",
              repo_git(tmp, "show", "HEAD:tools/units/langcheck.py"), "base")
        check("... and is still staged", repo_git(tmp, "diff", "--cached", "--name-only"),
              "tools/units/langcheck.py")
        check("... and still uncommitted", repo_git(tmp, "status", "--porcelain").startswith("M"), True)


def test_rule_rows(c):
    """Row 8's deletion, rule 10 add-only, the data-closure allowance, rule 12."""
    check = c.check
    # gate row 8 (the `rule 7 deferred` escape's growth) is deleted (2026-10-05): rule 7 is the lint's (row 5)
    check("rule7: no gate row judges the `rule 7 deferred` escape any more",
          (hasattr(L, "rule7_defer_growth"), hasattr(L, "rule7_row"),
           any(getattr(r, "__name__", "") == "rule7_row" for r in L.PRE_BUILD)), (False, False, False))

    # --- rule 10: the row is ADD-only, like the lint's `--diff` ------------------------------------
    # The keys are `vtableaudit.violation_rows`'s rename-stable shape: a run by its range (an address is
    # unique in the DOL and a re-home keeps it), a `ref:` by the path the tree now spells.
    existing = {"run:.data:805D4D38": {"unit": "ai/fn_802CC794",
                                       "where": "ai/fn_802CC794.cpp .data"},
                "ref:src/old/unit.cpp:9:OldVTable": {"unit": "old/unit",
                                                      "where": "src/old/unit.cpp:9 assigns OldVTable"}}
    same = dict(existing, **{"ref:src/new/unit.cpp:3:NewVTable":
                             {"unit": "new/unit", "where": "src/new/unit.cpp:3 assigns NewVTable"}})
    check("rule10: an unchanged set (existing violations grandfathered) adds nothing",
          L.rule10_growth(existing, existing, ["new/unit"]), ([], []))
    added, touched = L.rule10_growth(existing, same, ["new/unit"])
    check("rule10: a batch that ADDS a violation is refused",
          added, ["ref:src/new/unit.cpp:3:NewVTable"])
    check("... and the row prints the batch units' violations even when it passes",
          touched, ["src/new/unit.cpp:3 assigns NewVTable"])
    check("rule10: a violation that disappears is not an addition",
          L.rule10_growth(same, existing, ["new/unit"]), ([], []))
    check("rule10: a batch touching a file that already has one passes",
          L.rule10_growth(existing, existing, ["ai/fn_802CC794"]),
          ([], ["ai/fn_802CC794.cpp .data"]))

    # --- rule 10 identity pairing (2026-10-05): the row decides with `vtableaudit.diff_rows`, so a `run:` key that
    # moved because the run's first word stopped resolving is SHIFTED, never added; a real new run still refuses.
    def run_row(addr, words, unit="sound/sound_obj", section=".data"):
        return {"unit": unit, "kind": "run", "section": section, "address": addr, "words": words,
                "where": "%s %s 0x%08X" % (unit, section, addr)}
    def ref_row(line, symbol="lbl_80597DF8"):
        return {"unit": "sound/sound_obj", "kind": "ref", "file": "src/sound/sound_obj.cpp", "symbol": symbol,
                "where": "src/sound/sound_obj.cpp:%d assigns %s" % (line, symbol)}
    base_runs = {"run:.data:80598038": run_row(0x80598038, 6),
                 "ref:src/sound/sound_obj.cpp:767:lbl_80597DF8": ref_row(767)}
    moved = {"run:.data:8059803C": run_row(0x8059803C, 5),
             "ref:src/sound/sound_obj.cpp:767:lbl_80597DF8": base_runs["ref:src/sound/sound_obj.cpp:767:lbl_80597DF8"]}
    check("rule10 pairing: a run whose start moved by a word inside the old run is SHIFTED, not added",
          L.rule10_growth(base_runs, moved, [])[0], [])
    fresh = dict(base_runs, **{"run:.data:805B2328": run_row(0x805B2328, 4)})
    check("rule10 pairing: a genuinely new run (no removed run overlaps it) is still refused",
          L.rule10_growth(base_runs, fresh, [])[0], ["run:.data:805B2328"])
    grown = {"run:.data:805FB808": run_row(0x805FB808, 630)}
    check("rule10 pairing: a run that GREW over a removed run (the 850127ccb recut: 630 words over 7) is an addition",
          L.rule10_growth({"run:.data:805FBD68": run_row(0x805FBD68, 7)}, grown, [])[0], ["run:.data:805FB808"])
    beside = dict(base_runs, **{"run:.data:8059803C": run_row(0x8059803C, 5)})
    check("rule10 pairing: a new run overlapping a run that is STILL there is an addition (only a removed run pairs)",
          L.rule10_growth(base_runs, beside, [])[0], ["run:.data:8059803C"])
    other_sec = {"run:.rodata:8059803C": run_row(0x8059803C, 5, section=".rodata")}
    check("rule10 pairing: an overlap in another section does not pair",
          L.rule10_growth({"run:.data:80598038": run_row(0x80598038, 6)}, other_sec, [])[0],
          ["run:.rodata:8059803C"])
    renum = {"run:.data:80598038": run_row(0x80598038, 6),
             "ref:src/sound/sound_obj.cpp:770:lbl_80597DF8": ref_row(770)}
    check("rule10 pairing: a `ref:` key whose line moved (same file and symbol) is SHIFTED, not added",
          L.rule10_growth(base_runs, renum, [])[0], [])
    newsym = {"run:.data:80598038": run_row(0x80598038, 6),
              "ref:src/sound/sound_obj.cpp:770:lbl_80597DFC": ref_row(770, "lbl_80597DFC")}
    check("rule10 pairing: a `ref:` key for a different symbol is still an addition",
          L.rule10_growth(base_runs, newsym, [])[0], ["ref:src/sound/sound_obj.cpp:770:lbl_80597DFC"])
    import tools.units.vtableaudit as _vta
    with mock.patch.object(_vta, "sweep", lambda main, text_ref=None: {}), \
            mock.patch.object(_vta, "violation_rows", lambda s, rename=None: {"run:.data:80598038": run_row(0x80598038, 6,
                                                                                                    unit="sound/x.cpp")}):
        snap = L.rule10_violations(".")
    check("rule10 pairing: the gate's snapshot keeps the span `diff_rows` pairs on (section, address, words)",
          {k: (v["unit"], v.get("section"), v.get("address"), v.get("words")) for k, v in snap.items()},
          {"run:.data:80598038": ("sound/x", ".data", 0x80598038, 6)})
    two_new = dict(moved, **{"run:.data:80598050": run_row(0x80598050, 2)})
    check("rule10 pairing: one removed run pairs with ONE added run - the second overlapping addition still refuses",
          L.rule10_growth(base_runs, two_new, [])[0], ["run:.data:80598050"])
    # a recut's re-owned run: credited by `diff_rows` (the base side's `owners` row) and PRINTED by the row
    import tools.units.landing.rows.rules as _rules
    import types as _types
    owners = {"owners:base": {"kind": "owners", "unit": "", "where": "",
                              "owners": [(0x80598000, 0x80599000, "lobby/lb_server_sel_trans.cpp")], "matching": []}}
    after_run = {"run:.data:80598038": run_row(0x80598038, 6, unit="Network/NetworkStreamSink")}
    checks_seen = []
    fake = _types.SimpleNamespace(extra={"rule10_before": owners}, main=".", unit_units=["Network/NetworkStreamSink"],
                                  check=lambda name, ok, **kw: checks_seen.append(ok))
    out = io.StringIO()
    with mock.patch.object(_rules, "rule10_violations", lambda main, text_ref=None: after_run), \
            contextlib.redirect_stdout(out):
        _rules.rule10_row(fake)
    check("rule10: a re-owned run passes the row and the credit is printed with its old owner",
          (checks_seen, "1 re-owned" in out.getvalue(),
           "run:.data:80598038 <- lobby/lb_server_sel_trans.cpp" in out.getvalue()), ([True], True, True))

    # --- the data-closure row: ADD-only over (unit, orphan address) pairs; datagap's own selftest has the
    # end-to-end fixtures (real objects), this pins the allowance plumbing and the row's decision shape.
    rec = {"unit": "new/unit", "name": "lbl_80500040", "section": ".rodata", "address": 0x80500040, "sites": 2}
    key = dg.orphan_key("new/unit", ".rodata", 0x80500040)
    check("orphan: a new (unit, orphan) pair is refused",
          len(dg.orphan_verdict([], {key: rec}, [])["added"]), 1)
    check("orphan: the same pair at the base is pre-existing debt, reported not refused",
          dg.orphan_verdict([key], {key: rec}, [])["added"], [])
    L.set_allow_orphan([" 0x80500040 ", "", None])
    check("orphan: set_allow_orphan trims and drops blanks", L.state.ALLOW_ORPHAN, ["0x80500040"])
    check("orphan: a recorded allowance excuses exactly that address",
          dg.orphan_verdict([], {key: rec}, [], L.state.ALLOW_ORPHAN)["added"], [])
    L.set_allow_orphan(["0x80500044"])
    check("orphan: an allowance that matches nothing keeps the refusal",
          len(dg.orphan_verdict([], {key: rec}, [], L.state.ALLOW_ORPHAN)["added"]), 1)
    L.set_allow_orphan([])
    check("orphan: a shrunk claim is a refusal with no pair involved",
          len(dg.orphan_verdict([], {}, [(".rodata", 0x80500008, 0x8050000C)])["added"]), 1)

    # --- rule 12: the style-lint row's allowance, applied to stylelint's own --diff JSON -----------
    # Rule 12 is refused inside the style lint, so `--allow-rule12 <token>` is applied to that row's
    # `added`/`detail` delta. The token is the at-fault symbol name `--list-added` prints.
    added12 = [{"rule": 12, "file": "src/Pl/pl_act_step.cpp", "added": 1, "before": 0, "after": 1}]
    detail12 = [{"rule": 12, "file": "src/Pl/pl_act_step.cpp", "line": 9,
                 "token": "pl_frame_window_44", "detail": "unowned data"}]
    check("rule12: an addition with no allowance is refused",
          L.rule12_verdict(added12, detail12, []), (False, [], ["pl_frame_window_44"], []))
    check("rule12: the named token is excused",
          L.rule12_verdict(added12, detail12, ["pl_frame_window_44"]),
          (True, ["pl_frame_window_44"], [], []))
    check("rule12: an allowance that matches nothing keeps the refusal",
          L.rule12_verdict(added12, detail12, ["some_other_symbol"]),
          (False, [], ["pl_frame_window_44"], []))
    check("rule12: a count with fewer named tokens refuses",
          L.rule12_verdict([{"rule": 12, "file": "a.cpp", "added": 2, "before": 0, "after": 2}],
                                detail12, ["pl_frame_window_44"])[0], False)
    check("rule12: another rule's addition is never excusable",
          L.rule12_verdict([{"rule": 2, "file": "a.cpp", "added": 1, "before": 0, "after": 1}],
                                detail12, ["pl_frame_window_44"])[0], False)
    check("rule12: a clean delta has nothing to excuse", L.rule12_verdict([], [], []),
          (True, [], [], []))
    L.set_allow_rule12([" pl_frame_window_44 ", "", None])
    check("rule12: set_allow_rule12 trims and drops blanks", L.state.ALLOW_RULE12,
          ["pl_frame_window_44"])
    L.set_allow_rule12([])


def test_land_flow_refusals(c):
    """The real `land` under a stand-in gate: pre-flight, scratch, foreign paths, named and kinded refusals."""
    check = c.check
    with testing.temp_dir() as tmp:
        # the pre-flight: a foreign path ALREADY in the tree (not during the build) is named - with a likely
        # cause when it looks like lane scratch - and refused BEFORE the expensive gate runs.
        repo_git(tmp, "init", "-q")
        repo_git(tmp, "checkout", "-q", "-b", "main")
        os.makedirs(os.path.join(tmp, "src"), exist_ok=True)
        with open(os.path.join(tmp, "src", "batch.c"), "w", encoding="utf-8") as fh:
            fh.write("base\n")
        repo_git(tmp, "add", "-A")
        repo_git(tmp, "commit", "-q", "-m", "base")
        os.makedirs(os.path.join(tmp, ".tmp-mwcc", "upstream"), exist_ok=True)
        with open(os.path.join(tmp, ".tmp-mwcc", "upstream", "x.c"), "w", encoding="utf-8") as fh:
            fh.write("a clone inside MAIN\n")
        called = []

        def recording_verify(*_a, **_k):
            called.append(True)
            return 0

        buf, err = io.StringIO(), io.StringIO()
        with mock.patch.object(L.gate, "verify", recording_verify), \
                contextlib.redirect_stdout(buf), contextlib.redirect_stderr(err):
            code = L.land(tmp, ["Pl/pl_act"], None, no_build=True, subject="x")
        check("preflight: a foreign path before the build refuses early", code, 1)
        check("... and the expensive gate never ran", called, [])
        check("... the answer line is a REFUSED", buf.getvalue().startswith("REFUSED"), True)
        check("... the pre-flight names the planted path", ".tmp-mwcc/upstream/x.c" in buf.getvalue(), True)
        check("... and the likely cause (a lane launched in MAIN)", "temporary output" in buf.getvalue(), True)
        check("... and nothing was committed", repo_git(tmp, "show", "HEAD:src/batch.c"), "base")

    with testing.temp_dir() as tmp:
        # (a) scratch appears during the build: the batch lands, the scratch is never staged or committed, and
        # the caller's dump is left in the tree - the tolerance is named, not silent
        code, out, err, _base = land_fixture(tmp, fake_verify_with(write_scratch))
        check("scratch during the build: the landing is not refused", code, 0)
        check("... the answer line says LANDED", L.answer_line(out).startswith("LANDED"), True)
        check("... the batch is committed", repo_git(tmp, "show", "HEAD:src/batch.c"), "the batch")
        check("... the scratch is NOT committed",
              L.run(["git", "cat-file", "-e", "HEAD:d910.json"], tmp).returncode != 0, True)
        check("... nothing is left staged", repo_git(tmp, "diff", "--cached", "--name-only"), "")
        check("build scratch is confined to the verification checkout", os.path.exists(os.path.join(tmp, "d910.json")), False)

    with testing.temp_dir() as tmp:
        # (b) the index already holds the scratch (the landing flow's `git add -A` did it): `land` de-indexes
        # it, so the commit can never carry a path the batch did not receive
        code, out, err, _base = land_fixture(tmp, fake_verify_with(lambda main: None), stage_scratch=True)
        check("a staged scratch does not block the landing", code, 0)
        check("... the answer line says LANDED", L.answer_line(out).startswith("LANDED"), True)
        check("... the batch is committed", repo_git(tmp, "show", "HEAD:src/batch.c"), "the batch")
        check("... the staged scratch is de-indexed and never committed",
              L.run(["git", "cat-file", "-e", "HEAD:d910.json"], tmp).returncode != 0, True)
        check("... and the pre-staged scratch stays staged",
              repo_git(tmp, "diff", "--cached", "--name-only"), "d910.json")
        check("... the file itself survives",
              open(os.path.join(tmp, "d910.json"), encoding="utf-8").read(), "staged by another step\n")

    with testing.temp_dir() as tmp:
        def modify_candidate(tree):
            _write_files(tree, {"src/batch.c": "different after verification\n"})
        code, out, _, head = land_fixture(tmp, fake_verify_with(modify_candidate))
        check("a mutation during verification refuses", (code, "verification changed" in out), (1, True))
        check("the caller still has the original commit", repo_git(tmp, "rev-parse", "HEAD"), head)

    with testing.temp_dir() as tmp:
        # (c) a foreign path outside the batch that appears during the build is refused loudly - the tolerance is
        # tool scratch only, and it does not swallow the refusal when scratch appears beside it
        code, out, _err, base_sha = land_fixture(tmp, fake_verify_with(write_foreign_root))
        check("a foreign root file during the build is refused", code, 1)
        check("... the refusal names it", "verification changed candidate inputs: NOTES.md" in out, True)
        check("... the refused batch is not committed", repo_git(tmp, "rev-parse", "HEAD"), base_sha)
        check("... and its message is cleared", os.path.exists(L.land_message_path(tmp)), False)

    with testing.temp_dir() as tmp:
        code, out, _err, base_sha = land_fixture(tmp, fake_verify_with(write_foreign))
        check("a foreign ground-truth edit is refused", code, 1)
        check("... the refusal names it",
              "verification changed candidate inputs: config/RMHE08/build.sha1" in out, True)
        check("... the refused batch is not committed", repo_git(tmp, "rev-parse", "HEAD"), base_sha)

    with testing.temp_dir() as tmp:
        code, out, err, base_sha = land_fixture(tmp, fake_verify_with(write_both))
        check("foreign + scratch together is still refused", code, 1)
        check("... and the foreign path is the one named",
              "verification changed candidate inputs: config/RMHE08/build.sha1" in out, True)
        check("... the refused batch is not committed", repo_git(tmp, "rev-parse", "HEAD"), base_sha)
        check("... and scratch is confined to the candidate", os.path.isfile(os.path.join(tmp, "d910.json")), False)

    with testing.temp_dir() as tmp:
        # (d) a failing gate NAMES itself: the 2026-09-25 `proposal/800916FC` refusal printed only "the gate
        # failed - nothing staged or committed" while its lint row showed stylelint's trailing legend, so the
        # reader hunted for a defect that was not there. Both halves are asserted here - the check's name, what
        # it printed, and that a passing gate lands.
        stylelint_row = "style lint (§6.5) adds no violation"
        failing = [("ground truth (build.sha1 == the DOL's hash)", True, "", ""),
                   (stylelint_row, False,
                    "exit 1: the batch adds 3 section 6.5 violation(s) over 2 changed file(s):; "
                    "+3 rule 2  src/ef/eft029.cpp  (0 -> 3)", "")]
        named = L.failing_checks(failing)
        check("a failing gate produces one line per failed check", len(named), 1)
        check("... it names the check", named[0].startswith(stylelint_row + " [GATE]:"), True)
        check("... and what the check printed", "+3 rule 2 src/ef/eft029.cpp" in named[0], True)
        check("... a passing check is not reported", "ground truth" in named[0], False)
        check("... a gate failure carries its KIND", "[GATE]" in named[0], True)
        check("... and its remedy", "remedy:" in named[0], True)
        green = [("ground truth (build.sha1 == the DOL's hash)", True, "", "")]
        check("an all-green gate reports nothing", L.failing_checks(green), [])
        check("a bare failed gate keeps the old wording",
              L.land_decision(False, ["src/Pl/pl_act.cpp"]),
              ("refuse", "the gate failed - nothing staged or committed"))
        named_reason = L.land_decision(False, ["src/Pl/pl_act.cpp"], named,
                                     L.kinds_from_failures(named))[1]
        check("a failed gate refuses and names the check",
              L.land_decision(False, ["src/Pl/pl_act.cpp"], named)[0], "refuse")
        check("... the refusal carries the check's name", stylelint_row in named_reason, True)
        check("... and what it printed", "+3 rule 2" in named_reason, True)
        check("... and names the kind it failed as", "the gate failed" in named_reason, True)
        check("... and the per-check line carries [GATE]", "[GATE]" in named_reason, True)
        check("kinds_from_failures reads the gate tag", L.kinds_from_failures(named), {L.KIND_GATE})
        check("a full set of passing gates lands",
              L.land_decision(True, ["src/Pl/pl_act.cpp"], L.failing_checks(green)), ("commit", ""))
        code, out, _err, _base = land_fixture(tmp, fake_verify_with(lambda main: None, gate_code=1,
                                                                  gate_problems=named))
        check("a red gate never reaches git commit", code, 1)
        check("... the answer line is a refusal", out.startswith("REFUSED"), True)
        check("... and it names the failing check", stylelint_row in out, True)
        check("... and what the check printed", "+3 rule 2" in out, True)
        check("... and the batch file is still uncommitted",
              repo_git(tmp, "status", "--porcelain").startswith("M"), True)

    # a BOOKKEEPING failure (the batch is fine, the landing's own state is stale) must read differently:
    # its remedy is printed, and the refusal never says "the gate failed", so a reader does not treat a
    # released branch or a stale base as a defective batch (2026-09-26 case (a)).
    bk_row = ("every unit's branch carries its work as commits", False,
              "no commits of its own on the branch", "", L.KIND_BOOKKEEPING,
              "restore the branch from refs/rescue/<slug>, then re-run")
    bk_named = L.failing_checks([bk_row])
    check("a bookkeeping failure names its KIND", "[BOOKKEEPING]" in bk_named[0], True)
    check("... and prints its remedy", "restore the branch from refs/rescue" in bk_named[0], True)
    check("... and does not call the batch bad", "the batch itself is bad" in bk_named[0], False)
    check("kinds_from_failures reads the bookkeeping tag", L.kinds_from_failures(bk_named), {L.KIND_BOOKKEEPING})
    check("... and both tags together", L.kinds_from_failures(named + bk_named), {L.KIND_GATE, L.KIND_BOOKKEEPING})
    bk_reason = L.land_decision(False, ["src/Pl/pl_act.cpp"], bk_named,
                              L.kinds_from_failures(bk_named))[1]
    check("a bookkeeping refusal still refuses", bk_reason.startswith("BOOKKEEPING refusal"), True)
    check("... says the batch itself passed", "the batch itself passed" in bk_reason, True)
    check("... never says the gate failed", "the gate failed" in bk_reason, False)
    check("... and names the failing check and its remedy",
          "every unit's branch carries its work as commits" in bk_reason and "remedy:" in bk_reason, True)
    mixed_reason = L.land_decision(False, ["src/Pl/pl_act.cpp"], named + bk_named,
                                 L.kinds_from_failures(named + bk_named))[1]
    check("a mixed refusal names both kinds",
          "GATE" in mixed_reason and "BOOKKEEPING" in mixed_reason, True)
    check("failure_summary names the gate kind for a gate-only failure",
          "(GATE:" in L.failure_summary(failing), True)
    check("... and never says 'the gate failed' for a bookkeeping-only failure",
          "the gate failed" in L.failure_summary([bk_row]), False)
    check("... and a bookkeeping-only summary says the batch passed",
          "the batch itself passed" in L.failure_summary([bk_row]), True)




SPLIT_BASE = {"configure.py": "Object(NonMatching, 'nw4r/old.cpp')\n",
              "config/RMHE08/splits.txt": "nw4r/old.cpp:\n",
              "config/RMHE08/symbols.txt": "fn_80504A3C = .text:0x80504A3C; // type:function size:0x4\n",
              "src/nw4r/old.cpp": "// the unit being split\n",
              "src/nw4r/old.h": "// the full header\n",
              "docs/nw4r.md": "# nw4r\n",
              "tools/units/other.py": "# another stream's tool\n",
              ".gitignore": ".pi/\n"}


def _write_files(tmp, files):
    """Write `files` (repo-relative path -> text, LF) into the working tree without staging or committing them."""
    for rel, text in files.items():
        path = os.path.join(tmp, *rel.split("/"))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(text)


def split_repo(tmp, foreign_tool=False):
    """The 2026-10-14 split, shrunk: one unit cut into two with new headers, the old source deleted, configure.py,
    splits.txt, a doc and the old header (now a compatibility header) edited - all BEFORE `record-base` - and
    symbols.txt renamed after it, so the base's dirty snapshot holds only part of the batch. `foreign_tool` adds
    a tracked tools/ edit no `--units` entry names. -> the base commit."""
    repo_git(tmp, "init", "-q")
    repo_git(tmp, "checkout", "-q", "-b", "main")
    _write_tree(tmp, SPLIT_BASE)                  # writes and commits the base
    _write_files(tmp, {"configure.py": "Object(NonMatching, 'nw4r/ut_a.cpp')\nObject(NonMatching, 'nw4r/ut_b.cpp')\n",
                      "config/RMHE08/splits.txt": "nw4r/ut_a.cpp:\nnw4r/ut_b.cpp:\n",
                      "src/nw4r/ut_a.cpp": "// a\n", "src/nw4r/ut_a.h": "// a\n",
                      "src/nw4r/ut_b.cpp": "// b\n", "src/nw4r/ut_b.h": "// b\n",
                      "src/nw4r/old.h": "#include \"nw4r/ut_a.h\"\n", "docs/nw4r.md": "# nw4r (split)\n"})
    os.remove(os.path.join(tmp, "src", "nw4r", "old.cpp"))
    if foreign_tool:
        _write_files(tmp, {"tools/units/other.py": "# another stream's in-flight edit\n"})
    L.record_base(tmp)
    _write_files(tmp, {"config/RMHE08/symbols.txt": "ut_TextWriterBase = .text:0x80504A3C; // type:function size:0x4\n"})
    return repo_git(tmp, "rev-parse", "HEAD")


def test_already_applied_commits_every_measured_path(c):
    """--already-applied commits every changed batch path the gate measured, or refuses and lists the rest."""
    check = c.check
    units = ["nw4r/ut_a", "nw4r/ut_b", "src/nw4r", "configure.py", "config/RMHE08/splits.txt",
             "config/RMHE08/symbols.txt", "docs/nw4r.md"]
    with testing.temp_dir() as tmp:
        base_sha = split_repo(tmp)
        check("split: the base snapshot holds only part of the batch (the heuristic is false)",
              L.looks_already_applied(L.changed_status(tmp), L.base_dirty_paths(tmp)), False)
        buf = io.StringIO()
        seen_message = []
        inner_verify = fake_verify_with(lambda main: None)

        def recording_verify(*args, **kwargs):
            seen_message.append(kwargs.get("message"))
            return inner_verify(*args, **kwargs)

        with mock.patch.object(L.gate, "verify", recording_verify), \
                contextlib.redirect_stdout(buf), contextlib.redirect_stderr(io.StringIO()):
            code = L.land(tmp, units, None, no_build=True, subject="game/nw4r: split", already_applied=True)
        check("split: --already-applied lands", (code, L.answer_line(buf.getvalue())[:6]), (0, "LANDED"))
        check("land hands its --message to the gate, so the subject row lints the committed text",
              seen_message, ["game/nw4r: split"])
        check("... and the commit carries that subject", repo_git(tmp, "log", "-1", "--format=%s"), "game/nw4r: split")
        committed = sorted(repo_git(tmp, "diff", "--name-status", base_sha, "HEAD").splitlines())
        check("split: the commit carries the registration, the new headers, the deletion, the doc and the rename",
              committed, sorted(["M\tconfigure.py", "M\tconfig/RMHE08/splits.txt", "M\tconfig/RMHE08/symbols.txt",
                                 "D\tsrc/nw4r/old.cpp", "M\tsrc/nw4r/old.h", "A\tsrc/nw4r/ut_a.cpp",
                                 "A\tsrc/nw4r/ut_a.h", "A\tsrc/nw4r/ut_b.cpp", "A\tsrc/nw4r/ut_b.h",
                                 "M\tdocs/nw4r.md"]))
        check("split: nothing is left behind in the tree", repo_git(tmp, "status", "--porcelain", "-uall"), "")
    with testing.temp_dir() as tmp:
        base_sha = split_repo(tmp, foreign_tool=True)
        buf = io.StringIO()
        with mock.patch.object(L.gate, "verify", fake_verify_with(lambda main: None)), \
                contextlib.redirect_stdout(buf), contextlib.redirect_stderr(io.StringIO()):
            code = L.land(tmp, units, None, no_build=True, subject="game/nw4r: split", already_applied=True)
        answer = L.answer_line(buf.getvalue())
        check("the named split lands beside an unrelated tool edit", (code, answer[:6]), (0, "LANDED"))
        check("the committed tool is still the base version", repo_git(tmp, "show", "HEAD:tools/units/other.py"),
              repo_git(tmp, "show", base_sha + ":tools/units/other.py"))
        check("... and leaves the edit in the tree", repo_git(tmp, "status", "--porcelain", "tools"),
              "M tools/units/other.py")
    check("left_behind: a scratch dump, an outside path and a base-dirty path are not reported",
          L.left_behind([("??", "d910.json"), ("??", "orig/x.dol"), (" M", "docs/a.md"), (" M", "tools/x.py")],
                        [], {"docs/a.md"}), ["tools/x.py"])


def test_isolated_header_and_source(c):
    with testing.temp_dir() as root:
        fx = testing.GitFixture(root).init()
        fx.commit({".gitignore": ".pi/\n", "src/demo.c": "base\n", "src/other.c": "independent\n"}, "base")
        L.record_base(root)
        _write_files(root, {"src/demo.c": '#include "required.h"\n', "src/required.h": "/* header */\n",
                            "src/other.c": "#error unrelated edit\n", "docs/other.md": "unrelated index entry\n"})
        repo_git(root, "add", "src/required.h", "docs/other.md")
        def verify(tree, *args, **kw):
            if not pathlib.Path(tree, "src/required.h").is_file():
                kw["problems"].append("missing required.h")
                return 1
            c.check("verification reads the unrelated source from HEAD",
                    pathlib.Path(tree, "src/other.c").read_text().strip(), "independent")
            L.write_land_message(tree, "game/demo: include required header\n")
            return 0
        with mock.patch.object(L.gate, "verify", verify), contextlib.redirect_stdout(io.StringIO()):
            c.check("an omitted dependency refuses", L.land(root, ["src/demo.c"], None, True), 1)
            c.check("both named paths land", L.land(root, ["src/demo.c", "src/required.h"], None, True), 0)
        c.check("only the verified source and header landed", repo_git(root, "diff", "--name-only", "HEAD^", "HEAD").splitlines(),
                ["src/demo.c", "src/required.h"])
        c.check("the unrelated index entry survives", repo_git(root, "diff", "--cached", "--name-only"), "docs/other.md")
        c.check("the unrelated working copy survives", repo_git(root, "diff", "--name-only"), "src/other.c")


def test_command_detail(c):
    """The head of a linter's output, the FAILED target of ninja's."""
    check = c.check
    # `command_detail` is the detail a FAILED lint row carries: stylelint prints its findings FIRST and its
    # "not enforced: ..." legend LAST, so the old `output[-300:]` showed the legend and hid the violation.
    stylelint_out = ("stylelint: the batch adds 3 section 6.5 violation(s) over 2 changed file(s):\n"
                     "  +3 rule 2  src/ef/eft029.cpp  (0 -> 3)\n"
                     "  not enforced: rule 7 under src/auto/ (temporary grandfather: legacy scaffolding\n"
                     "       with bodies, until the auto/ migration lands)\n"
                     "  not enforced: rule 7 for a file with no bodies yet (a stub has nothing to name)\n")
    detail = L.command_detail(subprocess.CompletedProcess([], 1, stdout=stylelint_out, stderr=""))
    check("a failed lint row carries the violation", "+3 rule 2  src/ef/eft029.cpp" in detail, True)
    check("... and its exit code", "exit 1" in detail, True)
    check("... not just the legend", "temporary grandfather" in detail, False)
    check("a clean lint row says so",
          L.command_detail(subprocess.CompletedProcess([], 0, stdout="ok\n", stderr="")), "exit 0: ok")
    check("an empty output is not a crash",
          L.command_detail(subprocess.CompletedProcess([], 3, stdout="", stderr="")), "no output (exit 3)")

    # A failing `ninja` reported only `ninja: build stopped: subcommand failed.` for a whole session of gate
    # runs (2026-09-26, `ef/fn_8030681C` refused four times). Its head is `[N/M]` progress and its tail is
    # that summary, so neither end names the reason - the `FAILED: <target>` line in the middle does. The
    # detail must therefore prefer the failed outputs over either end of the output.
    ninja_out = ("[91/240] cxx src/ef/fn_8030681C.cpp\n"
                 "FAILED: build/RMHE08/src/ef/fn_8030681C.o\n"
                 "src/ef/fn_8030681C.cpp(12): error: identifier \"EftWork\" is undefined\n"
                 "ninja: build stopped: subcommand failed.\n")
    ninja_detail = L.command_detail(subprocess.CompletedProcess([], 1, stdout=ninja_out, stderr=""))
    check("a failed ninja row names the FAILED target",
          "FAILED: build/RMHE08/src/ef/fn_8030681C.o" in ninja_detail, True)
    check("... not the progress line", "[91/240]" in ninja_detail, False)
    check("... and not just 'build stopped'", ninja_detail.rstrip().endswith("subcommand failed."), False)


def test_record_base(c):
    """The dirty snapshot, branch_commits, rescue refs."""
    check = c.check
    # the snapshot the guard reads: `record_base` must capture what was dirty when it ran, so a path the
    # batch edits afterwards is batch material and one that was dirty before it is foreign. CLAUDE.md is an
    # ordinary tracked file here: an edit to it is foreign when dirty at the base and stageable when named.
    with testing.temp_dir() as tmp:
        repo_git(tmp, "init", "-q")
        repo_git(tmp, "checkout", "-q", "-b", "main")
        os.makedirs(os.path.join(tmp, "src"), exist_ok=True)
        with open(os.path.join(tmp, "src", "a.c"), "w", encoding="utf-8") as fh:
            fh.write("base\n")
        with open(os.path.join(tmp, "CLAUDE.md"), "w", encoding="utf-8") as fh:
            fh.write("base agents\n")
        repo_git(tmp, "add", "-A")
        repo_git(tmp, "commit", "-q", "-m", "base")
        with open(os.path.join(tmp, "src", "a.c"), "w", encoding="utf-8") as fh:
            fh.write("foreign\n")
        data = L.record_base(tmp)
        for label, snapshot, expected in (
                ("recorded snapshot", data, True),
                ("another checkout", dict(data, worktree=tmp + "-other"), False),
                ("another revision", dict(data, base="0" * 40), False),
                ("legacy snapshot", {"base": data["base"]}, False)):
            batch = L.Batch(main=tmp, units=[], unit_units=[], base=data["base"], recorded=snapshot)
            L.base_row(batch)
            check("baseline identity: " + label, batch.ok, expected)
        check("record_base snapshots the dirty set", data.get("dirty_at_base"), ["src/a.c"])
        check("the snapshot is read back", L.base_dirty_paths(tmp), {"src/a.c"})
        with open(os.path.join(tmp, "CLAUDE.md"), "w", encoding="utf-8") as fh:
            fh.write("base agents\nedited\n")
        check("a CLAUDE.md edit dirty at the base is foreign, like any file",
              "CLAUDE.md" in (L.record_base(tmp).get("dirty_at_base") or []), True)
        check("... and a CLAUDE.md edit the batch names is stageable with no special casing",
              "CLAUDE.md" in L.land_stageable(["CLAUDE.md"], L.changed_status(tmp), L.base_dirty_paths(tmp)), True)
        check("... and one the batch does not name, dirty at the base, is left alone",
              "CLAUDE.md" in L.land_stageable(["src/a.c"], L.changed_status(tmp), L.base_dirty_paths(tmp)), False)



def test_checkout_cli(c):
    check = c.check
    with testing.temp_dir() as tmp:
        primary = os.path.join(tmp, "primary")
        work = os.path.join(tmp, "matching")
        os.mkdir(primary)
        repo_git(primary, "init", "-q")
        repo_commit(primary, "fixture")
        repo_git(primary, "worktree", "add", "-q", "-b", "matching", work)
        repo_commit(work, "worktree revision")
        with mock.patch.object(L.common, "worktree_root", return_value=L.common.worktree_root(work)), \
                contextlib.redirect_stdout(io.StringIO()):
            with mock.patch.object(sys, "argv", ["land.py", "record-base", "--json"]):
                check("record a baseline in a linked checkout", L.main(), 0)
            check("record the linked checkout's revision", L.read_base(work)["base"],
                  repo_git(work, "rev-parse", "HEAD"))
            check("leave the primary checkout's baseline alone", L.read_base(primary), {})
            with mock.patch.object(sys, "argv", ["land.py", "verify", "--units", "hud/a,hud/b"]), \
                    mock.patch.object(L.gate, "verify", return_value=0) as verify:
                check("verify from a linked checkout", L.main(), 0)
                call = verify.call_args
                check("verify the selected checkout", os.path.samefile(call.args[0], work), True)
                check("keep multiple units", call.args[1], ["hud/a", "hud/b"])
            message = L.write_land_message(work, "fixture")
            check("each checkout has its own message", os.path.exists(L.land_message_path(primary)), False)
            check("message in the linked checkout's git directory", os.path.exists(message), True)


def test_committed_baseline(c):
    with testing.temp_dir() as tree:
        repo_git(tree, "init", "-q")
        repo_commit(tree, "base")
        snapshot = L.record_base(tree)
        base = snapshot["base"]
        repo_commit(tree, "committed change")
        batch = L.Batch(main=tree, units=["f.txt"], unit_units=[], base=base, recorded=snapshot)
        L.base_row(batch)
        c.check("implicit stale baseline refuses", batch.ok, False)
        batch.checks.clear()
        batch.extra["comparison_base"] = base
        L.base_row(batch)
        c.check("explicit recorded ancestor passes", batch.ok, True)
        c.check("include the committed change", ("M", "f.txt") in L.common.verification_status(tree, base), True)


def test_band_boundary(c):
    """Rule 2 at the registration boundary."""
    check = c.check
    # --- rule 2 at the registration boundary (Backlog #1): a range this batch registers makes the
    # symbols inside it owned, so a declaration of one of them still in src/unsplit/<band>.h is now a
    # rule-2 violation - and a candidate `(10505) illegal overloading`. The old stylelint `--diff` could
    # not see it: the band header is not a changed file, so it is not in the diff's file set at all. The
    # checks below are the guard's own bar - delete `band_ownership_warnings` (or the range diff) and they
    # go red on the fixture, because the warning has to FIRE for the checks to pass.
    check("range diff: an unchanged range adds nothing",
          L.added_split_ranges([("a", ".text", 0x1000, 0x1100)], [("a", ".text", 0x1000, 0x1100)]), [])
    check("range diff: a widened range contributes only the new strip",
          L.added_split_ranges([("a", ".text", 0x1000, 0x1100)], [("a", ".text", 0x1000, 0x1200)]),
          [("a", ".text", 0x1100, 0x1200)])
    check("range diff: a brand-new unit contributes its whole block",
          L.added_split_ranges([("a", ".text", 0x1000, 0x1100)],
                             [("a", ".text", 0x1000, 0x1100), ("b", ".text", 0x2000, 0x2100)]),
          [("b", ".text", 0x2000, 0x2100)])
    check("range diff: another section is not coverage",
          L.added_split_ranges([("a", ".sdata", 0x1000, 0x1100)], [("a", ".text", 0x1000, 0x1100)]),
          [("a", ".text", 0x1000, 0x1100)])
    check("range diff: two old spans leave the hole between them",
          L.added_split_ranges([("a", ".text", 0x1000, 0x1100), ("b", ".text", 0x1200, 0x1300)],
                             [("c", ".text", 0x1000, 0x1300)]),
          [("c", ".text", 0x1100, 0x1200)])


    with testing.temp_dir() as tmp:
        repo_git(tmp, "init", "-q")
        repo_git(tmp, "checkout", "-q", "-b", "main")
        _write_tree(tmp, band_fixture)
        base_sha = repo_git(tmp, "rev-parse", "HEAD")
        # the batch: register a new unit's range and WIDEN an existing one; add a band header that declares
        # a symbol an already-registered unit owns. It does NOT touch enemy.h or widen.h.
        _write_tree(tmp, {
            "config/RMHE08/splits.txt": (
                "Sections:\n\t.text       type:code align:32\n\n"
                "existing/unit.cpp:\n\t.text       start:0x80010000 end:0x80010020\n\n"
                "new/fn_801993E0.cpp:\n\t.text       start:0x801993E0 end:0x801993F0\n"),
            "configure.py": ("config.libs = [\n    Object(NonMatching, \"new/fn_801993E0.cpp\"),\n]\n"),
            "src/unsplit/band_added.h": "#ifndef B3\n#define B3\nvoid fn_ALREADY(void);\n#endif\n",
        })
        warns = L.band_ownership_warnings(tmp, base_sha)
        blob = "\n".join(warns)
        check("band: a newly-registered range that the band still declares warns",
              any("fn_8019E9AC" in w and "enemy.h" in w and "src/new/fn_801993E0.cpp" in w
                  for w in warns), True)
        check("band: a WIDENED range that the band declares warns too",
              any("fn_WIDENED" in w and "widen.h" in w and "src/existing/unit.cpp" in w
                  for w in warns), True)
        check("band: a declaration the batch ADDS of an already-owned symbol warns",
              any("fn_ALREADY" in w and "band_added.h" in w and "src/existing/unit.cpp" in w
                  for w in warns), True)
        check("band: a clean C++ spelling of a newly-owned mangled symbol warns",
              any("em_act_ck" in w and "cxx.h" in w
                  and "em_act_ck__FP11_ENEMY_WORKUcUc" in w for w in warns), True)
        check("band: exactly the four findings fire", len(warns), 4)
        # the 2026-09-26 main breakage: the rule-2 instruction to move the declaration broke `main` when it
        # was followed blindly (`756023c4e` moved `fn_80335CE8` into an owner header of a different arity and
        # three call sites lost their declaration). Every rule-2 warning now carries the call-site caveat.
        check("band: the newly-registered warning tells the reader to check the call sites first",
              any("fn_8019E9AC" in w and "after checking every call site" in w
                  and "changes its arity if the owner's prototype differs" in w for w in warns), True)
        check("band: ... and so does the added-declaration warning",
              any("fn_ALREADY" in w and "after checking every call site" in w for w in warns), True)
        check("band: ... and the C++ spelling warning",
              any("em_act_ck" in w and "after checking every call site" in w for w in warns), True)
        # a pre-existing band declaration of an already-owned symbol is NOT this batch's defect: a clean
        # batch must not be spammed with the band's whole backlog.
        check("band: a pre-existing owned declaration does not warn",
              any("enemy.h" in w and "fn_ALREADY" in w for w in warns), False)
        check("band: an unowned symbol in the band is left alone", "fn_OTHER" in blob, False)
        # the guard's own failure mode: with no base there is no diff to reason about, so it is silent
        check("band: no base is silent", L.band_ownership_warnings(tmp, None), [])

    with testing.temp_dir() as tmp:
        # a CLEAN batch - source only, no registration edit - must say nothing
        repo_git(tmp, "init", "-q")
        repo_git(tmp, "checkout", "-q", "-b", "main")
        _write_tree(tmp, dict(band_fixture, **{"src/new/fn_801993E0.cpp": "int f(void) { return 0; }\n"}))
        base_sha = repo_git(tmp, "rev-parse", "HEAD")
        _write_tree(tmp, {"src/new/fn_801993E0.cpp": "int f(void) { return 1; }\n"})
        check("band: a source-only batch is silent", L.band_ownership_warnings(tmp, base_sha), [])






CFG_BASE = ("object: orig/RMHE08/sys/main.dol\nfill_gaps: true\nblock_relocations:\n"
            "- target: extabindex:0x80020000\n  end: extabindex:0x80020010\n")
CFG_BLOCK = CFG_BASE + ("# the updateSession error code is a constant\n- source: .text:0x803D7564\n"
                        "  end: .text:0x803D756C\n")






def test_ledger_line(c):
    """The short ledger line and the answer line."""
    check = c.check
    # the short ledger line: the delta alone (no `partial`, no unit list), so a cut LANDED line loses nothing
    _b = {"covered": 10, "closed": 4, "partial": 2, "matched": 30, "bytes": 1000}
    _a = {"covered": 12, "closed": 5, "partial": 3, "matched": 35, "bytes": 1600, "total_code": 9}
    check("ledger_line: covered/closed/matched/bytes deltas", L.ledger_line(_b, _a),
          "LEDGER: covered 10 -> 12, closed 4 -> 5, matched 30 -> 35, bytes 1000 -> 1600")
    check("ledger_line: no recorded base is said plainly", L.ledger_line({}, _a), "LEDGER: (ledger numbers unavailable)")
    check("ledger_line: short enough to survive a cut", len(L.ledger_line(_b, _a)) < 100, True)
    check("answer_line: the last non-empty line", L.answer_line("LEDGER: x\nLANDED abc u | y\n\n"), "LANDED abc u | y")




def test_retired_include_root(c):
    """include/ is retired (2026-10-05): a batch may delete or rename out of it, never add or change a path there."""
    from tools.units.landing import common as landing_common
    g = testing.GitFixture().init()
    try:
        g.commit({"include/a.h": "a\n", "include/b.h": "b\n", "include/c.h": "c\n", "src/u.cpp": "u\n"}, "base")
        g.git("mv", "include/a.h", "src/a.h")             # the move: a staged rename
        os.remove(os.path.join(str(g.root), "include", "b.h"))   # a deletion
        c.check("a rename out of include/ and a deletion there are not additions",
                landing_common.retired_paths(str(g.root)), [])
        with open(os.path.join(str(g.root), "include", "c.h"), "w") as fh:
            fh.write("changed\n")
        with open(os.path.join(str(g.root), "include", "new.h"), "w") as fh:
            fh.write("new\n")
        c.check("a changed and a new path under include/ are refused",
                sorted(landing_common.retired_paths(str(g.root))), ["include/c.h", "include/new.h"])
    finally:
        g.cleanup()


if __name__ == "__main__":
    raise SystemExit(testing.run(globals()))
