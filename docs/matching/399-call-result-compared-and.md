---
id: 399
title: A call result compared and stored raw, never narrowed, is a bool: give the callee, the local and the field bool
status: works
problem: Ours narrows a call result with `clrlwi` or `extsb` before a compare or a byte store; retail uses `r3` as it is
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 399. A call result compared and stored raw, never narrowed, is a bool: give the callee, the local and the field bool

**Problem.** A function returns a yes/no answer. The caller compares it with 1 and stores it in a byte field. Every integer type for the local
and the field adds a narrowing that retail does not have.

**Why it happens.** The compiler knows that a `bool` is already 0 or 1, so it needs no narrowing for a byte store or for a compare. An
integer type of any width must be narrowed or extended somewhere.

**How to work it.** Read the callee. If it returns a comparison (`return x == 1;`), declare it `bool` in its owner header and its
definition, then make the caller's local and the field `bool`. Measure every caller: the definition compiles the same.

**Result.** enemy/enemy_control `enemy_control_move` 98.82 -> 100 %: `isReadyCountOne` (Network/network_pat_control) returns `bool`, and
`EmcWork::field_0x36A` is `bool`. Its 30 other callers are byte-identical.

**Example.**

```cpp
u8 ready = isReadyCountOne();   /* clrlwi */
bool ready = isReadyCountOne(); /* raw r3 */
```

`lb_barter_step` (lobby/fn_802FA9A0, 99.15 -> 99.89 %): `lb_barter_settle_ok_ck` and the field it sets are `bool`.
