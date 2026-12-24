/*
 * homebutton/hkb_widget_tail.h - declarations of the symbols owned by `homebutton/hkb_widget_tail.cpp` that other units call or read.
 */
#ifndef HOMEBUTTON_HKB_WIDGET_TAIL_H
#define HOMEBUTTON_HKB_WIDGET_TAIL_H

#include "types.h"
#include "MEM/MEMAllocFromAllocator.h"
#include "homebutton/hkb_keyboard.h"
#include "homebutton/hkb_layout.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __cplusplus
}

class HkbKbdInputOwner;
struct HkbManager;

/* The USB keyboard's input widget (table .data 0x80658458, constructor 0x8056D814): the root's event sink, the
 * characters queued by its owner at +0x10, their count at +0x20, the first-activation flag at +0x21 and the owner
 * it reports to at +0x24.  homebutton/hkb_widget_tail.cpp defines the slot functions as free functions, so no table
 * is emitted.
 * size: 0x28 */
class HkbKbdInput : public HkbInputWidget {
public:
    HkbKbdInput(HkbKbdInputOwner* owner);

    /* untyped: byte range - the object's storage from the band allocator */
    static void* operator new(unsigned long size, MEMAllocator* allocator) {
        return MEMAllocFromAllocator(allocator, size);
    }

    /* slot +0x008 */ virtual ~HkbKbdInput();
    /* slot +0x010 */ virtual void init();
    /* Slot +0x020 holds hkbKbdInputUpdate, which reads its first argument as the keyboard manager. */
    /* slot +0x020 */ virtual void onPaneEvent(u32 event, const char* paneName);
    /* slot +0x024 */ virtual void queueKey(HkbManager* manager, u8 usage, s8 bReset);

    /* +0x10 */ u16 queue[8];
    /* +0x20 */ s8 queued;
    /* +0x21 */ s8 activated;
    /* +0x22 */ u8 unused_0x22[2];
    /* +0x24 */ HkbKbdInputOwner* owner;
}; /* size: 0x28 */

/* The USB keyboard's lock and shift state: the caps lock and the two shift keys, one bit each.  size: 0x1 */
class HkbKbdState {
public:
    HkbKbdState();
    ~HkbKbdState();
    void setCapsLock(const u8& bCapsLock);

    /* Returns whether a shift key is held. */
    bool isShiftHeld() const { return mbLeftShift || mbRightShift; }

    /* +0x0 */ u8 mbCapsLock : 1;
    /* +0x0 */ u8 mbLeftShift : 1;
    /* +0x0 */ u8 mbRightShift : 1;
}; /* size: 0x1 */

/* The keyboard's layout: a nw4r layout whose animation files become HkbAnimTransform objects.  size: 0x20 */
class HkbLayout : public nw4r::lyt::Layout {
public:
    /* untyped: byte range - the RLAN resource image */
    virtual nw4r::lyt::AnimTransform* CreateAnimTransform(const void* animResBuf,
                                                          nw4r::lyt::ResourceAccessor* pResAcsr);
    /* homebutton/hbm_value.cpp defines it; declared after CreateAnimTransform so the class table stays
     * homebutton/hkb_widget_tail.cpp's. */
    virtual ~HkbLayout();
}; /* size: 0x20 */

class HkbAnimTransform;

extern "C" {
/* Binds the animation's contents named `name` to the pane. */
void hkbAnimBindNamedPane(HkbAnimTransform* anim, nw4r::lyt::Pane* pane, const char* name);

/* Hands the keyboard manager the key map of `layoutType` and `language`. */
void hkbKbdInputSetKeyMap(HkbKbdInput* self, s32 layoutType, s32 language);
}

/* Returns the USB keyboard's state, built on first use. */
inline HkbKbdState& hkbGetKbdState() {
    static HkbKbdState sState;
    return sState;
}
#endif

#endif
