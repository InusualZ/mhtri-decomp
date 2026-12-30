/* The cockpit HUD band `hud/cockpit.cpp` (`.text` 0x802D9EA4..0x802E0740): the entries other units call
 * (docs/plan.md 6.5 rule 2).
 */
#ifndef MHTRI_HUD_COCKPIT_H
#define MHTRI_HUD_COCKPIT_H

#include "types.h"

/* A float point passed by value to the textured-rectangle helper `draw_digit_rect`.  size: 0xC */
struct HudPos3 {
    /* +0x00 */ f32 x;
    /* +0x04 */ f32 y;
    /* +0x08 */ f32 z;
    /* x and z by reference, y by value: retail loads z at its store (`cockpit_npc_digit_draw`) and keeps x and y in
     * registers there and in `draw_frame_rect_z`. */
    HudPos3(const f32& px, f32 py, const f32& pz) : x(px), y(py), z(pz) {}
};
/* A float extent passed by value to the textured-rectangle helper `draw_digit_rect`.  size: 0x8 */
struct HudSize2 {
    /* +0x00 */ f32 w;
    /* +0x04 */ f32 h;
    HudSize2(f32 pw, f32 ph) : w(pw), h(ph) {}
};

extern "C" {

/* 0x802D9FB4 - draws digit `digit` of the number sheet as a textured rectangle at `pos`, `size` big. */
void draw_digit_rect(HudPos3 pos, HudSize2 size, u8 digit, u32 color);

/* 0x802DFC6C - hides the quest notice (the note band's pane code calls it). */
void cockpit_notice_quest_clear(void);

}

/* Declarations moved here from `unsplit/lobby.h, menu.h` (docs/plan.md 6.5 rule 2: the owner declares). */
#ifdef __cplusplus
extern "C" {
#endif

s8* str_tbl_33_get(u8 id);

/* 0x802DF6E4 - draws the money panel at layout `id` (the save's zenny, `%d` plus the currency sign).  GUESS
 * name; the spelling is the one `unsplit/lobby.h` and `lobby/lb_menu_page.cpp` already carry (one C signature). */
s32 menu_money_draw(s32 id);
/* 0x802D9EA4 - the cockpit's per-frame reaction hook the result screen runs while a page is open. */
void ai_npc_reaction_forward(void);

void draw_lsp_parts(void);                 /* 0x802DFEBC */

/* 0x802DFB70 - shows the new-mail notice: the cockpit icon and sound 0x27 (GUESS name). */
void cockpitShowNewMail(void);

/* 0x802E0468 - stores player slot `slot`'s transfer-mode icon (0 none, 1..3) in the cockpit state's per-slot byte
 * +0x7C.  NAME (a GUESS): its one caller is the network control's `updateTransferMode`, which sets it for the four
 * slots from the friend list and the layer's transfer state. */
void setCockpitTransferMode(u8 slot, s8 mode);

/* 0x802DE224 - holds the AI NPC page for this frame (its +0x25 byte).  GUESS name. */
void ainpc_page_hold_set(void);
/* 0x802DE360 / 0x802DE3F0 - draw the page's button marks at layout `panel` (moved by `offset` when given) unless the
 * page is hidden.  GUESS names. */
void ainpc_page_mark_a_draw(u16 panel, const struct _mh_ivec2_* offset);
void ainpc_page_mark_b_draw(u16 panel, const struct _mh_ivec2_* offset);

#ifdef __cplusplus
}

/* 0x802DAF48 - the page arrows over the id table `table` for page `page` of `count`, lit by the page-step `flags`
 * (`PutPageArrow__FPUsssUsPC10_mh_ivec2_Uc`, C++ scope - rule 9). */
struct _mh_ivec2_;
/* 0x802DE480 - whether the pointer (the Wii remote cursor) is in use (`chk_pointer__Fv`). */
s32 chk_pointer(void);
void PutPageArrow(u16* table, s16 page, s16 count, u16 flags, const struct _mh_ivec2_* pos, u8 mode);
#endif

#ifdef __cplusplus
extern "C" {
#endif
s16 item_get_with_msg(struct _PLW* plw, u16 item, u16 ticket, u8 flags, s16 count);
/* 0x802DFB64 - raises the quest notice (the chat log's quiet arm). */
void cockpit_notice_quest_show(void);
/* 0x802D9F58 - the text colour of a player. */
u32 player_color_get(u8 player);

/* 0x802D9EA8 - the cockpit's blink phase. */
f32 cockpit_blink_get(void);

/* The notice pool (0x802DA1A8..0x802DA4F8). */
struct HudNotice;
struct _mh_ivec2_;
void hud_notice_set_flag_ptr(struct HudNotice* notice, u8* flag);     /* 0x802DA1A8 */
void ai_slots_clear(void);                                            /* 0x802DA1B0 */
u32 hud_notice_exists_ck(u8 kind, u8 id);                             /* 0x802DA20C */
void ainpc_entry_kill_kind(s32 kind);                                 /* 0x802DA2D4 */
void ainpc_entry_update_all(void);                                    /* 0x802DA344 */
void ainpc_entry_draw_all(void);                                      /* 0x802DA3CC, registered by address */
struct HudNotice* hud_notice_spawn(s32 kind, s32 id, s16 x, s16 y, s32 visible, s32 animating, s32 frame); /* 0x802DA454 */

/* 0x802DB140 - the page counter over the id table `ids`. */
void put_page_count(u16* ids, u32 page, u32 count, u16 flags, const struct _mh_ivec2_* pos);
void ainpc_page_state_init(void);                                     /* 0x802DB26C */
void ainpc_page_hold_clear(void);                                     /* 0x802DE238 */
/* 0x802DE578 - takes the player's item ticket, or -1 while another holds it. */
s16 cockpit_ticket_acquire(struct _PLW* plw, u16* ticket);
void put_button_guide(s32 kind, const struct _mh_ivec2_* pos);        /* 0x802DF7CC */
s8* str_tbl_34_get(u8 id);                                            /* 0x802DFB18 */
/* 0x802E00A4 - draws the player's lock-on element and returns its y offset. */
s16 draw_lsp_element(struct _PLW* plw, u8 icon, u8 arrow, u16 rank);
#ifdef __cplusplus
}
#endif

#endif /* MHTRI_HUD_COCKPIT_H */
