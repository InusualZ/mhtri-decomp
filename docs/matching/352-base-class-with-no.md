---
id: 352
title: A base class with no key function gets a weak table the static initialiser loads by name
status: works
problem: A static initialiser loads a base class's table off the `.data` section anchor where retail loads it by its own name (`lis __vt__X@ha`)
tags: [vtable, data]
applies: [Wii/1.3]
demo: 
---

# 352. A base class with no key function gets a weak table the static initialiser loads by name

**Problem.** Once the classes are real and their tables are emitted, the unit's `__sinit_` still differs: retail loads the
base's table with its own `lis`/`addi __vt__10HkbKbState`, while ours reaches it as an offset from the register that holds
the start of `.data`, like the derived tables.

**Why it happens.** MWCC emits a table where the class's key function, the first virtual that is neither inline nor pure,
is defined (idea 68). That table is strong, and the initialiser addresses it off the section anchor. A class whose virtuals
are all inline or pure has no key function: its table is weak and deferred, and the initialiser names it.

**How to work it.** Read the relocations in the initialiser. For each table retail loads by name, leave the class without a
key function: define its remaining virtuals in the class body. Do this even when retail's copies of those functions sit
inside the unit's `.text` run, since that position does not show they were defined out of line. Tables come out in reverse
class order, weak ones included (idea 80), so a weak table of an unrelated header class moves with the place of the `#include`.

**Result.** homebutton/hbm_kb_event `__sinit_\hbm_kb_event_cpp`: 77.66 % with the state functions as free C functions,
91.8 % with real classes, 91.875 % with the classes declared before `homebutton/gui.h`, 100 % once the base's nine part
getters are defined in the class.

**Example.**

```cpp
class State {                        /* no key function: weak table, loaded by name */
public:
    virtual ~State() {}
    virtual void enter() = 0;
    virtual Panel* getPanel() { return owner->getPanel(); }   /* out of line, it would be the key function */
    Owner* owner;
};
class Closed : public State { public: virtual void enter(); };   /* enter: key function, strong table */
```
