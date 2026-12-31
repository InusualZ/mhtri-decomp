---
id: 501
title: Retail jumps into a shared block past its call: the jumping path never makes that call, so drop it from the source
status: works
problem: Retail's second path branches into another path's block just after a call, at the compare of its result; ours calls the function on both paths
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 501. Retail jumps into a shared block past its call: the jumping path never makes that call, so drop it from the source

**Problem.** Two paths end in the same block. The first path calls a function and the block compares the result
(`bl f; cmplwi r3,1; bne ...`). Retail's second path branches to the compare, not to the call, with its own earlier
result still in `r3`. Our source calls the function on both paths, so the second path gets a call, a compare and a
branch that retail does not have.

**Why it happens.** The original source is human code. The second path reaches the block with a value that is
already known (`r3 == 1` after its own test), so it never asks the first path's question. The source we wrote
assumed both paths ask it.

**How to work it.** Read where retail's branch lands: compute the target address and find the row. If it is past a
call, the jumping path does not make that call. Work out what the compare then decides for that path (here the
value is always 1, so the leave kind is always 4) and write that result directly on that path. Leave the call only
on the path that makes it in retail. Then measure: the shared block is still one copy per path when the jump goes
backward into another branch (rule 8), but the extra call and test go away.

**Result.** menu/multi_result `lobby_flow_boot_step` 88.49 -> 91.98 % (1216 -> 1200 B; retail 1144 B): the request
path stores kind 4, the button path stores 4 or 2 per arm, and the shared leave inline no longer calls
`isSessionFlagSet`. The unsigned `(u32)` request test gives retail's `cmplwi`.

**Sharing the leave path.** A second pass reached 96.11% (1152 B). The network state is a byte, so
shifting it left one bit gives even dispatch values. That leaves 1 available for the server's successful
request. The button path falls through with the actual session flag. The server path repeats the switch
only when its request returns 1. Both paths now use the same compare and leave code. Check all three
cases independently, including a button press with a clear session flag, which must still select kind 2.

In this function the loop hoisted table addresses into five saved registers. Scoped optimization level 2,
peephole on, common subexpressions off and an explicit lobby pointer restored the three saved registers.
Sharing the movie-skip path also removed duplicate calls to `loading_disp_set` and `PlayStream`.
The dispatch still costs instructions compared with retail's direct branch.

**Example.**

```cpp
/* before: both paths ask the session flag */
if (button) { sysSE_req(0); leave(task); return; }       /* leave: kind = isSessionFlagSet() == 1 ? 4 : 2 */
if (state != 1 && isRequestStateTwo() == 1) { leave(task); }

/* after: retail's request path jumps past the call with r3 == 1 */
if (button) { sysSE_req(0); if ((u32)isSessionFlagSet() == 1) kind = 4; else kind = 2; leave(task); return; }
if (state != 1 && (u32)isRequestStateTwo() == 1) { kind = 4; leave(task); }
```
