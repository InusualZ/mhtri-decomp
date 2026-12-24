/*
 * homebutton/hbm_value.h - declarations of the symbols owned by `homebutton/hbm_value.cpp` that other units call or read.
 */
#ifndef HOMEBUTTON_HBM_VALUE_H
#define HOMEBUTTON_HBM_VALUE_H

#include "types.h"
#include "homebutton/hbm_widget.h"
#include "homebutton/hbm_vu_object.h"

#ifdef __cplusplus
extern "C" {
#endif

struct HbmTextWriter;

/* Stores the writer's standard-screen flag and loads the 4:3 (set) or 16:9 screen rectangle. */
void hbmTextWriterSetStandardScreen(struct HbmTextWriter* writer, s32 standard);

/* Prints `code`, or '*' while the writer masks its input. */
f32 hbmTextWriterPrintChar(struct HbmTextWriter* writer, u16 code);

extern f32 lbl_8079D700;

/* The text writer (the panel's +0x10 sub-object) and the band's text buffer, as the callers name them. */
struct HbmTextWriter;
struct HbmTextCaret;
#ifdef __cplusplus
class HbmTextBuffer;
#endif

/* Hands the text writer the characters [start, end) of `text`. */
void hbmTextWriterSetText(struct HbmTextWriter* writer, const u16* text, u32 start, u32 end);
/* Draws the lines [line, lineEnd) from the character `position` on, reporting the caret through `cursor`. */
void hbmTextWriterDrawLine(struct HbmTextWriter* writer, struct HbmTextCaret* caret, u32 position, s32 line, s32 lineEnd);
/* Draws the writer's text, the caret at `cursor`. */
void hbmTextWriterDraw(struct HbmTextWriter* writer, struct HbmTextCaret* caret);
/* Initialises the text writer. */
void hbmTextWriterInit(struct HbmTextWriter* writer);
#ifdef __cplusplus
/* The text buffer's setters: replace the text, clear it, type `text` under input mode `mode`, set the mode. */
void hbmTextSet(HbmTextBuffer* self, const u16* text);
void hbmTextClear(HbmTextBuffer* self);
void hbmTextPutInMode(HbmTextBuffer* self, const u16* text, s32 mode);
void hbmTextSetInputMode(HbmTextBuffer* self, s32 mode);
#endif

/* Links the Vu object's parts to each other, hands them the layout and the language and initialises them. */
void hbmVuInitParts(VuObject* self);

/* Runs slot 0xCC on a 16:9 screen and slot 0xD0 otherwise, recording which in +0x3C. */
void hbmVuApplyAspectRatio(VuObject* self);

/* Reads the animation's current node out as an (id, frame) pair, or the empty pair. */
void hbmAnimSaveState(HbmWidgetNodeView* anim, HbmIdValue* out);

/* Puts the animation back on the node a saved (id, frame) pair names. */
void hbmAnimRestoreState(HbmWidgetNodeView* anim, const HbmIdValue* state);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
namespace nw4r {
namespace ut {
class Font;
struct Rect;
}  // namespace ut
}  // namespace nw4r

extern "C" {
/* Takes the font, clears the character-width cache and measures the codes 0x20..0x17F into it. */
void hbmTextWriterRefresh(struct HbmTextWriter* writer, const nw4r::ut::Font* font);
/* Saves the viewport and projection and sets up an orthographic draw clipped to `clip`. */
void hbmTextWriterBeginDraw(struct HbmTextWriter* writer, const nw4r::ut::Rect* clip);
}
#endif

#ifdef __cplusplus
#include "nw4r/fn_805012C4.h"
#include "homebutton/hkb_drawinfo.h"

struct MEMAllocator;
struct HkbManager;
class HbmEventHandler;
class HbmSoundPlayer;
struct HbmKeyAnim;
class HbmKey;

/* The text box the keyboard's text widgets lay their text in (.data 0x80652300). */
extern const char hbmKbTextBoxName[];


namespace nw4r {
namespace lyt {
class Pane;
class Layout;
class ResourceAccessor;
class TextBox;
class AnimTransform;
}  // namespace lyt
}  // namespace nw4r

class HbmComponent;
class HbmPaneHandler;

/* The component manager at the pane manager's +0x10 (the gui manager class of the band, table 0x80658358 in
 * homebutton/tiHKBManager.cpp's .data): its event handler, its allocator and its component list, then the slots the
 * band calls.  The destructor is declared first and defined by that unit, so the table is only referenced.
 * size: 0x18 */
class HbmPaneLayout {
public:
    HbmPaneLayout(HbmEventHandler* handler, MEMAllocator* allocator) : mpHandler(handler), mpAllocator(allocator) {
        nw4r::ut::List_Init(&mComponents, 8);
    }

    /* slot +0x008 */ virtual ~HbmPaneLayout();
    /* slot +0x00C */ virtual void v_0x00C();
    /* slot +0x010 */ virtual void v_0x010();
    /* slot +0x014 */ virtual void v_0x014();
    /* slot +0x018 */ virtual void v_0x018();
    /* slot +0x01C */ virtual void v_0x01C();
    /* slot +0x020 */ virtual void v_0x020();
    /* slot +0x024 */ virtual void v_0x024();
    /* slot +0x028 */ virtual void v_0x028();
    /* slot +0x02C */ virtual void v_0x02C();
    /* slot +0x030 */ virtual u32 v_0x030();
    /* slot +0x034 */ virtual void v_0x034();
    /* slot +0x038 */ virtual void setVisible(s32 visible);
    /* slot +0x03C */ virtual void v_0x03C();
    /* slot +0x040 */ virtual void v_0x040();
    /* slot +0x044 */ virtual void setMaxComponents(u32 count);
    /* slot +0x048 */ virtual void setLayout(nw4r::lyt::Layout* layout);
    /* slot +0x04C */ virtual HbmComponent* findComponent(nw4r::lyt::Pane* pane);
    /* slot +0x050 */ virtual void v_0x050();
    /* slot +0x054 */ virtual void setDrawInfo(nw4r::lyt::DrawInfo* drawInfo);
    /* slot +0x058 */ virtual void setEnable(s32 enable);

    /* +0x04 */ HbmEventHandler* mpHandler;
    /* +0x08 */ MEMAllocator* mpAllocator;
    /* +0x0C */ nw4r::ut::List mComponents;
}; /* size: 0x18 */

/* The pane manager's component manager as `createRoot` builds it (table 0x806582FC in homebutton/tiHKBManager.cpp's
 * .data; GUESS name): the base with a second list at +0x24.  Its first slot has no body here, so the table is only
 * referenced.  size: 0x30 */
class HbmPaneRoot : public HbmPaneLayout {
public:
    HbmPaneRoot(HbmEventHandler* handler, MEMAllocator* allocator)
        : HbmPaneLayout(handler, allocator), field_0x18(NULL), field_0x20(NULL) {
        nw4r::ut::List_Init(&mPanes, 8);
    }

    /* slot +0x008 */ virtual ~HbmPaneRoot();

    /* +0x18 */ u32 field_0x18;
    /* +0x1C */ u8 unused_0x1C[4];
    /* +0x20 */ u32 field_0x20;
    /* +0x24 */ nw4r::ut::List mPanes;
}; /* size: 0x30 */

/* The pane manager's cursor (embedded at its +0x8C): the last five panes it was pointed at, oldest first (the same
 * object as homebutton/hkb_keyboard.h's HkbRecentKeys, whose clear/push/getLast fill slots 0x08/0x0C/0x14 of its
 * table 0x80651814).  `reset` is declared first and defined nowhere, so the table is referenced, not emitted.
 * size: 0x18 (the vptr and five entries; the manager's allocator follows at +0xA4) */
class HbmPaneCursor {
public:
    HbmPaneCursor() { reset(); }

    /* slot +0x008 */ virtual void reset();
    /* slot +0x00C */ virtual void setTarget(u32 target);
    /* slot +0x010 */ virtual u32 getKey(u32 index);
    /* slot +0x014 */ virtual u32 getTarget();
    /* slot +0x018 */ virtual s32 getCapacity();

    /* Remembers `target` in the first free entry, or shifts the oldest out (slot 0x0C's body, inlined where the
     * cursor is a local object). */
    void push(u32 target) {
        if (mKeys[4] == 0) {
            for (s32 i = 0; i < 5; i++) {
                if (mKeys[i] == 0) {
                    mKeys[i] = target;
                    return;
                }
            }
        } else {
            for (s32 i = 0; i < 4; i++) {
                mKeys[i] = mKeys[i + 1];
                if (target == mKeys[i]) {
                    mKeys[i] = 0;
                }
            }
            mKeys[4] = target;
        }
    }

    /* +0x04 */ u32 mKeys[5];
}; /* size: 0x18 */

/* The band's pane manager (class table 0x806517A0 in this unit's .data): a layout, its root, its sound player, its
 * component list and its cursor.  Every keyboard, cellphone keypad and band widget derives from it; the slots
 * named v_0xNNN are not understood yet.  size: 0xA8 */
class HbmPaneManager {
public:
    HbmPaneManager() {}
    HbmPaneManager(nw4r::lyt::ResourceAccessor* resAccessor, const char* layoutName, HbmSoundPlayer* sound);
    /* slot +0x008 */ virtual ~HbmPaneManager();
    /* slot +0x00C */ virtual void create(MEMAllocator* allocator, HbmEventHandler* handler);
    /* slot +0x010 */ virtual void init();
    /* slot +0x014 */ virtual void v_0x014();
    /* slot +0x018 */ virtual void calcComponents();
    /* slot +0x01C */ virtual void drawComponents();
    /* slot +0x020 */ virtual u32 updateComponents();
    /* slot +0x024 */ virtual s32 onKeyRelease(HkbManager* manager);
    /* slot +0x028 */ virtual nw4r::lyt::Layout* getLayout();
    /* slot +0x02C */ virtual nw4r::lyt::TextBox* findTextBox(const char* name);
    /* slot +0x030 */ virtual u32 getHoldFrames(u32 channel, const char* name);
    /* slot +0x034 */ virtual void setInputActive(u8 active);
    /* slot +0x038 */ virtual void drawPane(const char* name);
    /* slot +0x03C */ virtual void setWideScreen();
    /* slot +0x040 */ virtual void setStandardScreen();
    /* slot +0x044 */ virtual void v_0x044();
    /* slot +0x048 */ virtual void setCursorTarget(u32 target);
    /* slot +0x04C */ virtual void resetCursor();
    /* slot +0x050 */ virtual void setPaneVisible(const char* name, s32 visible);
    /* slot +0x054 */ virtual s32 getPaneVisible(const char* name, u8* visible) const;
    /* slot +0x058 */ virtual void setPaneText(const char* name, const wchar_t* text);
    /* slot +0x05C */ virtual HbmKey* getPaneAnim(const char* name);
    /* slot +0x060 */ virtual HbmKey* getKeyAnim(u16 key);
    /* slot +0x064 */ virtual nw4r::ut::List* getComponentList();
    /* slot +0x068 */ virtual HbmPaneLayout* getRoot();
    /* slot +0x06C */ virtual void calcDrawMtx(nw4r::math::MTX34* out, const nw4r::lyt::DrawInfo& drawInfo,
                                             const nw4r::math::MTX34* mtx);
    /* slot +0x070 */ virtual HbmPaneLayout* createRoot(MEMAllocator* allocator, HbmEventHandler* handler);

    /* +0x04 */ nw4r::lyt::Layout* mpLyt;
    /* +0x08 */ const char* mpLayoutName;
    /* +0x0C */ nw4r::lyt::ResourceAccessor* mpResAccessor;
    /* +0x10 */ HbmPaneLayout* mpRoot;
    /* +0x14 */ HbmSoundPlayer* mpSound;
    /* +0x18 */ nw4r::lyt::DrawInfo mDrawInfo;
    /* +0x6C */ nw4r::ut::List mComponents;
    /* +0x78 */ nw4r::ut::Rect mScreenRect;
    /* +0x88 */ u8 mbInputActive;
    /* +0x89 */ u8 mbStandardAspect;
    /* +0x8A */ u8 pad_0x8A[2];
    /* +0x8C */ HbmPaneCursor mCursor;
    /* +0xA4 */ MEMAllocator* mpPaneAllocator;
}; /* size: 0xA8 */

/* An animation of a key's animation list: its transform, its kind, its frame and how it plays.  size: 0x18 */
struct HbmKeyAnim {
    /* +0x00 */ nw4r::lyt::AnimTransform* mpAnim;
    /* +0x04 */ u32 kind;
    /* +0x08 */ f32 frame;
    /* +0x0C */ bool bLoop;
    /* +0x0D */ bool bRecursive;
    /* +0x0E */ u8 pad_0x0E[2];
    /* +0x10 */ nw4r::ut::Link mLink;
}; /* size: 0x18 */

/* The receiver of a key's animation events (the key's +0x18): slot 0x08 hears an animation start (0) or end (1).
 * size: 0x4 (approximation: only the vptr is touched) */
class HbmKeyListener {
public:
    /* slot +0x008 */ virtual void onAnimEvent(u32 event, HbmKey* key, HbmKeyAnim* anim);
}; /* size: 0x4 */

/* The band's animated pane component (class table 0x8065184C in this unit's .data): its pane, its animation list
 * and its list link.  Keys, buttons and the widgets' parts derive from it and add their own state word at +0x2C.
 * size: 0x2C */
class HbmKey {
public:
    HbmKey(nw4r::lyt::Pane* pane) : mpPane(pane), mpCurAnim(NULL), mpListener(NULL) {
        nw4r::ut::List_Init(&mAnims, 0x10);
    }

    HbmKey(nw4r::lyt::Pane* pane, HbmKeyListener* listener) : mpPane(pane), mpCurAnim(NULL), mpListener(listener) {
        nw4r::ut::List_Init(&mAnims, 0x10);
    }

    /* slot +0x008 */ virtual void reset();
    /* slot +0x00C */ virtual void update();
    /* slot +0x010 */ virtual void setAnim(s32 anim);
    /* slot +0x014 */ virtual void setState(u32 state);
    /* slot +0x018 */ virtual s32 isAnimating();
    /* slot +0x01C */ virtual HbmKeyAnim* findAnim(u32 kind);
    /* slot +0x020 */ virtual ~HbmKey();

    void destroy(MEMAllocator* allocator);
    void addAnim(MEMAllocator* allocator, u32 kind, nw4r::lyt::AnimTransform* anim, bool loop, bool recursive);
    void addGroupAnim(MEMAllocator* allocator, u32 kind, nw4r::lyt::AnimTransform* anim, const char* group, bool loop,
                      bool recursive);

    /* +0x04 */ nw4r::lyt::Pane* mpPane;
    /* +0x08 */ nw4r::ut::List mAnims;
    /* +0x14 */ HbmKeyAnim* mpCurAnim;
    /* +0x18 */ HbmKeyListener* mpListener;
    /* +0x1C */ nw4r::ut::Link mLink;
    /* +0x24 */ u8 unused_0x24[8];
}; /* size: 0x2C */

/* The fixed part of the keyboard's text buffer: its capacity, length, text storage, pending dead key and allocator.
 * size: 0x1C */
class HbmKbTextBufferBase {
public:
    HbmKbTextBufferBase(u16 bufferCapacity)
        : capacity(bufferCapacity), length(0), text(NULL), workText(NULL), deadKey(0), bufferAllocator(NULL) {}

    /* slot +0x008 */ virtual ~HbmKbTextBufferBase();

    /* +0x04 */ u16 capacity;
    /* +0x06 */ u16 length;
    /* +0x08 */ u16 unused_0x08[2];
    /* +0x0C */ u16* text;
    /* +0x10 */ u16* workText;
    /* +0x14 */ u16 deadKey;
    /* +0x16 */ u8 pad_0x16[2];
    /* +0x18 */ MEMAllocator* bufferAllocator;
}; /* size: 0x1C */

/* The keyboard's text buffer (class table 0x806515D0 in this unit's .data; the same object as
 * homebutton/hbm_text_panel.cpp's HbmPanelItemView): the cursor, the selection's anchor and the input mode.  Its
 * constructor takes the character capacity (0x40 for the prediction widget, 0x200 for the text panel's buffers) and
 * resets it through slot 0xC4; the owner then creates it (slot 0x0C).  `create` is declared first so it stays the
 * class's key function; the destructor is homebutton/hbm_text_panel.cpp's (0x805426D8).  size: 0x50 */
class HbmKbTextBuffer : public HbmKbTextBufferBase {
public:
    HbmKbTextBuffer(u16 bufferCapacity = 0x40)
        : HbmKbTextBufferBase(bufferCapacity), cursor(0), anchor(0), selecting(0), inputMode(0) {
        reset();
    }

    /* slot +0x00C */ virtual void create(MEMAllocator* allocator);
    /* slot +0x008 */ virtual ~HbmKbTextBuffer();
    /* slot +0x010 */ virtual void v_0x010();
    /* slot +0x014 */ virtual void v_0x014();
    /* slot +0x018 */ virtual void v_0x018();
    /* slot +0x01C */ virtual void v_0x01C();
    /* slot +0x020 */ virtual void v_0x020();
    /* slot +0x024 */ virtual void v_0x024();
    /* slot +0x028 */ virtual void v_0x028();
    /* slot +0x02C */ virtual void v_0x02C();
    /* slot +0x030 */ virtual void v_0x030();
    /* slot +0x034 */ virtual void v_0x034();
    /* slot +0x038 */ virtual void v_0x038();
    /* slot +0x03C */ virtual void v_0x03C();
    /* slot +0x040 */ virtual void v_0x040();
    /* slot +0x044 */ virtual void v_0x044();
    /* slot +0x048 */ virtual void v_0x048();
    /* slot +0x04C */ virtual void v_0x04C();
    /* slot +0x050 */ virtual void v_0x050();
    /* slot +0x054 */ virtual void v_0x054();
    /* slot +0x058 */ virtual void v_0x058();
    /* slot +0x05C */ virtual void v_0x05C();
    /* slot +0x060 */ virtual void v_0x060();
    /* slot +0x064 */ virtual void v_0x064();
    /* slot +0x068 */ virtual void v_0x068();
    /* slot +0x06C */ virtual void v_0x06C();
    /* slot +0x070 */ virtual void v_0x070();
    /* slot +0x074 */ virtual void v_0x074();
    /* slot +0x078 */ virtual void v_0x078();
    /* slot +0x07C */ virtual void v_0x07C();
    /* slot +0x080 */ virtual void v_0x080();
    /* slot +0x084 */ virtual void v_0x084();
    /* slot +0x088 */ virtual void v_0x088();
    /* slot +0x08C */ virtual void v_0x08C();
    /* slot +0x090 */ virtual void v_0x090();
    /* slot +0x094 */ virtual void v_0x094();
    /* slot +0x098 */ virtual void v_0x098();
    /* slot +0x09C */ virtual void v_0x09C();
    /* slot +0x0A0 */ virtual void v_0x0A0();
    /* slot +0x0A4 */ virtual void v_0x0A4();
    /* slot +0x0A8 */ virtual void v_0x0A8();
    /* slot +0x0AC */ virtual void v_0x0AC();
    /* slot +0x0B0 */ virtual void v_0x0B0();
    /* slot +0x0B4 */ virtual void v_0x0B4();
    /* slot +0x0B8 */ virtual void v_0x0B8();
    /* slot +0x0BC */ virtual void v_0x0BC();
    /* slot +0x0C0 */ virtual void v_0x0C0();
    /* slot +0x0C4 */ virtual void reset();

    /* +0x1C */ u32 cursor;
    /* +0x20 */ u32 anchor;
    /* +0x24 */ u8 selecting;
    /* +0x25 */ u8 pad_0x25[3];
    /* +0x28 */ s32 inputMode;
    /* +0x2C */ u8 unused_0x2C[0x24];
}; /* size: 0x50 */

namespace nw4r {
namespace lyt {
class Group;
}  // namespace lyt
}  // namespace nw4r

/* A group of arrow keys (class table 0x80651830): the layout group and the keys of its panes, linked at their +0x24;
 * slot 0x10 updates the keys, 0x14 appends one, 0x18 hands them a key.  Its members are defined in
 * homebutton/hbm_value.cpp (init, the first non-inline virtual, is the key function, so that unit emits the table);
 * homebutton/hbm_kb_cursor.cpp's arrows build it.  GUESS names init and draw (the two empty slots).  size: 0x14 */
class HbmKbCursorKeyGroup {
public:
    HbmKbCursorKeyGroup(nw4r::lyt::Group* pGroup) : mpGroup(pGroup) { nw4r::ut::List_Init(&mKeys, 0x24); }

    /* slot +0x008 */ virtual void init();
    /* slot +0x00C */ virtual void draw();
    /* slot +0x010 */ virtual void update();
    /* slot +0x014 */ virtual void append(HbmKey* key);
    /* slot +0x018 */ virtual void select(u32 key);

    /* +0x04 */ nw4r::lyt::Group* mpGroup;
    /* +0x08 */ nw4r::ut::List mKeys;
}; /* size: 0x14 */
#endif

#endif
