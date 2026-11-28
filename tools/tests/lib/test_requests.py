"""lib.requests: the schema, the legacy loader, static classification, owner resolution, the status sidecar, STOPGAP."""
import sys, pathlib; sys.path.insert(0, str(next(p for p in pathlib.Path(__file__).resolve().parents if (p / "tools" / "__init__.py").is_file())))
import json
import os
import tempfile

from tools.lib import requests as R
from tools.lib import testing
TIER = "fixture"


def test_status_and_stopgap(c):
    with tempfile.TemporaryDirectory() as tmp:
        path = os.path.join(tmp, "lane-a-requests.json")
        with open(path, "w", encoding="utf-8") as fh:
            fh.write('{"id": "lane-a#1", "kind": "info"}\n{"id": "lane-a#2", "kind": "info"}\n')
        c.check("every request is open with no sidecar", R.open_ids([tmp]), {"lane-a#1", "lane-a#2"})
        with open(R.status_path(path), "w", encoding="utf-8") as sidecar:
            json.dump({"lane-a#1": {"status": "applied"}}, sidecar)
        c.check("the sidecar sits beside the file", os.path.exists(os.path.join(tmp, "lane-a-requests.status.json")), True)
        c.check("an applied request is no longer open", R.open_ids([tmp]), {"lane-a#2"})
        c.check("the request file itself is never edited", open(path, encoding="utf-8").read().count("\n"), 2)
    text = "a\n/* STOPGAP-BEGIN(x#1) */\nvoid f(void);\n/* STOPGAP-END(x#1) */\nb\n/* STOPGAP-BEGIN(x#2) */\n"
    blocks = R.stopgap_blocks(text)
    c.check("a paired block is found", [b[0] for b in blocks], ["x#1"])
    c.check("deleting it leaves the neighbours", text[:blocks[0][1]] + text[blocks[0][2]:],
            "a\nb\n/* STOPGAP-BEGIN(x#2) */\n")
    c.check("an unpaired BEGIN is reported", [u[0] for u in R.unpaired_stopgaps(text)], ["x#2"])


if __name__ == "__main__":
    raise SystemExit(testing.run(globals()))
