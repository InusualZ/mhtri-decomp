---
id: 500
title: A step that ends in a loop with no entry branch is a do-while, not an increment before a while
status: works
problem: Retail's skip loop is `addi; load; cmp; beq back` with no `b` to a bottom test; ours has `addi; b test; addi; load; cmp; beq` (two increments, one branch more).
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 500. A step that ends in a loop with no entry branch is a do-while, not an increment before a while

**Problem.** A tokenizer steps past one delimiter and then past any run of the same delimiter. Retail's code is one
rotated loop: the increment, the load, the compare and a backward `beq` to the increment. Ours, written `i++;` followed by
`while (text[i] == '\t') i++;`, emits the first increment, a `b` to the loop's bottom test, a second increment as the
loop body and then the test: one instruction and one branch more, and every later address shifts.

**Why it happens.** MWCC lowers a `while` as an entry jump to a test placed after the body. It does not merge the
statement before the loop into the body, so the increment that precedes the `while` stays a separate block.
`do { i++; } while (text[i] == '\t');` is the loop retail has: the body runs once before the first test.

**How to work it.** When retail's loop has no entry `b` and its first instruction is the step the source writes before a
`while` of the same step, write it as a `do { step; } while (cond);`. Check the other loops of the function one by one:
the loops that keep an entry `b` in retail stay `while`.

**Result.** `Network/PatInterface` `handleNetworkState2Binary` (case 60's tab skip): 88.47 -> 89.58 %, 1040 -> 1032 B
(retail 992 B; the rest is the strength-reduced index, recorded in the unit header).

**Example.**

```c
i++;
while (text[i] == '\t') { i++; }          /* addi; b test; addi; lbzx; cmpwi; beq */
do { i++; } while (text[i] == '\t');      /* addi; lbzx; cmpwi; beq  (retail) */
```
