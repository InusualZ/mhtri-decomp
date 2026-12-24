/*
 * homebutton/hbm_kb_text_widget.h - the keyboard text widget's class chain (HbmKbTextWidget, its text panel and the
 * panel's bases), defined by `homebutton/hbm_text_panel.cpp` and shared with the units that construct it inline
 * (homebutton/hbm_value.cpp, homebutton/hbm_kb_event.cpp, homebutton/hbm_kb_cursor.cpp).  Moved unchanged from
 * homebutton/hbm_text_panel.cpp, where the evidence for each class stays in the unit's header comment.
 */
#ifndef HOMEBUTTON_HBM_KB_TEXT_WIDGET_H
#define HOMEBUTTON_HBM_KB_TEXT_WIDGET_H

#include "types.h"
#include "KPR/kpr.h"
#include "MTX/mtx.h"
#include "gx.h"
#include "MEM/MEMAllocFromAllocator.h"
#include "nw4r/ut_ResFont.h"
#include "homebutton/hbm_value.h"
#include "homebutton/hkb_keyboard.h"
#include "homebutton/hbm_kb_scroller.h"
#include "Runtime.PPCEABI.H/memset.h"

#ifdef __cplusplus
class HbmPanelItemView;
class HbmPanelOwnerView;
class HbmPanelView;

/* The mark record at +0xC0 of the text writer (the constructor stores 0xFFFF, 0 and a cleared byte).
 * size: 0x0C */
struct HbmTextWriterMark {
    HbmTextWriterMark() : index(0xFFFF), active(0) {}

    /* +0x00 */ u32 index;
    /* +0x04 */ u32 unused_0x04;
    /* +0x08 */ u8 active;
    /* +0x09 */ u8 pad_0x09[0x3];
};

/* The panel's text writer at +0x10: an nw4r::ut::CharWriter (0x4C bytes) whose class adds the vptr at its own +0x4C
 * (Panel805482CC_SubVtbl) and the layout state below.
 * size: 0x108 (the panel's constructor fills it through +0x105) */
struct HbmCharBox;

class HbmPanelSubView : public nw4r::ut::CharWriter {
    /* +0x00 is the CharWriter, +0x4C the compiler-emitted vptr */
public:
    HbmPanelSubView()
        : value_0x050(0), layoutWidth(640.0f), flag_0x09C(0), flag_0x09D(0), lastLine(0), lineSpace(0.0f),
          charSpacing(0.0f), fontWidth(0.0f), fontHeight(0.0f), value_0x0B4(0.0f), textHeight(0.0f), value_0x0BC(0),
          value_0x0CC(0), value_0x0D0(0), value_0x0D4(0), value_0x0D8(0), caretIndex(0), value_0x0E0(0),
          caretVisible(0), caretX(0.0f), caretY(0.0f), scrollY(0.0f), value_0x0F4(0), selectionVisible(0),
          flag_0x105(1) {
        memset(bytes_0x0F8, 0, sizeof(bytes_0x0F8));
    }

    /* slot +0x008 */ virtual void v_0x008();
    /* slot +0x00C */ virtual void v_0x00C();
    /* slot +0x010 */ virtual void v_0x010();
    /* slot +0x014 */ virtual void v_0x014();
    /* slot +0x018 */ virtual void v_0x018();
    /* slot +0x01C */ virtual void v_0x01C();
    /* slot +0x020 */ virtual void v_0x020(const nw4r::ut::Rect* clip);
    /* slot +0x024 */ virtual void v_0x024();
    /* slot +0x028 */ virtual f32 v_0x028();
    /* slot +0x02C */ virtual void v_0x02C();
    /* slot +0x030 */ virtual void v_0x030();
    /* slot +0x034 */ virtual s32 v_0x034();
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
    /* slot +0x068 */ virtual void v_0x068(HbmCharBox* box);
    /* slot +0x06C */ virtual void v_0x06C();
    /* slot +0x070 */ virtual void v_0x070();
    /* slot +0x074 */ virtual void v_0x074(s32 firstLine, s32 lastLine);
    /* slot +0x078 */ virtual void v_0x078(s32 first, s32 last);
    /* slot +0x07C */ virtual void v_0x07C();
    /* slot +0x080 */ virtual void v_0x080();
    /* slot +0x084 */ virtual void v_0x084();
    /* slot +0x088 */ virtual s32 v_0x088();
    /* slot +0x08C */ virtual u32 v_0x08C();
    /* slot +0x090 */ virtual void v_0x090();
    /* slot +0x094 */ virtual void v_0x094();

