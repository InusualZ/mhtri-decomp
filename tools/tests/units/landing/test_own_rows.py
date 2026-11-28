"""Verify symbol-map changes against split ownership."""
import sys, pathlib; sys.path.insert(0, str(next(p for p in pathlib.Path(__file__).resolve().parents if (p / "tools" / "__init__.py").is_file())))

from tools.lib import testing
from tools.lib.project import Splits
from tools.units.landing.rows import ownership as M

TIER = "fixture"


SPLITS = ("Sections:\n\t.text       type:code align:32\n\t.data       type:data align:8\n\n"
          "enemy/em_a.cpp:\n\t.text       start:0x80010000 end:0x80010100\n\t.data       start:0x80500000 end:0x80500010\n\n"
          "enemy/em_b.cpp:\n\t.text       start:0x80010100 end:0x80010200\n")
SYMBOLS = ("fn_80010000 = .text:0x80010000; // type:function size:0x80\n"
           "fn_80010080 = .text:0x80010080; // type:function size:0x80\n"
           "fn_80010100 = .text:0x80010100; // type:function size:0x100\n"
           "lbl_80500000 = .data:0x80500000; // type:object size:0x10\n")
UNIT_A = "enemy/em_a"


def test_out_of_claim_rows(c):
    claims = Splits.parse(SPLITS)
    own = SYMBOLS.replace("fn_80010000", "em_a_init").replace("lbl_80500000", "em_a_table")
    c.check("a rename of the unit's own function and data rows is inside its claims",
            M.out_of_claim_rows(SYMBOLS, own, claims, [UNIT_A]), (4, []))
    split = SYMBOLS.replace("fn_80010080 = .text:0x80010080; // type:function size:0x80",
                            "fn_80010080 = .text:0x80010080; // type:function size:0x40\n"
                            "em_a_tail = .text:0x800100C0; // type:function size:0x40")
    c.check("a split (a resized row plus an added one) inside the claim passes",
            M.out_of_claim_rows(SYMBOLS, split, claims, ["enemy/em_a.cpp"])[1], [])
    foreign = SYMBOLS.replace("fn_80010100", "em_b_step")
    c.check("a rename of another unit's row is refused, both sides named with their owner",
            M.out_of_claim_rows(SYMBOLS, foreign, claims, [UNIT_A])[1],
            ["-fn_80010100 .text:0x80010100 (claimed by enemy/em_b)",
             "+em_b_step .text:0x80010100 (claimed by enemy/em_b)"])
    unclaimed = SYMBOLS + "fn_80020000 = .text:0x80020000; // type:function size:0x10\n"
    c.check("an added row nobody claims is refused",
            M.out_of_claim_rows(SYMBOLS, unclaimed, claims, [UNIT_A])[1],
            ["+fn_80020000 .text:0x80020000 (claimed by no unit)"])
    deleted = SYMBOLS.replace("lbl_80500000 = .data:0x80500000; // type:object size:0x10\n", "")
    c.check("a deleted row of the unit's own data passes", M.out_of_claim_rows(SYMBOLS, deleted, claims, [UNIT_A]),
            (1, []))
    wrong_section = SYMBOLS + "em_a_bss = .bss:0x80010010; // type:object size:0x4\n"
    c.check("the claim is read in the row's own section (a .bss row at a .text address is not inside)",
            M.out_of_claim_rows(SYMBOLS, wrong_section, claims, [UNIT_A])[1],
            ["+em_a_bss .bss:0x80010010 (claimed by no unit)"])
    c.check("a changed line that is no map row is refused",
            M.out_of_claim_rows(SYMBOLS, "// a comment\n" + SYMBOLS, claims, [UNIT_A])[1],
            ["+// a comment (not a map row)"])
    c.check("line endings and order do not count as changes",
            M.out_of_claim_rows(SYMBOLS, "".join(reversed(SYMBOLS.splitlines(True))).replace("\n", "\r\n"), claims,
                                [UNIT_A]), (0, []))




def test_registry_is_batch_material(c):
    from tools.units.landing.common import outside_batch
    from tools.units.landing.rows.subject import land_subject
    c.check("the name registry (tools/symbols/names.py) is batch material, landed under config/symbols",
            (outside_batch(["config/RMHE08/name_registry.jsonl"]), land_subject(["config/RMHE08/name_registry.jsonl"])),
            ([], "config/symbols: land config/RMHE08/name_registry.jsonl"))












if __name__ == "__main__":
    raise SystemExit(testing.run(globals()))
