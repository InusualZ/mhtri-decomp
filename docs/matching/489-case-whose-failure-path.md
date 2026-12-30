---
id: 489
title: A case whose failure path jumps into the next case's body: do { } while (0) that returns on success and breaks into the following label
status: works
problem: Retail's case N branches straight to the first instruction of case N+1's body on a failure test (`beq <next case>`), while its normal path ends in `b <epilogue>`; a re-dispatch (`state = 6; continue;` in a `for (;;)`) adds a `b`/`li`/`b` triple and moves the parameter to a saved register.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
related: [183, 219, 320]
---

# 489. A case whose failure path jumps into the next case's body: do { } while (0) that returns on success and breaks into the following label

**Problem.** Retail's case 4 tests a condition and, when it fails, branches to the first instruction of case 6, the
case laid out right after it; the case's own successful path ends in a `b` to the epilogue. Written as a
re-dispatch (`state = 6; continue;` around the switch), MWCC emits the store, the extra branches and a loop that keeps
the parameter alive in a callee-saved register from the entry.

**Why it happens.** The jump target is the next case's body in layout order, so a fall-through reaches it with no
branch at all. Only the failure path must fall through: the success path has to leave the switch, which `break`
cannot do from inside a nested `do { } while (0)` but `return` (a `b` to the epilogue, the same instruction retail
has) can. A `break` out of the `do { } while (0)` lands right after it, which is the next case label.

**How to work it.** Read the case's branch targets: when a failure test jumps to the address of the next case's first
instruction and the normal path ends in `b <epilogue>`, wrap the case body in `do { ... return; } while (0)`, turn
each failure test into `if (fail) break;` and let the case fall through into the next label. Drop the re-dispatch
loop and its state local.

**Result.** `sound/fn_800D7F54` (Wii/1.3): `fn_800D87B8` 95.97 -> 97.79 % (772 -> 760 B, the target's size; `slot`
now stays in r3 through case 3's returns as in retail). The remaining rows are the `add` operand order before the
pitch `extsh`.

**Example.**

```
case 4:
    do {
        if (busy(slot->voice) == 0) {
            slot->in_use = 0;
        } else {
            if (slot->kind == 193 || handle(slot->owner) == -1) {
                break;              /* into case 6 */
            }
            volume(slot->voice);
        }
        second_voice(slot);
        return;
    } while (0);
case 6:
    stop(slot->voice);
```
