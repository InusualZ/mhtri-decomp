---
id: 411
title: A search loop and its scaled offset swap two saved registers: return from the loop inside an inline helper
status: works
problem: A search loop's index and scaled offset swap two saved registers (retail index r31, offset r30).
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo: 
---

# 411. A search loop and its scaled offset swap two saved registers: return from the loop inside an inline helper

**Problem.** A search loop's index and scaled offset swap two saved registers (retail index r31, offset r30).

**Why it happens.** Inlined, the loop index is a web of the helper and is numbered before the address temporary.

**How to work it.** Move the loop with its early returns into an inline member and have the caller return its result.

**Result.** `HkbKeyboardBase::findCommandByName` 93.33 -> 100 % (`HkbKeyState::findCommand`).

**Example.**

```
inline Command* findCommand(const char* name) { for (...) { if (match) return &cmd[i]; } return NULL; }
```