    /* +0x050 */ u32 value_0x050;          /* cleared by the constructor */
    /* +0x054 */ u8 unused_0x054[0x34];
    /* +0x088 */ nw4r::ut::Rect clip;      /* the clip rectangle slot 0x20 sets */
    /* +0x098 */ f32 layoutWidth;          /* 640 when constructed */
    /* +0x09C */ u8 flag_0x09C;            /* cleared by the constructor */
    /* +0x09D */ u8 flag_0x09D;
    /* +0x09E */ u8 pad_0x09E[0x2];
    /* +0x0A0 */ s32 lastLine;             /* the index of the last laid-out line */
    /* +0x0A4 */ f32 lineSpace;            /* the text box's line spacing */
    /* +0x0A8 */ f32 charSpacing;          /* added to the cursor after every printed character */
    /* +0x0AC */ f32 fontWidth;            /* the text box's font size */
    /* +0x0B0 */ f32 fontHeight;
    /* +0x0B4 */ f32 value_0x0B4;          /* cleared by the constructor */
    /* +0x0B8 */ f32 textHeight;           /* the laid-out text's height; the caret is on the last line below it */
    /* +0x0BC */ u32 value_0x0BC;          /* cleared by the constructor */
    /* +0x0C0 */ HbmTextWriterMark mark;
    /* +0x0CC */ u32 value_0x0CC;          /* the four words the constructor clears */
    /* +0x0D0 */ u32 value_0x0D0;
    /* +0x0D4 */ u32 value_0x0D4;
    /* +0x0D8 */ u32 value_0x0D8;
    /* +0x0DC */ s32 caretIndex;           /* the character the caret stands before */
    /* +0x0E0 */ u32 value_0x0E0;          /* cleared by the constructor */
    /* +0x0E4 */ u8 caretVisible;          /* cleared by hbmTextWriterHideCaret */
    /* +0x0E5 */ u8 pad_0x0E5[0x3];
    /* +0x0E8 */ f32 caretX;               /* cleared by the constructor */
    /* +0x0EC */ f32 caretY;
    /* +0x0F0 */ f32 scrollY;              /* the text's vertical scroll, copied from the panel's +0x1960 */
    /* +0x0F4 */ u32 value_0x0F4;          /* cleared by the constructor */
    /* +0x0F8 */ u8 bytes_0x0F8[0xC];      /* zero-filled by the constructor */
    /* +0x104 */ u8 selectionVisible;      /* cleared by hbmTextWriterHideSelection */
    /* +0x105 */ u8 flag_0x105;            /* set by the constructor */
    /* +0x106 */ u8 pad_0x106[0x2];
};

/* The panel's candidate strings at +0x118: a node (target +0x04, count +0x08) and 49 strings of 61 characters.
 * size: 0x1768 */
class HbmCandidateStrings {
public:
    HbmCandidateStrings() : target(0), count(0) {}

    /* slot +0x008 */ virtual void v_0x008();
    /* slot +0x00C */ virtual void v_0x00C();
    /* slot +0x010 */ virtual void v_0x010();
    /* slot +0x014 */ virtual void v_0x014();

    /* +0x00 is the compiler-emitted vptr */
    /* +0x04 */ u32 target;
    /* +0x08 */ s32 count;
    /* +0x0C */ u16 strings[49][61];
    /* +0x1766 */ u8 pad_0x1766[0x2];
};

/* The text panel's pane listener (class table 0x8064ECA0: hbmPanelHelperDeletingDtor, hbmTextPaneListenerOnEvent):
 * the keyboard widget creates it for its pane manager.  onPaneEvent is declared first, so it stays the class's key
 * function and the table is not emitted here (hbmTextPaneListenerOnEvent is its body as a C function).
 * size: 0x10 */
class HbmTextPaneListener : public HbmPaneHandler {
public:
    HbmTextPaneListener(HbmPanelView* pWidget) : widget(pWidget) {}

    /* slot +0x018 */ virtual void onPaneEvent(HbmComponent* pComponent, u32 event, HbmPaneTrigger* pTrigger);

    /* +0x0C */ HbmPanelView* widget;
}; /* size: 0x10 */

/* One line cell of the panel's text: the run of characters one laid-out paragraph holds, linked by index.
 * size: 0x08 */
struct HbmTextCell {
    /* +0x00 */ u16 prev;
    /* +0x02 */ u16 next;
    /* +0x04 */ u16 length;                /* the characters the cell holds */
    /* +0x06 */ u16 lines;                 /* the lines they lay out to */
};

