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
 * events go to at +0x10.  onEvent is the first non-inline virtual (the key function, defined in
 * homebutton/hbm_kb_widget.cpp, which emits the table); the destructor and the empty handleInput are inline and
 * their weak copies are 0x8054FA34 and 0x805544DC.  The library's nw4rmanager::TiEventHandler (ACreTeam/cf-decomp
 * @ ecef279ab1d5 tiNw4rManager.h: onEvent hands the event to onTiEvent).
 * size: 0x14 */
class HbmKbHandlerBase : public HbmEventHandler {
public:
    HbmKbHandlerBase(u32 handlerId, HbmKbWidget* pWidget, HkbWidget* pListener)
        : id(handlerId), widget(pWidget), listener(pListener) {}

    /* slot +0x008 */ virtual ~HbmKbHandlerBase() {}
    /* untyped: caller-owned payload - the argument record of the event */
    /* slot +0x00C */ virtual void onEvent(u32 eventId, u32 event, void* data);
    /* slot +0x018 */ virtual void handleInput(HbmKbPartView* sender, u32 event, const HbmKbInputEvent* input) {}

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

/* The widget's primary base (class table 0x806500A0): the band's input widget with the keyboard layout block it was
 * given, its flags and the owner that built it, and the slots 0x24..0x48 of the widget's tables (0x08..0x20 are the
 * input widget's).  `init` is its first non-inline virtual and is defined in homebutton/hbm_kb_widget.cpp, which
 * emits the table.  GUESS names for slots 0x20..0x48 (read off the widget's overrides).
 * size: 0x17F4 (approximation: the layout block is a byte range the constructor clears) */
class HbmKbWidgetPrimary : public HkbInputWidget {
public:
    HbmKbWidgetPrimary(HbmKbOwnerView* pOwner) : flag_17E8(0), predictEnabled(1), textureMode(1), owner(pOwner) {
        memset(layoutBlock, 0, sizeof(layoutBlock));
    }

    /* slot +0x00C */ virtual void create(MEMAllocator* allocator) {}
    /* slot +0x008 */ virtual ~HbmKbWidgetPrimary() {}
    /* slot +0x010 */ virtual void init();
    /* slot +0x014 */ virtual void setEventSink(HkbEventSink* sink);
    /* slot +0x01C */ virtual void onCommand(u32 command, u32 arg);
    /* slot +0x020 */ virtual void onPaneEvent(u32 layout, const char* unused);
    /* slot +0x024 */ virtual void calcComponents();
    /* slot +0x028 */ virtual void refreshPredictOn();
    /* slot +0x02C */ virtual void refreshPredictOff();
    /* slot +0x030 */ virtual void clearCandidateTexts();
    /* slot +0x034 */ virtual BOOL isPredicting() { return flag_17E8; }
    /* slot +0x038 */ virtual void resetInputFocus();
    /* slot +0x03C */ virtual void setPredicting(u8 flag);
    /* slot +0x040 */ virtual void setInvalidMode(u8 flag);
    /* slot +0x044 */ virtual u8 isInvalidMode();
    /* slot +0x048 */ virtual void setTextureMode(u32 mode);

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

/* The widget's third base (+0x189C): the receiver of its pane events (slot 0x08 is HbmKbPredictWidget::handleEvent's adjustor
 * thunk).  size: 0x4 */
class HbmKbWidgetEventSink {
public:
    /* slot +0x008 */ virtual void handleEvent(u32 sender, s32 event, s32 arg);
}; /* size: 0x4 */

class HbmKbPredictWidget;

/* The prediction widget's pane handler (+0x18A0, class table 0x80650080): the pane handler with the widget it reports
 * to.  Its destructor is empty and inline (its deleting copy is 0x8054FB34); onPaneEvent is empty and defined in
 * homebutton/hbm_kb_widget.cpp (0x8055196C), the key function, so that unit emits the table.  GUESS name.
 * size: 0x10 */
class HbmKbPredictPaneHandler : public HbmPaneHandler {
public:
    HbmKbPredictPaneHandler(HbmKbPredictWidget* pWidget) : widget(pWidget) {}

    /* slot +0x018 */ virtual void onPaneEvent(HbmComponent* pComponent, u32 event, HbmPaneTrigger* pTrigger);
    /* slot +0x008 */ virtual ~HbmKbPredictPaneHandler() {}

