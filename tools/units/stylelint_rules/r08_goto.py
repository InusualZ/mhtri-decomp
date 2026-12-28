"""Rule 8: `goto` is forbidden.
Spec: docs/tools/spec/stylelint_rules.md. CLI: none (the stylelint package; `stylelint.py` is the CLI)."""
from __future__ import annotations

import re

from tools.units.stylelint_rules.common import Source, _finding

RULE8_RE = re.compile(r"\bgoto\b")

# Owner-granted exemptions (AGENTS.md, Owner rulings): file -> one (function, the most `goto`s allowed inside its body)
# per exempt function. A `goto` outside a named function, or past its count, still fires.
EXEMPT = {
    "src/ARC/arc.c": (("ARCConvertPathToEntrynum", 2),),  # owner ruling 2026-10-14: the SDK's goto shape, one function
    "src/DVD/dvdfs.c": (("DVDConvertPathToEntrynum", 1),),  # owner ruling 2026-10-14: the SDK's `goto next_hier`
    "src/DVD/dvddevice.c": (("__DVDCheckDevice", 2),),  # owner ruling 2026-10-14: the SDK's shared `error` exit
    "src/DWCi/dwc_nonport.c": (("DWCi_Np_CPUCopyFast", 10),),  # owner ruling 2026-12-24/25: the SDK's crossing copy-width jumps
    "src/SC/SCSystemConfig.c": (
        ("SCParseConfBuffer", 2),  # owner ruling 2026-12-24/25: SDK goto shape (restored at 100 %)
        ("SCFlushStep", 2),  # owner ruling 2026-12-24/25: SDK goto shape (restored at 100 %)
    ),
    "src/USB/usb.cpp": (("usbIsoPacketTotal", 1),),  # owner ruling 2026-12-24/25: SDK goto shape (restored at 100 %)
    "src/THP/THPDec.c": (("THPVideoDecode", 21),),  # owner ruling 2026-12-28: the SDK's shared error exits (100 %)
    "src/g3d/g3d_scnmdlsmpl.cpp": (("SetAnmObj", 15),),  # owner ruling 2026-12-28: nw4r's cast jumps and `_bad_cast` (100 %)
}

# Owner-granted library exemptions (AGENTS.md, Owner rulings): every `goto` in a file under these directories passes.
# Owner ruling 2026-10-15: MSL_C keeps MSL's own gotos (its source uses them; the goto-free shapes cost rows).
EXEMPT_DIRS = ("src/MSL_C/",)

# A definition only: a call inside an `if (...) {` closes more parentheses, so the list may not nest any.
FUNC_HEAD_RE = r"\b{name}\s*\([^();{{}}=]*\)\s*\{{"


def _body_span(src: Source, name: str) -> "tuple[int, int] | None":
    """(body start, body end) of the definition of `name`, or None."""
    m = re.search(FUNC_HEAD_RE.format(name=re.escape(name)), src.code)
    if m is None:
        return None
    depth, pos = 0, m.end() - 1
    for i in range(pos, len(src.code)):
        if src.code[i] == "{":
            depth += 1
        elif src.code[i] == "}":
            depth -= 1
            if depth == 0:
                return pos, i
    return None


def _exempt_spans(src: Source) -> list[list[int]]:
    """[body start, body end, gotos still allowed] of each of the file's exempt functions."""
    spans = []
    for name, allowed in EXEMPT.get(src.rel.replace("\\", "/"), ()):
        span = _body_span(src, name)
        if span is not None:
            spans.append([span[0], span[1], allowed])
    return spans


def findings(src: Source) -> list[dict]:
    """Every `goto` keyword in code (a comment or a literal naming it is not one), less an owner exemption."""
    if src.rel.replace("\\", "/").startswith(EXEMPT_DIRS):
        return []
    spans = _exempt_spans(src)
    out = []
    for m in RULE8_RE.finditer(src.code):
        span = next((s for s in spans if s[0] < m.start() < s[1] and s[2] > 0), None)
        if span is not None:
            span[2] -= 1
            continue
        out.append(_finding(src, 8, src.line_of(m.start()), "goto statement"))
    return out
