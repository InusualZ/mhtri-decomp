"""Check edited symbol rows against the named units and their split ranges.
Spec: docs/tools/spec/landing.md. CLI: none."""
from __future__ import annotations

import os
from collections import Counter

from tools.lib.git import Git
from tools.lib.units import norm_unit
from tools.lib.project import splits as _splits
from tools.lib.project import symbols as _symbols
from tools.units.landing.common import Batch

def changed_rows(old_text: str, new_text: str) -> tuple[list[str], list[str]]:
    """`(removed, added)` lines of a map edit, compared as multisets (a moved line is no change): a rename, a resize or
    a split is a removed row plus added row(s), a deletion a removed row only, an addition an added row only."""
    def lines(text: str) -> Counter:
        return Counter(line.rstrip("\r") for line in text.split("\n") if line.strip())
    old, new = lines(old_text), lines(new_text)
    return sorted((old - new).elements()), sorted((new - old).elements())


def out_of_claim_rows(old_text: str, new_text: str, claims: _splits.Splits,
                      units: list[str]) -> tuple[int, list[str]]:
    """-> (rows judged, problems): every changed row of a map (`changed_rows`) lies at an address one of `units` claims
    in the row's own section (the `splits.txt` key without its extension), or it is a problem. A changed line that is
    no map row is a problem too: the map's other lines are nobody's own rows. Pure."""
    stems = {_splits.stem(norm_unit(u.strip("/"))) for u in units if u.strip()}
    removed, added = changed_rows(old_text, new_text)
    problems = []
    for sign, line in [("-", x) for x in removed] + [("+", x) for x in added]:
        row = _symbols.parse_line(line)
        if row is None:
            problems.append("%s%s (not a map row)" % (sign, line.strip()[:80]))
            continue
        claim = claims.covering(row.section, row.address)
        if claim is None or _splits.stem(claim.unit) not in stems:
            owner = ("claimed by %s" % _splits.stem(claim.unit)) if claim else "claimed by no unit"
            problems.append("%s%s %s:0x%08X (%s)" % (sign, row.name, row.section, row.address, owner))
    return len(removed) + len(added), problems


def own_row_problems(main: str, paths: list[str], units: list[str], base: str = "HEAD") -> tuple[int, list[str]]:
    """`out_of_claim_rows` for every `own_rows` map the batch changed: HEAD's text against the working tree's, the
    claims read from the working tree's `splits.txt` beside the map (a batch may register its unit in the same change).
    -> (rows judged, problems prefixed with the map's path)."""
    judged, problems = 0, []
    for path in paths:
        full = os.path.join(main, *path.split("/"))
        old = (Git(main).show(base, path) or b"").decode("utf-8", "replace")
        try:
            with open(full, encoding="utf-8", errors="replace", newline="") as fh:
                new = fh.read()
        except OSError:
            new = ""
        splits_path = os.path.join(os.path.dirname(full), "splits.txt")
        if not os.path.isfile(splits_path):
            problems.append("%s: no splits.txt beside it to read the claims from" % path)
            continue
        n, bad = out_of_claim_rows(old, new, _splits.Splits.read(splits_path), units)
        judged += n
        problems.extend("%s: %s" % (path, x) for x in bad)
    return judged, problems


def check(b: Batch) -> None:
    maps = [path for path in b.paths if path == "config/RMHE08/symbols.txt"]
    if maps:
        judged, bad = own_row_problems(b.main, maps, b.unit_units, b.base or "HEAD")
        b.check("edited symbol rows belong to the named units", not bad, "; ".join(bad[:8]),
                info="%d changed map rows" % judged,
                remedy="include the owning translation units in --units and verify their split ranges")