    /* +0x0C */ HbmKbPredictWidget* widget;
}; /* size: 0x10 */

/* The keyboard widget as its constructor builds it: the primary base, the pane manager at +0x17F4 and the event sink
 * at +0x189C (class table 0x8064FEA0 with its secondary tables at +0x4C and +0xC0), then the pane handler, the text
 * buffer, the candidate list, the four handlers of its buttons and switch and its prediction mode byte.  The
 * destructor is the first declared non-inline virtual (the key function, defined in homebutton/hbm_kb_widget.cpp), so
 * the class table is emitted there together with the adjustor thunks of the overrides of the pane manager's and the
 * event sink's virtuals; `create` has no body of its own in a registered unit yet.  size: 0x1B8C */
class HbmKbPredictWidget : public HbmKbWidgetPrimary, public HbmPaneManager, public HbmKbWidgetEventSink {
public:
    HbmKbPredictWidget(HbmKbOwnerView* pOwner, nw4r::lyt::ResourceAccessor* resAccessor, const char* layoutName,
                       HbmSoundPlayer* sound)
        : HbmKbWidgetPrimary(pOwner), HbmPaneManager(resAccessor, layoutName, sound), paneHandler(this),
          textBuffer(NULL), allocator(NULL), candidates(0, (HbmKbWidget*)this, (HkbWidget*)(HbmKbWidgetEventSink*)this),
          leftHandler(1, (HbmKbWidget*)this, (HkbWidget*)(HbmKbWidgetEventSink*)this),
          rightHandler(2, (HbmKbWidget*)this, (HkbWidget*)(HbmKbWidgetEventSink*)this),
          switchHandler(3, (HbmKbWidget*)this, (HkbWidget*)(HbmKbWidgetEventSink*)this),
          windowHandler(4, (HbmKbWidget*)this, (HkbWidget*)(HbmKbWidgetEventSink*)this), predictMode(1) {}

    /* slot +0x008 */ virtual ~HbmKbPredictWidget();
    /* slot +0x00C */ virtual void create(MEMAllocator* allocator);
    /* slot +0x010 */ virtual void init();
    /* slot +0x020 */ virtual void onPaneEvent(u32 layout, const char* unused);
    /* slot +0x024 */ virtual void calcComponents();
    /* slot +0x028 */ virtual void refreshPredictOn();
    /* slot +0x02C */ virtual void refreshPredictOff();
    /* slot +0x030 */ virtual void clearCandidateTexts();
    /* slot +0x038 */ virtual void resetInputFocus();
    /* slot +0x03C */ virtual void setPredicting(u8 flag);
    /* slot +0x040 */ virtual void setInvalidMode(u8 flag);
    /* slot +0x048 */ virtual void setTextureMode(u32 mode);
    /* slot +0x0CC */ virtual void drawComponents();
    /* slot +0x0D0 */ virtual void scrollNextWord();
    /* slot +0x0D4 */ virtual void scrollPrevWord();
    /* slot +0x0D8 */ virtual void scrollNextPage();
    /* slot +0x0DC */ virtual void scrollPrevPage();
    /* slot +0x0E0 */ virtual void setPredictLook(s32 animate);
    /* slot +0x0E4 */ virtual void resetCandidate();
    /* slot +0x0E8 */ virtual void cancelCandidate();
    /* slot +0x0EC */ virtual void focusCandidate(s32 code);
    /* slot +0x0F0 */ virtual void updateScrollButtons();
    /* slot +0x0F4 */ virtual u16 getFirstWord();
    /* slot +0x0F8 */ virtual HbmKbCandidateList* getCandidateList() { return &candidates; }
    /* slot +0x0FC */ virtual void setPredictMode(u8 mode);
    /* slot +0x100 */ virtual u8 getPredictMode() { return predictMode; }
    /* slot +0x104 */ virtual void setSelected(s32 index);
    /* slot +0x108 */ virtual void setPressed(s32 index);
    /* slot +0x10C */ virtual s32 getPressed();
    /* slot +0x110 */ virtual void updateAreaWidth();
    /* slot +0x114 */ virtual void setWideScreen();
    /* slot +0x118 */ virtual void setStandardScreen();
    /* slot +0x11C */ virtual void unfocusParts();
    /* slot +0x120 */ virtual void handleEvent(u32 sender, s32 event, s32 arg);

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
    /* +0x1B88 */ u8 predictMode;
    /* +0x1B89 */ u8 pad_0x1B89[3];
}; /* size: 0x1B8C */

#endif

#ifdef __cplusplus
extern "C" {
#endif

void hbmKbCandScrollBy(HbmKbCandidateList* self, s32 delta);

void hbmKbCandOnScrolled(HbmKbCandidateList* self, s32 kind, s32 delta);

void hbmKbCandSelect(HbmKbCandidateList* self, s32 index);

void hbmKbCandShowSelected(HbmKbCandidateList* self);

void hbmKbSwitchOnPartEvent(HbmKbSwitchHandler* self, s32 kind, HbmKbPartView* sender, const HbmKbInputEvent* input);

#ifdef __cplusplus
}
#endif

#endif
