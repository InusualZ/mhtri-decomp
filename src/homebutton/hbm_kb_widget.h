/*
 * homebutton/hbm_kb_widget.h - declarations of the symbols owned by `homebutton/hbm_kb_widget.cpp` that other units call or read.
 */
#ifndef HOMEBUTTON_HBM_KB_WIDGET_H
#define HOMEBUTTON_HBM_KB_WIDGET_H

#include "types.h"
#include "homebutton/hkb_widget.h"

class HbmKbWidget;
class HbmKbCandidateList;
class HbmKbSwitchHandler;
class HbmKbPartView;
struct HbmKbInputEvent;

#ifdef __cplusplus
#include "gx.h"
#include "Runtime.PPCEABI.H/memset.h"
#include "MEM/MEMAllocFromAllocator.h"
#include "homebutton/hbm_value.h"
#include "homebutton/hkb_keyboard.h"
#include "homebutton/hbm_widget.h"
#include "homebutton/hbm_kb_scroller.h"

class HbmKbOwnerView;
class HbmKbPartView;
class HbmKbWordPartView;
class HbmKbButtonView;
class HbmKbHighlightView;
class HbmKbHandlerBase;

/* The prediction dictionary the candidate list shows: the word count, then the words (61 wide characters each).
 * size: 0x4 + count * 0x7A */
struct HbmKbCandidateSet {
    /* +0x00 */ s32 count;
    /* +0x04 */ wchar_t words[1][0x3D];
}; /* size: 0x7E (approximation: the word array runs to `count`) */

struct HbmKbInputEvent;

/* The primary base of the prediction window's input handlers and of the candidate list (class table 0x80650064): an
 * event handler with the handler's id at +0x08, the keyboard widget it belongs to at +0x0C and the listener its
 * events go to at +0x10.  Its members are defined below as C functions (0x8054FA34, 0x805544CC, 0x805544DC), so
 * its table is not emitted here.
 * size: 0x14 */
class HbmKbHandlerBase : public HbmEventHandler {
public:
    HbmKbHandlerBase(u32 handlerId, HbmKbWidget* pWidget, HkbWidget* pListener)
        : id(handlerId), widget(pWidget), listener(pListener) {}

    /* slot +0x008 */ virtual ~HbmKbHandlerBase() {}
    /* untyped: caller-owned payload - the argument record of the event */
    /* slot +0x00C */ virtual void onEvent(u32 eventId, u32 event, void* data);
    /* slot +0x018 */ virtual void handleInput(HbmKbPartView* sender, u32 event, const HbmKbInputEvent* input);

    /* +0x08 */ u32 id;
    /* +0x0C */ HbmKbWidget* widget;
    /* +0x10 */ HkbWidget* listener;
}; /* size: 0x14 */

/* The input record the handlers read: the pointer position at +0x00, the trigger kind at +0x04, the trigger flags at
 * +0x0C and the button state at +0x10.  size: 0x14 */
struct HbmKbInputEvent {
    /* +0x00 */ s32 position;
    /* +0x04 */ u32 trigger;
    /* +0x08 */ u32 unused_0x08;
    /* +0x0C */ u32 flags;
    /* +0x10 */ u32 state;
}; /* size: 0x14 */

/* The handler of one prediction-window scroll button (class table 0x8065001C): the button's key and base
 * components and its part.  Its members are defined below as C functions, so its table is not emitted here.
 * size: 0x20 */
class HbmKbButtonHandler : public HbmKbHandlerBase {
public:
    HbmKbButtonHandler(u32 handlerId, HbmKbWidget* pWidget, HkbWidget* pListener);

    /* slot +0x008 */ virtual ~HbmKbButtonHandler() {}
    /* slot +0x018 */ virtual void handleInput(HbmKbPartView* sender, u32 event, const HbmKbInputEvent* input);

    /* +0x14 */ HbmKbButtonView* keyComponent;
    /* +0x18 */ HbmKbButtonView* baseComponent;
    /* +0x1C */ HbmKbPartView* part;
}; /* size: 0x20 */

/* The handler of the prediction on/off switch (class table 0x8064FFF0): the on and off buttons' key and base
 * components and their parts, and the listener of the parts' animations at +0x14.  Its members are defined below
 * as C functions, so its table is not emitted here.  size: 0x30 */
