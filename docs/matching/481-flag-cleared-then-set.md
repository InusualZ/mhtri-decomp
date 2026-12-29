---
id: 481
title: A flag cleared then set under an if colours as two definitions: assign the condition to the flag in one statement
status: works
problem: A loop's `bool` flag and a strength-reduced offset swap two callee-saved registers (retail `li r30,0` for the offset and r31 for the flag, ours the reverse); the flag is written `hot = 0; if (a && b) hot = 1;`.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
related: [462]
---

# 481. A flag cleared then set under an if colours as two definitions: assign the condition to the flag in one statement

**Problem.** A draw loop computes a highlight flag with `hot = 0; if (page == i && chk_pointer() == 0) hot = 1;`.
It then passes the flag to a call and tests it after the call. Retail holds the flag in r31 and the loop's
strength-reduced table offset in r30. Ours swaps them, and every opcode matches. Declaration orders make it worse.

**Why it happens.** The `0` and `1` stores are separate definitions on two paths that merge, so the flag's node
gets a different cost and interference shape than a single definition has. A short-circuit assignment
(`hot = a && b;`) also has two paths, but the frontend builds them as one value of the `&&` expression. That node
is coloured where retail's is.

**How to work it.** When a flag starts cleared and is then set under a condition, assign the condition directly:
`hot = slot->page_index == i && chk_pointer() == 0;`. The branches stay the same (both tests short-circuit), and
only the colouring moves. Compare idea 462 for flags assigned in both arms of an `if`.

**Result.** `menu/menu_plsearch` `mailbox_reply_draw` 99.65 -> 100 % (452 B, the same size). Moving the `hot`
declaration measured 99.25. A dead `ofs` counter that the loop stepped beside `i` was removed with no change.
The form is not general. The same rewrite at eleven other `x = 0; if (c) x = 1;` sites in `menu/` and `Pl/pl_act`
lowered a matched row or changed nothing, so try it only where the flag is the swapped register.

**Example.**

```
for (i = 0; i < 3; i++) {
    rows = (u16*)get_menu_lsp_tbl(0x121);
    put_lsp_anchor_offset(rows[i], &at, pos);
    hot = slot->page_index == i && chk_pointer() == 0;
    ...
    spr.color = GetMenuFontColor(usable, hot, lit, 0);
```
