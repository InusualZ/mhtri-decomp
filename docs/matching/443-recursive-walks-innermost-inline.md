---
id: 443
title: A recursive walk's innermost inline level falls out of line only with the library's full iterator nesting
status: works
problem: a recursive walk is inlined one call deeper than retail; retail's innermost loop calls GetBeginIter and operator!=
tags: [source-shape, pragma]
applies: []
demo:
---

# 443. A recursive walk's innermost inline level falls out of line only with the library's full iterator nesting

**Problem.** Retail inlines a recursive child-list walk three levels and calls two small iterator members at the innermost one; ours inlines them too and is 36 B short with a smaller frame.

**Why it happens.** The auto-inliner's depth budget counts every nested call. A simplified template (operator== comparing raw pointers, GetBeginIter building the iterator directly) is one level shallower than nw4r's, so the budget is never exhausted. `inline_depth` and the `inline_max_*` pragmas do not change it.

**How to work it.** Restore the library's nesting: `GetBeginIter()` through `detail::LinkListImpl::GetBeginIter()`, and the typed iterator's `operator==` through the detail iterator's `operator==`. Delete any hand-written `extern "C"` stand-in for the out-of-line copies and rename their map rows to the weak manglings.

**Result.** `homebutton/tiHKBManager` hkbGuiPaneManagerWalkInChildren 83.71 -> 100; no other function of the project moved. Either change alone: operator== alone 92.62; GetBeginIter alone not measured.

**Example.**

```
Iterator GetBeginIter() { return Iterator(detail::LinkListImpl::GetBeginIter()); }
friend bool operator==(Iterator a, Iterator b) { return a.mIterator == b.mIterator; }
```