class HbmKbSwitchHandler : public HbmKbHandlerBase, public HbmKeyListener {
public:
    HbmKbSwitchHandler(u32 handlerId, HbmKbWidget* pWidget, HkbWidget* pListener);

    /* slot +0x008 */ virtual ~HbmKbSwitchHandler() {}
    /* slot +0x018 */ virtual void handleInput(HbmKbPartView* sender, u32 event, const HbmKbInputEvent* input);
    /* slot +0x008 */ virtual void onAnimEvent(u32 event, HbmKey* key, HbmKeyAnim* anim);

    /* +0x18 */ HbmKbButtonView* onKey;
    /* +0x1C */ HbmKbPartView* source;
    /* +0x20 */ HbmKbButtonView* offKey;
    /* +0x24 */ HbmKbButtonView* offBase;
    /* +0x28 */ HbmKbPartView* onButton;
    /* +0x2C */ HbmKbPartView* offButton;
}; /* size: 0x30 */

/* The handler of the prediction window (class table 0x8064FFC4): its key component and its part, and the listener
 * of the part's animations at +0x14.  Its members are defined below as C functions, so its table is not emitted
 * here.  size: 0x20 */
class HbmKbWindowHandler : public HbmKbHandlerBase, public HbmKeyListener {
public:
    HbmKbWindowHandler(u32 handlerId, HbmKbWidget* pWidget, HkbWidget* pListener);

    /* slot +0x008 */ virtual ~HbmKbWindowHandler() {}
    /* slot +0x008 */ virtual void onAnimEvent(u32 event, HbmKey* key, HbmKeyAnim* anim);

    /* +0x18 */ HbmKbButtonView* keyComponent;
    /* +0x1C */ HbmKbPartView* part;
}; /* size: 0x20 */

/* The scroll-listener base of the candidate list (+0x14, its table 0x80650054): the scroller reports the end of a
 * scroll through it.  size: 0x04 */
class HbmKbScrollListener {
public:
    /* slot +0x008 */ virtual void onScrolled(s32 kind, s32 delta);
}; /* size: 0x04 */

/* The prediction-candidate list embedded in the keyboard widget (+0x18B8): twenty word slots (a text pane, its
 * frame and its highlight each), the window it scrolls through the dictionary and the scroller that moves it.
 * Its members are defined below as C functions, so its table (0x80650038) is not emitted here.
 * size: 0x200 */
class HbmKbCandidateList : public HbmKbHandlerBase, public HbmKbScrollListener {
public:
    HbmKbCandidateList(u32 handlerId, HbmKbWidget* pWidget, HkbWidget* pListener);

    /* slot +0x008 */ virtual ~HbmKbCandidateList() {}
    /* slot +0x018 */ virtual void handleInput(HbmKbPartView* sender, u32 event, const HbmKbInputEvent* input);
    /* slot +0x008 */ virtual void onScrolled(s32 kind, s32 delta);

    /* +0x018 */ HbmKbScrollerView scroller;
    /* +0x028 */ f32 value_028;
    /* +0x02C */ u8 flag_02C;
    /* +0x02D */ u8 flag_02D;
    /* +0x02E */ u8 unused_0x02E[2];
    /* +0x030 */ u32 value_030;
    /* +0x034 */ u8 unused_0x034[4];
    /* +0x038 */ HbmKbWordPartView* texts[20];
    /* +0x088 */ HbmKbWordPartView* frames[20];
    /* +0x0D8 */ HbmKbPartView* area;
    /* +0x0DC */ HbmKbPartView* window;
    /* +0x0E0 */ HbmKbHighlightView* highlights[20];
    /* +0x130 */ HbmIdValue highlightValues[20];
    /* +0x1D0 */ s32 selected;
    /* +0x1D4 */ s32 pressed;
    /* +0x1D8 */ s32 first;
    /* +0x1DC */ f32 scroll;
    /* +0x1E0 */ s32 count;
    /* +0x1E4 */ s32 shownFirst;
    /* +0x1E8 */ s32 shownLast;
    /* +0x1EC */ s32 lastWhole;
    /* +0x1F0 */ f32 tailOffset;
    /* +0x1F4 */ f32 areaWidth;
    /* +0x1F8 */ u8 touched;
    /* +0x1F9 */ u8 unused_0x1F9[3];
    /* +0x1FC */ HbmKbCandidateSet* words;
}; /* size: 0x200 */

