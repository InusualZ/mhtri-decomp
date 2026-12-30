---
id: 491
title: An inlined call behind an && guard swaps two volatile registers: move the guard into a wrapper inline
status: works
problem: A caller's `if (a && b) obj.inlineFn();` matches except two volatile temporaries inside the inlined body swap registers (r3/r4).
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 491. An inlined call behind an && guard swaps two volatile registers: move the guard into a wrapper inline

**Problem.** A caller's `if (a && b) obj.inlineFn();` matches instruction for instruction, but two volatile temporaries inside the inlined body swap registers (here the LED word and the zero of the bit accumulator, r4/r3 against retail's r3/r4). regsim cannot plan the swap, and reordering the inline's own declarations moves the other callers off 100 %.

**Why it happens.** Each inline level gives its arguments and locals their own temporaries and numbers them in inlining order. A second test that lives in a wrapper inline (`void sendLockState(u8 i) { if (active[i]) channels[i].sendLeds(); }`) adds one inlining level, so the inner body's temporaries are numbered later and colour the other way round. The other callers keep calling the inner inline directly, so they do not change.

**How to work it.** When the public reference has a small wrapper (a `Send*State`/`Try*` member that tests one flag and forwards), write it as an inline member and leave only the first test in the caller: `if (lockChanged) self->sendLockState(i);`.

**Result.** homebutton/tiHKBManager `hkbSetModifierState` 98.79 -> 100 % (unit 99.97 -> 100 %), no other row moved. The wrapper is `HKBManager::SendLockState` in github.com/ACreTeam/cf-decomp (CC0) ecef279ab1d5 `include/lib/textinput/tiHKBManager.h`.

**Example.**

```
inline void sendLockState(u8 i) { if (active[i]) channels[i].sendLeds(); }
...
if (lockChanged) { self->sendLockState(i); }   /* not: if (lockChanged && self->active[i]) self->channels[i].sendLeds(); */
```