/* The panel's line-cell list at +0x19E4: `count` free cells, then the free-list sentinel at [count] and the used-list
 * sentinel at [count + 1], linked by u16 index. Its shapes are ACreTeam/cf-decomp's RowInfoManager
 * (github.com/ACreTeam/cf-decomp @ ecef279ab1d5, tiInputForm.h).
 * size: 0x08 */
struct HbmTextCellList {
    HbmTextCell* at(u16 index) {
        return &cells[index];
    }
    HbmTextCell* freeList() {
        return at(getCount());
    }
    u16 getCount() const {
        return count;
    }
    HbmTextCell* usedList() {
        return at(getCount() + 1);
    }
    /* Unlinks `cell` and leaves it linked to itself. */
    void unlink(HbmTextCell* cell) {
        u16 prev = cell->prev;
        u16 next = cell->next;
        HbmTextCell* prevCell = at(cell->prev);
        u16 index = at(cell->next)->prev;

        at(cell->next)->prev = prev;
        prevCell->next = next;
        cell->prev = index;
        cell->next = index;
    }
    /* Links the detached `cell` in after `position`. */
    void insertAfter(HbmTextCell* position, HbmTextCell* cell) {
        if (cell->prev != cell->next) {
            return;
        }
        u16 index = cell->prev;
        u16 next = position->next;
        HbmTextCell* nextCell = at(position->next);

        cell->prev = nextCell->prev;
        cell->next = next;
        position->next = index;
        nextCell->prev = index;
    }
    /* Moves the first free cell to the end of the used list. */
    HbmTextCell* allocate() {
        HbmTextCell* cell = &cells[freeList()->next];

        unlink(cell);
        insertAfter(&cells[usedList()->prev], cell);
        return cell;
    }
    /* Returns `cell` to the end of the free list. */
    void release(HbmTextCell* cell) {
        unlink(cell);
        insertAfter(at(freeList()->prev), cell);
    }
    /* Moves every used cell back to the free list. */
    void freeAll() {
        HbmTextCell* cell = at(usedList()->prev);

        while (usedList() != cell) {
            HbmTextCell* done = cell;

            cell = at(cell->prev);
            release(done);
        }
    }

    /* +0x00 */ HbmTextCell* cells;
    /* +0x04 */ u16 count;
    /* +0x06 */ u8 pad_0x06[0x2];
};

/* The panel's first base (class table 0x80657678, homebutton/hbm_kb_event.cpp's .data): the list of the receivers it
 * broadcasts to (slot 0x18); its constructor initialises the list through slot 0x14.  The panel's constructor emits
 * the out-of-line copy of its inline destructor (0x80542FE0).  initReceivers is the first non-inline virtual and is
 * defined in homebutton/hbm_kb_event.cpp, which emits the table.  The library's textinput::CommandReceiver
 * (ACreTeam/cf-decomp @ ecef279ab1d5 tiTextInputBase.h: clearSender, onCommand, addSender).
 * size: 0x10 */
class HbmKbEventSource {
public:
    HbmKbEventSource() { initReceivers(); }

    /* slot +0x008 */ virtual ~HbmKbEventSource() {}
    /* slot +0x00C */ virtual void create(MEMAllocator* allocator) {}
    /* slot +0x010 */ virtual void init() {}
    /* slot +0x014 */ virtual void initReceivers();
    /* slot +0x018 */ virtual void broadcast(u32 id, u32* arg);
    /* slot +0x01C */ virtual void v_0x01C();

    /* +0x04 */ nw4r::ut::List receivers;
}; /* size: 0x10 */

/* The panel's line cells with their allocator (+0x19E4): the destructor frees the cell array.
 * size: 0x0C */
struct HbmTextCellStore {
    ~HbmTextCellStore() { MEMFreeToAllocator(allocator, list.cells); }

    /* +0x00 */ HbmTextCellList list;
    /* +0x08 */ MEMAllocator* allocator;
}; /* size: 0x0C */

/* The text panel as its constructor (0x80542D8C) and destructor (0x80543020) build and tear it down: the event source,
 * the text writer and the candidate strings as its bases (class table 0x8064EF04 with its secondary tables at +0x20
 * and +0xB8), then the members HbmPanelView reads.  The table holds this unit's C functions, so create (an override
 * of the event source's slot) is declared first: it stays the key function and the table is not emitted here.
 * size: 0x1A04 */
