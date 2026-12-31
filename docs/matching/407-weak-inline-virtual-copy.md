---
id: 407
title: A weak inline-virtual copy with no relocation in its range was emitted by a virtual call in the function before it
status: works
problem: A tiny accessor (`lbz r3,0x17E8(r3); blr`) sits between a unit's own functions, nothing in the unit references it, and only other units' class tables point at it, so it scores 0 and looks like a foreign function.
tags: [vtable, sections, source-shape]
applies: [GC/3.0a5.2, Wii/1.3]
demo: 
---

# 407. A weak inline-virtual copy with no relocation in its range was emitted by a virtual call in the function before it

**Problem.** A 4- to 64-byte function sits between a unit's members, no relocation in the unit names it, and the
class tables that point at it belong to other units. It scores 0 because our object never emits it.

**Why it happens.** MWCC emits the weak out-of-line copy of an inline function as soon as a function body "uses" it,
and a *virtual* call to an inline virtual counts as a use even though the call goes through the table (no `bl`, no
relocation). The copy is placed right after the calling function, in first-use order. The linker keeps the first
copy in link order, so every later unit's table points at this one.

**How to work it.** Read the virtual-call slot offsets (`lwz r12,N(r12)`) in the function just before the copy, find
the class tables that hold the copy at that slot (`tools/units/callers.py <addr> --pointers`), and give the static
type of the object the caller calls through the real class whose inline virtual sits in that slot. The copy then comes
out under that class's mangled name; rename the map row to it. The return type matters for the body: a `bool`
accessor over a `u8` field adds a normalisation; `BOOL` (or a `bool` field) keeps `lbz r3; blr`.

**Result.** homebutton/hkb_keyboard: `isPredicting__18HbmKbWidgetPrimaryFv` (0x805365D4), `getPredictWidget__10SysKbdViewFv`
(0x805365DC) and `getLayoutMode__13HbmKbListBaseFv` (0x80536DB8) 0 -> 100 once `HkbKeyboardBase::mpContext` is the
real `SysKbdView*` (menu/menu_sysmsg.h); matched functions 137 -> 140 of 145, no other function changed. The same
mechanism places `g3d/g3d_scninline.cpp`'s `IScnObjCallback::ExecCallback_*` copies after each `CheckCallback_*`.

**Example.**

```
class W { public: virtual BOOL isOn() { return mOn; } u8 mOn; };
class M { public: virtual W* getW() { return mW; } W* mW; };
void K::onEvent() { if (!mpM->getW()->isOn()) { ... } }  // emits weak W::isOn and M::getW right after K::onEvent
```

Also: `homebutton/hkb_keyboard` 0x8053658C, `SysKbdPanelView::canConvert` made inline in menu/menu_sysmsg.h
(`hbmPanelGetInputTarget(this, 0) == mModeView`): HkbKeyboardBase::onPaneEvent's call emits its 64-byte weak copy
right after onPaneEvent, 0 -> 100.
