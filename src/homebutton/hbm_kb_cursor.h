/*
 * homebutton/hbm_kb_cursor.h - declarations of the symbols owned by `homebutton/hbm_kb_cursor.cpp` that other units call or read.
 */
#ifndef HOMEBUTTON_HBM_KB_CURSOR_H
#define HOMEBUTTON_HBM_KB_CURSOR_H

#include "types.h"

#ifdef __cplusplus
#include "homebutton/hbm_kb_text_widget.h"
#include "gx.h"
#include "nw4r/math.h"
#include "nw4r/ut_Rect.h"

class HkbKbWrapped;
class HbmCursorPopupView;
class HbmKbCursorArrows;
namespace nw4r {
namespace lyt {
class Pane;
}
}  // namespace nw4r

/* The memo keyboard (class table 0x80657F10, whose other slot bodies are homebutton/hbm_kb_cursor.cpp's C functions): the
 * keyboard text widget with the memo's panes, its scroll state, its pane geometry and its text buffer; the text part
 * factory of homebutton/hbm_kb_event.cpp builds it through this inline constructor.  Its destructor is
 * homebutton/hbm_kb_cursor.cpp's (0x80566440), its key function, so that unit emits the class table.  GUESS name.
 * size: 0x1BEC */
class HbmKbMemoCursor : public HbmKbTextWidget {
public:
    HbmKbMemoCursor(HbmPanelOwnerView* owner, nw4r::lyt::ResourceAccessor* resAccessor, const char* layoutName,
                    HbmSoundPlayer* sound, const char* boxName, const char* font)
        : HbmKbTextWidget(owner, resAccessor, layoutName, sound, boxName, font), memoPane(NULL), memoRootPane(NULL),
          textBoxPane(NULL), textBoxButtonPane(NULL), position(0.0f), touchPosition(0.0f), touchLineTop(0.0f), rows(0),
          buttonWidth(0.0f), buttonHeight(0.0f), textBoxWidth(0.0f), textBoxHeight(0.0f), value_0x1BBC(0.0f),
          flag_0x1BC0(0), flag_0x1BC1(0), value_0x1BC4(0), popup(NULL), texObj(NULL), textBuffer(NULL),
          touchLetter(0), dirty(0), leftPressed(0), rightPressed(0), shifted(0), arrows(NULL), leftHeld(0),
          rightHeld(0), mode(1) {}

    /* slot +0x008 */ virtual ~HbmKbMemoCursor();

    /* +0x1AF4 */ nw4r::lyt::Pane* memoPane;
    /* +0x1AF8 */ nw4r::lyt::Pane* memoRootPane;
    /* +0x1AFC */ nw4r::lyt::Pane* textBoxPane;
    /* +0x1B00 */ nw4r::lyt::Pane* textBoxButtonPane;
    /* +0x1B04 */ f32 position;
    /* +0x1B08 */ f32 touchPosition;
    /* +0x1B0C */ f32 touchLineTop;
    /* +0x1B10 */ s32 rows;
    /* +0x1B14 */ nw4r::ut::Rect buttonRect;
    /* +0x1B24 */ nw4r::math::_VEC3 buttonTranslate;
    /* +0x1B30 */ f32 buttonWidth;
    /* +0x1B34 */ f32 buttonHeight;
    /* +0x1B38 */ nw4r::math::_VEC3 textBoxTranslate;
    /* +0x1B44 */ f32 textBoxWidth;
    /* +0x1B48 */ f32 textBoxHeight;
    /* +0x1B4C */ nw4r::math::_MTX34 buttonMtx;
    /* +0x1B7C */ nw4r::math::_MTX34 textBoxMtx;
    /* +0x1BAC */ HbmKbScrollerView scroller;
    /* +0x1BBC */ f32 value_0x1BBC;
    /* +0x1BC0 */ u8 flag_0x1BC0;
    /* +0x1BC1 */ u8 flag_0x1BC1;
    /* +0x1BC2 */ u8 pad_0x1BC2[2];
    /* +0x1BC4 */ u32 value_0x1BC4;
    /* +0x1BC8 */ u8 unused_0x1BC8[4];
    /* +0x1BCC */ HbmCursorPopupView* popup;
    /* +0x1BD0 */ GXTexObj* texObj;
    /* +0x1BD4 */ HbmKbTextBuffer* textBuffer;
    /* +0x1BD8 */ u8 touchLetter;
    /* +0x1BD9 */ u8 dirty;
    /* +0x1BDA */ u8 leftPressed;
    /* +0x1BDB */ u8 rightPressed;
    /* +0x1BDC */ u8 shifted;
    /* +0x1BDD */ u8 pad_0x1BDD[3];
    /* +0x1BE0 */ HbmKbCursorArrows* arrows;
    /* +0x1BE4 */ u8 leftHeld;
    /* +0x1BE5 */ u8 rightHeld;
    /* +0x1BE6 */ u8 pad_0x1BE6[2];
    /* +0x1BE8 */ s32 mode;
}; /* size: 0x1BEC */

extern "C" {
/* Puts the cursor part of a wrapped keyboard in `mode` (hiding or showing its panes). */
void hbmKbCursorSetMode(HkbKbWrapped* wrapped, s32 mode);
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

extern char lbl_80657E14[];

extern char lbl_80794728[8];

extern char lbl_80794738[8];

extern f32 lbl_8079D750;

extern f32 lbl_8079D754;

extern f32 lbl_8079D774;

extern f32 lbl_8079D784;

/* The unit's .sdata2 pool entries the scroll handlers read (declared, never defined: playbook 29). */
extern f32 hbmKbCursorScrollFrames;    /* 0x8079D760: 15.0, the scroll animation length */

extern f32 hbmKbCursorScrollRows;      /* 0x8079D764: 3.0, the rows one arrow press scrolls */

extern f32 hbmKbCursorTwoRows;         /* 0x8079D770: 2.0 */

#ifdef __cplusplus
}
#endif

#endif