class HbmKbTextPanel : public HbmKbEventSource, public HbmPanelSubView, public HbmCandidateStrings {
public:
    HbmKbTextPanel(HbmPanelOwnerView* pOwner);

    /* slot +0x00C */ virtual void create(MEMAllocator* allocator);
    /* slot +0x008 */ virtual ~HbmKbTextPanel();
    /* The panel's own slots, appended after the candidate strings' part of its table. */
    /* slot +0x0D0 */ virtual void v_0x0D0();
    /* slot +0x0D4 */ virtual void v_0x0D4();
    /* slot +0x0D8 */ virtual void v_0x0D8();
    /* slot +0x0DC */ virtual void v_0x0DC();
    /* slot +0x0E0 */ virtual void v_0x0E0();
    /* slot +0x0E4 */ virtual void v_0x0E4();
    /* slot +0x0E8 */ virtual void v_0x0E8();
    /* slot +0x0EC */ virtual void v_0x0EC();
    /* slot +0x0F0 */ virtual void v_0x0F0();
    /* slot +0x0F4 */ virtual void v_0x0F4();
    /* slot +0x0F8 */ virtual void v_0x0F8();
    /* slot +0x0FC */ virtual void v_0x0FC();
    /* slot +0x100 */ virtual void v_0x100();
    /* slot +0x104 */ virtual void v_0x104();
    /* slot +0x108 */ virtual void v_0x108();
    /* slot +0x10C */ virtual void v_0x10C();
    /* slot +0x110 */ virtual void v_0x110();
    /* slot +0x114 */ virtual void v_0x114();
    /* slot +0x118 */ virtual void v_0x118();
    /* slot +0x11C */ virtual void v_0x11C();
    /* slot +0x120 */ virtual void v_0x120();
    /* slot +0x124 */ virtual void v_0x124();
    /* slot +0x128 */ virtual void v_0x128();
    /* slot +0x12C */ virtual void v_0x12C();
    /* slot +0x130 */ virtual void v_0x130();
    /* slot +0x134 */ virtual void v_0x134();
    /* slot +0x138 */ virtual void v_0x138();
    /* slot +0x13C */ virtual void v_0x13C();
    /* slot +0x140 */ virtual void v_0x140();
    /* slot +0x144 */ virtual void v_0x144();
    /* slot +0x148 */ virtual void v_0x148();
    /* slot +0x14C */ virtual void v_0x14C();
    /* slot +0x150 */ virtual void v_0x150();
    /* slot +0x154 */ virtual void v_0x154();
    /* slot +0x158 */ virtual void v_0x158();
    /* slot +0x15C */ virtual void v_0x15C();
    /* slot +0x160 */ virtual void v_0x160();
    /* slot +0x164 */ virtual void v_0x164();
    /* slot +0x168 */ virtual void v_0x168();
    /* slot +0x16C */ virtual void v_0x16C();
    /* slot +0x170 */ virtual void v_0x170();
    /* slot +0x174 */ virtual void v_0x174();
    /* slot +0x178 */ virtual void v_0x178();
    /* slot +0x17C */ virtual void v_0x17C();
    /* slot +0x180 */ virtual void v_0x180();
    /* slot +0x184 */ virtual void v_0x184();
    /* slot +0x188 */ virtual void v_0x188();
    /* slot +0x18C */ virtual void v_0x18C();
    /* slot +0x190 */ virtual void v_0x190();
    /* slot +0x194 */ virtual void v_0x194();
    /* slot +0x198 */ virtual void v_0x198();
    /* slot +0x19C */ virtual void v_0x19C();
    /* slot +0x1A0 */ virtual void v_0x1A0();
    /* slot +0x1A4 */ virtual void v_0x1A4();
    /* slot +0x1A8 */ virtual void v_0x1A8();

