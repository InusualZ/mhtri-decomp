"""Read legacy request IDs and status sidecars for STOPGAP marker validation.
Spec: docs/tools/spec/lib-requests.md. CLI: none."""
from __future__ import annotations

import glob
import json
import os
import re
from collections.abc import Iterable

from tools.lib import text as libtext

KINDS = ("rename", "decl", "decl-move", "field", "seam", "unit-rename", "config", "info")
ID_RE = re.compile(r"^[A-Za-z0-9][\w.-]*#\d+$")
#: The STOPGAP block a lane wraps its pilot-only foreign declarations in; `<id>` is the request that clears it.
STOPGAP_BEGIN_RE = re.compile(r"/\*\s*STOPGAP-BEGIN\(([^)\s]+)\)\s*\*/")
STOPGAP_END_RE = re.compile(r"/\*\s*STOPGAP-END\(([^)\s]+)\)\s*\*/")
STOPGAP_BLOCK_RE = re.compile(r"[ \t]*/\*\s*STOPGAP-BEGIN\((?P<id>[^)\s]+)\)\s*\*/[\s\S]*?"
                              r"/\*\s*STOPGAP-END\((?P=id)\)\s*\*/[ \t]*\r?\n?")
REQUESTS_SUFFIX = "-requests.json"
STATUS_SUFFIX = "-requests.status.json"


def slug_of(path: str) -> str:
    base = os.path.basename(path)
    return base[:-len(REQUESTS_SUFFIX)] if base.endswith(REQUESTS_SUFFIX) else os.path.splitext(base)[0]


def request_ids(path: str) -> list[str]:
    """Read new and legacy IDs, preserving the original line numbering."""
    slug = slug_of(path)
    text = libtext.read_text(path)
    stripped = text.strip()
    rows: list[Any]
    if stripped.startswith("["):
        rows = json.loads(stripped)
    else:
        rows = []
        for line in text.splitlines():
            if not line.strip():
                continue
            try:
                rows.append(json.loads(line))
            except json.JSONDecodeError as exc:
                rows.append({"kind": "info", "evidence": "unparsable line: %s" % exc})
    return [row["id"] if ID_RE.match(str(row.get("id") or "")) and row.get("kind") in KINDS
            else "%s#%d" % (slug, n)
            for n, row in enumerate(rows, 1) if isinstance(row, dict)]


def request_files(directory: str) -> list[str]:
    return sorted(glob.glob(os.path.join(directory, "*" + REQUESTS_SUFFIX)))


def status_path(requests_path: str) -> str:
    base = requests_path[:-len(REQUESTS_SUFFIX)] if requests_path.endswith(REQUESTS_SUFFIX) \
        else os.path.splitext(requests_path)[0]
    return base + STATUS_SUFFIX


def load_status(requests_path: str) -> dict[str, dict]:
    path = status_path(requests_path)
    if not os.path.exists(path):
        return {}
    try:
        data = json.loads(libtext.read_text(path))
    except (OSError, json.JSONDecodeError):
        return {}
    return data if isinstance(data, dict) else {}


def open_ids(directories: Iterable[str]) -> set[str]:
    """Every request id under `directories` whose sidecar status is not applied/rejected - the ids a STOPGAP
    block may name."""
    out: set[str] = set()
    for d in directories:
        if not d or not os.path.isdir(d):
            continue
        for path in request_files(d):
            status = load_status(path)
            for request_id in request_ids(path):
                if status.get(request_id, {}).get("status") not in ("applied", "rejected"):
                    out.add(request_id)
    return out


def stopgap_blocks(text: str) -> list[tuple[str, int, int]]:
    """`(id, start, end)` for every complete STOPGAP-BEGIN/END pair in `text` (end exclusive, the END line's
    newline included)."""
    return [(m.group("id"), m.start(), m.end()) for m in STOPGAP_BLOCK_RE.finditer(text)]


def unpaired_stopgaps(text: str) -> list[tuple[str, int]]:
    """`(id, offset)` of a BEGIN without its END (or an END without its BEGIN) - a block integrate cannot delete."""
    blocks = stopgap_blocks(text)
    out = []
    for rx in (STOPGAP_BEGIN_RE, STOPGAP_END_RE):
        for m in rx.finditer(text):
            if not any(i == m.group(1) and s <= m.start() < e for i, s, e in blocks):
                out.append((m.group(1), m.start()))
    return sorted(out, key=lambda x: x[1])
