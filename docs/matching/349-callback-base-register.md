---
id: 349
title: Check for a third callback argument when the base stays in r5
status: works
problem: A callback receives two field addresses in r3 and r4. Retail keeps their base in r5 and uses r6 for the callback table.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo:
related: [215, 333]
---

# 349. Check for a third callback argument when the base stays in r5

At +0x22C in `quest_start_load`, retail loads `quest_work_ptr` into r5.
It derives the first key address through the quest record in r3 and
the second from the work block in r4. It then loads the callback table
through r6. The original two-argument declaration let MWCC overwrite
the base in r4 and use r5 for the table.

Check whether the base survives until the indirect call and whether
another callback in the same table takes that context. Here
`NoraSetProc::element_ck` also takes a quest pointer as argument three.
Passing the same pointer to `key_match` reproduced all six differing
instructions. The 1,508-byte function and all 83 relocations matched.

This is an inferred signature. The call site establishes the register
contents. Confirming that the callback consumes r5 requires the installed
callback body. Record that distinction in the unit header and check
every declaration, assignment and caller when changing a callback type.
