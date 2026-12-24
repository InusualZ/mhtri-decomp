---
id: 432
title: Missing const on a pointer parameter changes how the body copies and reloads
status: works
problem: A row differs only in copy and reload order around a pointer argument and no body spelling moves it.
tags: [source-shape]
applies: [Wii/1.3]
demo: 
---

# 432. Missing const on a pointer parameter changes how the body copies and reloads

**Problem.** A row differs only in copy and reload order around a pointer argument and no body spelling moves it.

**Why it happens.** `const` on a pointer parameter or a callback table changes the aliasing the compiler assumes.

**How to work it.** Compare the parameter's `const` against the SDK header, try it both ways, and sweep the unit's other open rows.

**Result.** `NHTTPi_SocSend` -> 100 %; gt2Connection with a non-const callbacks parameter: two rows -> 100 % (a `const` struct pointer copies differently).

**Example.**

```
int send(const Request* req, const u8* buf, int len);
```