/* The polymorphic head of the widget's primary base: its first word after the guard bytes is cleared before the table
 * pointer is stored (playbook 272), so it is a base of its own; `create` is declared first and defined by no unit
 * here, so no table of this class is emitted.  size: 0x10 */
class HbmKbWidgetRoot {
public:
    HbmKbWidgetRoot() : field_0x0C(0) {}

    /* slot +0x008 */ virtual ~HbmKbWidgetRoot() {}
    /* slot +0x00C */ virtual void create(MEMAllocator* allocator);

    /* +0x04 */ u8 unused_0x04[8];
    /* +0x0C */ u32 field_0x0C;
}; /* size: 0x10 */

/* The widget's primary base (class table 0x806500A0): its layout block, its flags and the owner that built it, with the
 * seventeen slots of the widget's primary table (0x08..0x48; its destructor runs no code of its own).
 * size: 0x17F4 (approximation: the layout block is a byte range the constructor clears) */
class HbmKbWidgetPrimary : public HbmKbWidgetRoot {
public:
    HbmKbWidgetPrimary(HbmKbOwnerView* pOwner) : flag_17E8(0), predictEnabled(1), textureMode(1), owner(pOwner) {
        memset(layoutBlock, 0, sizeof(layoutBlock));
    }

    /* slot +0x00C */ virtual void create(MEMAllocator* allocator);
    /* slot +0x008 */ virtual ~HbmKbWidgetPrimary() {}
    /* slot +0x010 */ virtual void init();
    /* slot +0x014 */ virtual void setState(s32 state);
    /* untyped: caller-owned payload - the record the property id selects */
    /* slot +0x018 */ virtual void setProperty(u32 id, void* value);
    /* slot +0x01C */ virtual void v_0x01C();
    /* slot +0x020 */ virtual void v_0x020();
    /* slot +0x024 */ virtual void v_0x024();
    /* slot +0x028 */ virtual void v_0x028();
    /* slot +0x02C */ virtual void v_0x02C();
    /* slot +0x030 */ virtual void v_0x030();
    /* slot +0x034 */ virtual bool isPredicting();
    /* slot +0x038 */ virtual void v_0x038();
    /* slot +0x03C */ virtual void setActive(s32 active);
    /* slot +0x040 */ virtual void v_0x040();
    /* slot +0x044 */ virtual bool isLocked();
    /* slot +0x048 */ virtual void v_0x048();

    /* +0x0010 */ u8 layoutBlock[0x17D8];
    /* +0x17E8 */ u8 flag_17E8;
    /* +0x17E9 */ u8 predictEnabled;
    /* +0x17EA */ u8 pad_0x17EA[2];
    /* +0x17EC */ u32 textureMode;
    /* +0x17F0 */ HbmKbOwnerView* owner;
}; /* size: 0x17F4 */

/* The widget's first two bases, its primary base and its pane manager at +0x17F4: the conversion between them is
 * the compiler's.  size: 0x189C (approximation: only the bases' layout is used) */
class HbmKbWidgetBases : public HbmKbWidgetPrimary, public HbmPaneManager {};

/* The widget's third base (+0x189C): the receiver of its pane events (slot 0x08 is hbmKbWidgetHandleEvent's adjustor
 * thunk 0x805546AC).  size: 0x4 */
class HbmKbWidgetEventSink {
public:
    /* slot +0x008 */ virtual void handleEvent(u32 sender, s32 event, s32 arg);
}; /* size: 0x4 */

class HbmKbPredictWidget;

/* The prediction widget's pane handler (+0x18A0, class table 0x80650080): the pane handler with the widget it reports
 * to.  Its destructor is empty (its deleting copy is hbm_kb_widget.cpp's 0x8054FB34) and its table is not emitted
 * here.  GUESS name.  size: 0x10 */
class HbmKbPredictPaneHandler : public HbmPaneHandler {
public:
    HbmKbPredictPaneHandler(HbmKbPredictWidget* pWidget) : widget(pWidget) {}

    /* slot +0x018 */ virtual void onPaneEvent(HbmComponent* pComponent, u32 event, HbmPaneTrigger* pTrigger);
    /* slot +0x008 */ virtual ~HbmKbPredictPaneHandler() {}

