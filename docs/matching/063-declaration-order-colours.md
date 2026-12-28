---
id: 63
title: A local's DECLARATION ORDER colours registers - locals are coloured before parameters
status: works
problem: A function is byte-equivalent except that two callee-saved registers are swapped (retail `lis r30` for a table and the parameter in r31, ours the mirror), and no shape inside a statement moves it.
tags: [source-shape, allocator]
applies: [NHTTP]
demo: 063-declaration-order-colours.cpp
reviewed: 2026-09-29
related: [18, 22, 35, 47]
---

# 63. A local's DECLARATION ORDER colours registers - locals are coloured before parameters

**Problem.** A function is instruction-for-instruction equivalent except that two callee-saved registers are
swapped: the message-group address is materialised late (`lis r31`) where retail materialises it first
(`lis r30`, with the parameter in r31), and that one swap shifts every use after it. It reads as allocator
luck.

**How it looks.** The diff is nothing but register numbers on a handful of rows (`r30`/`r31` mirrored), the
opcodes and relocations agree. Idea 22 says to stop when retail's colouring is your exact mirror *and* nothing
moves it; try this first.

**Why it happens.** MWCC's register allocator colours the **local** webs (a web is one variable's live
range) before the **parameter** webs, so the order the locals are declared in is the order their webs enter the
colouring: a local that must live in `r31` has to be written **before** its siblings. A parameter can never be
moved to the front (proved on the original unit: copying the parameter to a local first did not do it), because
its web is coloured after every local's however it is written. This is idea 18 with a mechanism: there
"declaration order" meant the operands of one expression; here it means the order of the declarations above
the body.

**How to work it.** Move the declaration of the local that should get the higher callee-saved register
(`r31`) to the top of the block, re-measure. Try the other permutations of the locals; it is cheap.

**When NOT to apply.** Only the *declaration* order matters, not the order of the assignments: in a
two-local scratch test (`phase`/`state`, both assigned after declaration) swapping the declarations changed
nothing. If the residual is not a pure register swap, this is not it.

**Result.** Measured at the time (2026-09), two independent filers:

* `NHTTPi_Startup` **0 -> 57.16 -> 93.85 %** with `const char* messages = NHTTPi_startupMessages;` declared
  **first** (unit 75.19 -> 89.36); `NWC24SuspendScheduler` / `NWC24ResumeScheduler` to **98.85 / 95.67 %**
  with `NWC24RequestWork* work = &sNwc24Work;` (now `sNwc24RequestMutex`) first;
* `Network/fn_8041A87C` (now `Network/GameSpyInterfaceThread`)'s `ConnectToAnybody` **99.40 -> 100** on `s32 phase; s32 state;` (retail `r31`/`r30`).

**More cases.** menu/menu_placeinfo `lb_community_list_draw` 99.15 -> 99.75 % and `lb_community_list_ex_draw` 99.14 -> 99.85 % with `regsim run --apply-order`, although the header said the hill climb was exhausted (an outer `timeout` that kills `regsim run --rows-file` can leave a trial order in the source). A block local hoisted to function scope: `OSLaunchTitleWithArgs` (r28/r29 fixed) and `refineAdpcmCodebook` 97.11 -> 97.27 % (`f64* row`).

**Example.** The whole change is where the first line sits:

```c
s32 NHTTPi_Startup(u32 group)                 /* retail: `lis r30` for the table, parameter in r31 */
{
    const char* messages = NHTTPi_startupMessages;   /* FIRST - its web is coloured before the parameter's */
    u32 i;
    ...
}
```

**Demonstration.** `063-declaration-order-colours.cpp` (`ideas.py demo-check 63`): the same loop with the
table pointer declared before / after the counter: the pointer is `r31` in one and `r30` in the other, while the
parameter is `r29` in both.

