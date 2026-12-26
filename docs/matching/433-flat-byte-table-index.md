---
id: 433
title: add r,index,base where an array of 2-byte structs gives add r,base,index: index a flat byte table
status: works
problem: Retail adds the index first (`add r,index,base`); an array of 2-byte structs gives the opposite order.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 433. add r,index,base where an array of 2-byte structs gives add r,base,index: index a flat byte table

**Problem.** Retail adds the index first (`add r,index,base`); an array of 2-byte structs gives the opposite order.

**Why it happens.** The struct subscript and the flat subscript sum their operands in different orders.

**How to work it.** Declare a flat byte table and index `row * 2 + column`.

**Result.** mh3_pad `lang_index_set` 99 -> 100 % with `strap_tpl_load` still 100 % (row structs, `u8[8][2]` and an inline getter stayed at 99 %).  It holds for 4-byte rows too: ai/ai_npc `fn_802D66B8` 99.76 -> 100 % and `fn_802D6690` 99.0 -> 100 % (`u8 tbl[6 * 4]` indexed `i * 4 + column`; the 4-byte struct, `&tbl[i]`, `tbl + i` and a row pointer stayed at 99 %, and `fn_802D6690` no longer needs its scoped `opt_propagation off`). lobby/fn_802FA9A0 `lb_kujira_day_step` 99.91 -> 100 % (`ranges[n * 2]`/`[n * 2 + 1]` for a `{min, max}` struct array; a pointer sum, `const` or a sized array measured lower).

**Example.**

```
lang_tbl[lang * 2 + 1]
```
