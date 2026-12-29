---
id: 492
title: Retail loads an inner loop's count once before the loop: hold the record field in a function-scope local declared first
status: works
problem: Retail loads `rec->count` once before an inner loop that makes calls (a callee-saved register in the compare), ours reloads it at every test; a constant elsewhere in the function is also hoisted differently.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 492. Retail loads an inner loop's count once before the loop: hold the record field in a function-scope local declared first

**Problem.** An inner loop `for (u16 j = 0; j < def->numAnims; j++)` calls out, so our build reloads `def->numAnims` before each compare (`lwz r0, 8(r20); cmplw r3, r0`). Retail loads it once next to the other per-record loads, before the loop's first branch, and compares against a callee-saved register (`cmplw r0, r31`). The extra live value also changes which constants the function keeps in registers (here retail stores a key kind with `li r0, 2` at its store, ours hoisted it into a saved register).

**Why it happens.** The calls in the loop body may write the record, so MWCC cannot move the load out of the loop. Retail read the count into a local of its own. Where that local is declared also matters: the first-declared local takes the highest saved register, and retail's count is in r31.

**How to work it.** Read the count into a local before the loop. Try it as a block local, then as a function-scope local declared first, second, and before or after the record's other locals. Keep the order that scores best. In createKeys the function-scope local declared first scored best (+9.0 B). Declared second it gave +8.4 B, and assigned before `group` +8.7 B. A block-scope local in front of the loop lost 2.4 B.

**Result.** homebutton/hkb_keyboard `HkbKeyboard::createKeys` 97.55 -> 98.72 %, no other row moved. The instruction sequence now matches retail. The remaining difference is the numbering of the key-table base registers.

**Example.**

```
void HkbKeyboard::createKeys(MEMAllocator* pAllocator) {
    u32 numAnims;
    const char* group;
    for (u16 i = 0; i < 142; i++) {
        ...
        group = def->group;
        numAnims = def->numAnims;
        for (u16 j = 0; j < numAnims; j++) { ... }
    }
}
```