**More evidence.** `TRK` (Wii/1.3): local declaration order closed or improved `TRK_RequestSend`,
`TRKCloseFile`, `TRKSuppAccessFile` (a hill-climb over orders), `TRKDoWriteRegisters`, `TRKTargetCopyBytes` and
`TRK/mem_TRK` (96.27 -> 100, 2/2 rows). `WPAD/wpad` and `WPAD/WPADHIDParser` (Wii/1.3): a declaration-order search
closed `wpadAssignChannel`, `WPADSetAutoSamplingBuf`, `WPADSaveConfig` and `wpadDpdCalibrationReadDone` (with `i` and
`sum` hoisted to function scope); the search splits call initialisers into assignments in source order. Ruled out
(the order is inert): `Camellia/camellia` `camellia_setup256`, all 720 orders of its six declaration lines at
99.80576; `WPAD/WPADClamp` `wpadStickDeadzoneSquare`, 200 orders; `SC/SCSystemConfig` `SCAddItem`, 250 orders.

**More votes (g3d, Wii/1.3).** `ResMdl::Bind` and `ResMat::Bind` want the loop index declared first, two `CopyTo`
the walked pointers before the flag, the anmchr node setters `flags` before `mask`, and a range check `inRange`
before `hasLayer` (`g3d/g3d_resmat` 95.34 -> 99.66 with these and other levers). `MSL_C/printf` `__pformatter` and
`MSL_C/wprintf` `__wpformatter` closed only through a scored search over declaration orders (scratch hill climb,
about 1.3 s per candidate through ninja): random orders reached 99.64, a swap/move neighbourhood 99.82 and an
exhaustive search over 5-subsets 100 (idea 47).

### Separate writable buffers from the peer used for lookup

In `layerReflectCallback` case 6, keep the writable ID for formatting and logging.
After copying the name, take a const pointer to the peer for ID import and
comparison. This restores the second address calculation at +0x2C8. Naming
the destination of `strcpy` and declaring `joined`, `peerName`, then `id` after
the loop index gives the name r30 and the peer r31. Leaving the name as an
indexed expression swaps those registers in seven instructions. The named
version matches 3,704 bytes, 92 relocations and 41 jump targets.

For the effect file loader at 0x800FE978, first separate the slot copy source
from the file name pointer. Declaring and advancing the destination before the
source then fixes the copy loop. The remaining 17 differences all swap r26 and
r27 between the map number and the demo flag or effect ID.

### Verify the call target after changing a keyboard argument

In `kbd_step`, declaring the starting row, position pointer and key column
before the modifier word restores r16 for that word. Grouping the current
column and row in a coordinate pair improves the cursor allocation. The
3,548-byte result still lacks the sign extension of the whisper slot.

A signed-slot wrapper appeared to restore the missing instruction and all
3,552 bytes of length. The unit disables inlining, so the relocation at
+0xB4C called the wrapper instead of `NetCtrlWk::postEntryWithText`.
Reject that variant even though the project score rises to 99.84798%.
Check the call symbol explicitly when using `functionRelocDiffs=none`.

## An index loaded with lhz can still need a u32 local

In `ef_anim_curve_f32`, the exact-key and interpolated paths both read
`mRandomIndex` as a halfword. The exact path keeps the index in a
`u16`. Widening the interpolated indices to `u32` and declaring the
upper index before the random stride restores the saved registers.
The loads remain `lhz`. Test these paths separately even when the
field and arithmetic are identical.

Grouping the lower record, upper record and index in `EfAnimKeySpan`
also restores the index in r4 and the lower address in r3 in the byte,
float and rotation curves. In the float curve the span removes six of
35 differing words. The index changes remove another 27. Only the
`fsubs` destination and corresponding `fdivs` operand still differ.

## Name the array when the element pointer takes the wrong register

In `NetworkLayerPat::move`, a pointer to `friendPeers_C1B0[a]` stayed
in r26 across the negotiation calls regardless of declaration order.
Naming the array base as `const GameSpyPeerId* peers`, reading
`peers[a].peerId_00` twice and passing `&peers[a]` lets MWCC keep the
computed address in r27. This fixes the last four instructions of
the 2,384-byte function without changing any of its 65 relocations.