    /* +0x1880 */ u8 unused_0x1880[0x78];
    /* +0x18F8 */ nw4r::ut::Rect textRect;
    /* +0x1908 */ Mtx textMtx;
    /* +0x1938 */ s32 inputKind;
    /* +0x193C */ HbmPanelItemView* textField;
    /* +0x1940 */ HbmPanelItemView* candidateList;
    /* +0x1944 */ HbmPanelItemView* converter;
    /* +0x1948 */ u32 value_0x1948;                          /* cleared by the constructor */
    /* +0x194C */ s32 mode;
    /* +0x1950 */ u8 inputLatched;
    /* +0x1951 */ u8 wordWrap;
    /* +0x1952 */ u8 spaceAtEnd;
    /* +0x1953 */ u8 pad_0x1953;
    /* +0x1954 */ f32 caretX;
    /* +0x1958 */ f32 caretY;
    /* +0x195C */ f32 scrollTarget;
    /* +0x1960 */ f32 scrollY;
    /* +0x1964 */ HbmKbScrollerView scroller;
    /* +0x1974 */ f32 value_0x1974;                          /* the scroll record's state the constructor clears */
    /* +0x1978 */ u8 flag_0x1978;
    /* +0x1979 */ u8 flag_0x1979;
    /* +0x197A */ u8 pad_0x197A[0x2];
    /* +0x197C */ u32 value_0x197C;
    /* +0x1980 */ u32 unused_0x1980;
    /* +0x1984 */ f32 idleTime;
    /* +0x1988 */ s32 scrollRequest;
    /* +0x198C */ u32 drawPosition;
    /* +0x1990 */ u32 maxLength;
    /* +0x1994 */ u32 byteLimit;
    /* +0x1998 */ u32 maxLines;
    /* +0x199C */ GXColor caretColor;
    /* +0x19A0 */ f32 value_0x19A0;                          /* cleared by the constructor */
    /* +0x19A4 */ u8 textAlpha;
    /* +0x19A5 */ u8 pad_0x19A5[0x3];
    /* +0x19A8 */ nw4r::ut::Color textColor;
    /* +0x19AC */ u8 unused_0x19AC[0x10];
    /* +0x19BC */ MEMAllocator* allocator;
    /* +0x19C0 */ HbmPanelOwnerView* owner;
    /* +0x19C4 */ KPRQueue keyQueue;
    /* +0x19DC */ s32 keyboardMode;
    /* +0x19E0 */ u8 converting;
    /* +0x19E1 */ u8 convertingKana;
    /* +0x19E2 */ u8 pad_0x19E2[0x2];
    /* +0x19E4 */ HbmTextCellStore cells;
    /* +0x19F0 */ HbmTextCell* cursorCell;
    /* +0x19F4 */ HbmTextCell* lastVisibleCell;
    /* +0x19F8 */ u16 cursorOffset;
    /* +0x19FA */ u8 wrapLines;
    /* +0x19FB */ u8 pad_0x19FB;
    /* +0x19FC */ u32 minVisibleLines;
    /* +0x1A00 */ u32 value_0x1A00;                          /* cleared by the constructor */
}; /* size: 0x1A04 */

/* The keyboard widget: the text panel with the pane manager as its second base (+0x1A04), the pane listener and
 * the built-in font (class table 0x8064ECC0 with its secondary tables at +0x20, +0xB8 and +0x1AC).  The destructor
 * (0x8054CF38, defined in homebutton/hbm_text_panel.cpp) is declared first, so it is the key function and that unit
 * emits the table; the slots 0x224..0x240 are not declared yet.
 * size: 0x1AF4 */
class HbmKbTextWidget : public HbmKbTextPanel, public HbmPaneManager {
public:
    HbmKbTextWidget(HbmPanelOwnerView* owner, nw4r::lyt::ResourceAccessor* resAccessor, const char* layoutName,
                    HbmSoundPlayer* sound, const char* boxName, const char* font)
        : HbmKbTextPanel(owner), HbmPaneManager(resAccessor, layoutName, sound), textBoxName(boxName), fontName(font),
          scrollUpShown(0), scrollDownShown(0), separatorShown(0), paneListener(NULL) {}

    /* slot +0x008 */ virtual ~HbmKbTextWidget();
    /* slot +0x220 */ virtual void v_0x220();

    /* +0x1AAC */ const char* textBoxName;
    /* +0x1AB0 */ const char* fontName;
    /* +0x1AB4 */ u8 scrollUpShown;
    /* +0x1AB5 */ u8 scrollDownShown;
    /* +0x1AB6 */ u8 separatorShown;
    /* +0x1AB7 */ u8 pad_0x1AB7;
    /* +0x1AB8 */ HbmTextPaneListener* paneListener;
    /* +0x1ABC */ nw4r::ut::ResFont font;
    /* +0x1AD8 */ s32 repeatBit0001;
    /* +0x1ADC */ s32 repeatBit4000;
    /* +0x1AE0 */ s32 repeatBit0002;
    /* +0x1AE4 */ s32 repeatBit8000;
    /* +0x1AE8 */ s32 repeatBit1000;
    /* +0x1AEC */ u8 unused_0x1AEC[0x4];
    /* +0x1AF0 */ u32 pressedButtons;
}; /* size: 0x1AF4 */
#endif

#endif