    /* +0x0C */ HbmKbPredictWidget* widget;
}; /* size: 0x10 */

/* The keyboard widget as its constructor builds it: the primary base, the pane manager at +0x17F4 and the event sink
 * at +0x189C (class table 0x8064FEA0 with its secondary tables at +0x4C and +0xC0), then the pane handler, the text
 * buffer, the candidate list and the four handlers of its buttons and switch.  A slot with no body here is declared
 * first, so it stays the key function and the table is not emitted here; the destructor is inline and reached
 * through hbmKbWidgetDestroy.  size: 0x1B88 */
class HbmKbPredictWidget : public HbmKbWidgetPrimary, public HbmPaneManager, public HbmKbWidgetEventSink {
public:
    HbmKbPredictWidget(HbmKbOwnerView* pOwner, nw4r::lyt::ResourceAccessor* resAccessor, const char* layoutName,
                       HbmSoundPlayer* sound)
        : HbmKbWidgetPrimary(pOwner), HbmPaneManager(resAccessor, layoutName, sound), paneHandler(this),
          textBuffer(NULL), allocator(NULL), candidates(0, (HbmKbWidget*)this, (HkbWidget*)(HbmKbWidgetEventSink*)this),
          leftHandler(1, (HbmKbWidget*)this, (HkbWidget*)(HbmKbWidgetEventSink*)this),
          rightHandler(2, (HbmKbWidget*)this, (HkbWidget*)(HbmKbWidgetEventSink*)this),
          switchHandler(3, (HbmKbWidget*)this, (HkbWidget*)(HbmKbWidgetEventSink*)this),
          windowHandler(4, (HbmKbWidget*)this, (HkbWidget*)(HbmKbWidgetEventSink*)this) {}

    /* slot +0x010 */ virtual void init();
    /* slot +0x008 */ virtual ~HbmKbPredictWidget() {
        textBuffer->~HbmKbTextBuffer();
        MEMFreeToAllocator(allocator, textBuffer);
        for (HbmKey* key = (HbmKey*)nw4r::ut::List_GetNext(&mComponents, NULL); key != NULL;
             key = (HbmKey*)nw4r::ut::List_GetNext(&mComponents, NULL)) {
            nw4r::ut::List_Remove(&mComponents, key);
            key->destroy(allocator);
        }
    }

    /* +0x18A0 */ HbmKbPredictPaneHandler paneHandler;
    /* +0x18B0 */ HbmKbTextBuffer* textBuffer;
    /* +0x18B4 */ MEMAllocator* allocator;
    /* +0x18B8 */ HbmKbCandidateList candidates;
    /* +0x1AB8 */ HbmKbButtonHandler leftHandler;
    /* +0x1AD8 */ HbmKbButtonHandler rightHandler;
    /* +0x1AF8 */ HbmKbSwitchHandler switchHandler;
    /* +0x1B28 */ GXTexObj textureOn;
    /* +0x1B48 */ GXTexObj textureOff;
    /* +0x1B68 */ HbmKbWindowHandler windowHandler;
}; /* size: 0x1B88 */

#endif

#ifdef __cplusplus
extern "C" {
#endif

/* untyped: opaque band object - the widget or a class derived from it */
void* hbmKbWidgetDestroy(void* self, s32 flag);

void hbmKbWidgetShowPredictInput(HbmKbWidget* self);

void hbmKbWidgetDrawCandidates(HbmKbWidget* self);

void hbmKbWidgetUpdateCandidates(HbmKbWidget* self);

void hbmKbWidgetHandleEvent(HbmKbWidget* self, u32 sender, s32 event, s32 arg);

void fn_80551EB0(HkbWidget* self);

void fn_80551F08(HkbWidget* self);

void hbmKbCandScrollBy(HbmKbCandidateList* self, s32 delta);

void hbmKbCandOnScrolled(HbmKbCandidateList* self, s32 kind, s32 delta);

void hbmKbCandSelect(HbmKbCandidateList* self, s32 index);

void hbmKbCandShowSelected(HbmKbCandidateList* self);

void hbmKbSwitchOnPartEvent(HbmKbSwitchHandler* self, s32 kind, HbmKbPartView* sender, const HbmKbInputEvent* input);

#ifdef __cplusplus
}
#endif

#endif
