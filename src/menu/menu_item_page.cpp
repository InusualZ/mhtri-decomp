/*
 * menu/menu_item_page.cpp - the menu's item page draw layer: the page's scroll/fill/update trio, its per-frame draw and
 *   the per-page column/detail pairs `item_page_draw`'s `switch (page_index)` selects (`item_page_draw_column0`/
 *   `item_page_draw_detail0` .. 3), over the `MenuSlot` record (`menu/menu_item.h`).
 * RANGE. .text 0x80349DD8-0x8034C0C4 (22 functions); extab, extabindex, .data 0x805E91E8-0x805E91F8 (the page colour
 *   words `item_page_colour_table`), .sdata 0x807932F0-0x80793308 (the `"%d"`, `"%s"`, `"%6.1f"`, `"%d%"` literals and
 *   the line gap `item_page_line_gap`, pooled in the source's function order, hence the address order of the bodies).
 * FLAGS. `cflags_menu` (configure.py).
 * NAMES. Module `menu`: the unit's data sits just below the `menu_note.cpp` `__FILE__` string (0x805E91F8, the next
 *   TU's) and its calls are the menu UI helpers.  No `__FILE__` string covers the range and the dump answers `zz_`, so the
 *   file name and all 22 symbol names are GUESSes from the bodies, in the `menu_*` family's scheme; so is what each page
 *   shows (0 the item's detail panel, 1 the row's damage/quality block, 2 the item card, 3 the option/season card).
 * RESIDUALS. none: every row is byte-identical and every section size equal.  `item_page_draw` keeps a scoped
 *   `#pragma optimization_level 4` (the `case 1` arm's inner switch is retail's `subi`+`cmplwi` range test only at
 *   level 4; file-wide level 4 costs `item_page_draw_detail0` 0.96 B).
 * SHAPES. `item_page_draw_rows`/`item_page_draw_blank_rows` index the row-id table (`row_tbl[first + i]` / `row_tbl[i]`)
 *   and step `entries` in the `for` header after `i` (ideas 111 and 110): the table pointer is then a strength-reduced
 *   induction variable, so its `extsb`/`slwi`/`add r31` (or `mr r31,r3`) is emitted after the counter's `li r30,0`
 *   and its `addi r31,r31,2` before `addi r30,r30,1`; a pointer the source steps itself puts both the other way.
 *  - A `u8` value passed to a `u16` parameter costs a `clrlwi` retail does not have: the detail draws keep the
 *   frame index in a `u16` local. The `MenuRowData` record declares `kind` `s32`: retail's `switch (data->kind)` is a signed binary search; `u32`
 *   gives an unsigned linear chain.
 *  - `item_page_item_price`, `userdata_item_count_total`, `item_count_find` and `pl_item_page2_ck` are `u32` in this unit's
 *    view (retail masks none of those results), `item_slots_count_sum` comes from its owner's leaf header (an `s32`
 *    count, so the `u16` capacity is masked straight into r5), and the price is two statements (`base = Pl_item_timer_get(worker, id);
 *    base += item_slots_count_sum(...);`) so the worker call comes first.
 */

#include "types.h"
#include "menu/menu_item.h"
#include "menu/menu_item_page.h"
#include "quest/quest_item_slot.h"   /* quest_record_a/b_count_get_wide (rule 2) */
#include "quest/quest_types.h"       /* Q_UserData */
#include "userdata_util.h" /* owner of the symbols the folded leaf header declared */
#include "lobby/spr_data_copy.h"
#include "userdata_item/item_slots_count_sum.h"

/* This unit's own view of the 0x24-byte sprite-data record `sprite_frame_apply` fills in and the `draw_*`
 * family takes by reference (`_SPR_DATA_` in the map's manglings): `hud/layout.h` owns the full
 * definition and `unsplit/lobby.h` keeps the tag incomplete, and including the owner's header
 * here collides with the lobby band's `_mh_ivec2_`/`get_lsp_data` views.  The record starts with the
 * anchor the draws read (`&spr.pos` IS the `_SPR_DATA_`'s address) and the row colour is at +0x1C. */
typedef struct SprWork {
    /* +0x00 */ _mh_ivec2_ pos;      /* the record's own anchor, added to the caller's position */
    /* +0x04 */ s16 ofs_x;
    /* +0x06 */ s16 ofs_y;
    /* +0x08 */ s16 width;            /* the vertex rectangle `item_page_draw_wrapped_text` shifts by */
    /* +0x0A */ s16 height;
    /* +0x0C */ u8 unused_0x0C[0x14 - 0x0C];
    /* +0x14 */ s16 uv0_u;            /* the texture rectangle's corners (`_SPR_DATA_::uv0`/`uv1`) */
    /* +0x16 */ s16 uv0_v;
    /* +0x18 */ s16 uv1_u;
    /* +0x1A */ s16 uv1_v;
    /* +0x1C */ u32 colour_0x1C;
    /* +0x20 */ u8 unused_0x20[0x24 - 0x20];
} SprWork; /* size: 0x24 */

/* The four page colour words `item_page_draw_page_widget` tints the widget's rows with.  This TU's own `.data`
 * (0x805E91E8-0x805E91F8, 16 B, claimed in `splits.txt`); `grep -rl item_page_colour_table` over the split
 * objects finds this unit's function as the only referencer. */
u32 item_page_colour_table[4] = {0x704A34E6, 0x787D28E6, 0x467873E6, 0x3C7291E6};

/* 0x80349DD8: re-runs the row build for a scroll record the caller just scrolled, if it moved. */
extern "C" void item_page_scroll_rows(MenuScroll* scroll, MenuEntry* rows, u16 buttons)
{
    menu_scroll_step(scroll, buttons, 6);
    if (scroll->move_flags != 0) {
        menu_monster_list_build(scroll, rows);
    }
}

/* 0x80349E30: fills the visible item rows (the entry array's first `row_limit` cells) with the string
 * table row each inventory slot names, marking the cursor's row. */
extern "C" void item_page_fill_rows(MenuSlot* slot)
{
    MenuEntry* row = slot->entries_b;
    s32 first;
    u8 kind = slot->field_0x2F5;
    s32 i;

    first = slot->kind_row_base[kind * 2] + slot->scroll.rows_per_page * slot->scroll.col;

    for (i = 0; i < slot->scroll.row_limit; i++) {
        row->selected = (i == slot->scroll.row);
        row->field_0x06 = (s16)first;
        row->field_0x0C = 0;
        if (item_page_option_item_id(kind, (u8)first) > 0) {
            row->field_0x02 = 1;
            switch (kind) {
            case 0:
                row->field_0x08 = (u32)get_str_tbl(0x45)[first];
                break;
            case 1:
                row->field_0x08 = (u32)get_str_tbl(0x46)[first];
                break;
            case 2:
                row->field_0x08 = (u32)get_str_tbl(0x47)[first];
                break;
            case 3:
                row->field_0x08 = (u32)get_str_tbl(0x48)[first];
                break;
            default:
                row->field_0x02 = 0;
                row->field_0x08 = ItemName(0);
                break;
            }
        } else {
            row->field_0x02 = 0;
            row->field_0x08 = ((u32*)get_str_tbl(0x44))[1];
        }
        row++;
        first++;
    }
}

/* 0x80349F8C: the per-frame row build - scroll the record with the frame's button word, then refill
 * the rows when it moved, unless the slot is in the closed phase (0xA). */
extern "C" void item_page_update_rows(MenuSlot* slot, u16 buttons)
{
    MenuScroll* scroll = &slot->scroll;

    if (slot->field_0x002 != 0xA) {
        menu_scroll_step(scroll, buttons, 6);
        if (scroll->move_flags != 0) {
            item_page_fill_rows(slot);
        }
    }
}

/* 0x80349FF0: one frame of the item page - the page's own sprite rows, the per-page detail draw, the
 * four arrow sprites with the selected one, and the page widget's number. */
#pragma optimization_level 4
extern "C" void item_page_draw(MenuSlot* slot)
{
    SprWork back;
    SprWork panel;
    SprWork page;
    SprWork nums;
    _mh_ivec2_ posFrame;
    _mh_ivec2_ posBack;
    _mh_ivec2_ posPanel;
    _mh_ivec2_ posPage;
    _mh_ivec2_ posNums;
    s32 draw = 1;
    s32 arrow = 0;
    u8 page_ofs = slot->page_index;

    set_blendmode(4, 5, 1);
    switch (slot->field_0x001) {
    case 0:
        if (slot->field_0x00F == 1 && chk_pointer() != 0) {
            draw = 0;
        }
        if (chk_pointer() != 0) {
            page_ofs = 0xFF;
        }
        break;
    case 1:
        switch ((s8)slot->page_index) {
        case 1:
        case 2:
            arrow = 1;
            break;
        case 3:
            if (slot->field_0x002 == 0xA) {
                item_page_draw_column3(slot);
                draw = 0;
            } else {
                arrow = 1;
            }
            break;
        }
        break;
    }
    if (draw == 0) {
        return;
    }
    sprite_frame_apply((_SPR_DATA_*)&back, 0x3FA, slot->field_0x23A, &posBack);
    sprite_frame_apply((_SPR_DATA_*)&panel, 0x406, slot->field_0x23A, &posPanel);
    draw_sprite_anim_ary((const u16*)get_menu_lsp_tbl(0x46), slot->field_0x23A, &posBack);
    if (slot->field_0x001 == 1) {
        switch ((s8)slot->page_index) {
        case 0:
            item_page_draw_detail0(slot);
            break;
        case 1:
            item_page_draw_detail1(slot);
            break;
        case 2:
            item_page_draw_detail2(slot);
            break;
        }
    }
    draw_sprite_anim_ary((const u16*)get_menu_lsp_tbl(0x47), slot->field_0x23A, &posBack);
    draw_sprite_anim_idx(0x400, slot->field_0x23A, &posBack);
    item_page_draw_page_arrow((u16*)get_menu_lsp_tbl(0x4B), slot->field_0x23A, page_ofs - 3 == 0, &posPanel);
    draw_sprite_anim_idx(0x3FF, slot->field_0x23A, &posBack);
    item_page_draw_page_arrow((u16*)get_menu_lsp_tbl(0x4A), slot->field_0x23A, page_ofs - 2 == 0, &posPanel);
    draw_sprite_anim_idx(0x3FE, slot->field_0x23A, &posBack);
    item_page_draw_page_arrow((u16*)get_menu_lsp_tbl(0x49), slot->field_0x23A, page_ofs - 1 == 0, &posPanel);
    draw_sprite_anim_idx(0x3FD, slot->field_0x23A, &posBack);
    item_page_draw_page_arrow((u16*)get_menu_lsp_tbl(0x48), slot->field_0x23A, page_ofs == 0, &posPanel);
    if (slot->field_0x23A > 0x1E) {
        sprite_frame_apply((_SPR_DATA_*)&page, 0x41F, slot->field_0x23A, &posPage);
        draw_sprite_anim_ary((const u16*)get_menu_lsp_tbl(0x4C), slot->field_0x23A, &posPage);
        sprite_frame_apply((_SPR_DATA_*)&nums, 0x438, slot->field_0x23A, &posNums);
        item_page_draw_page_widget(slot->page_index, &posNums);
        if (arrow != 0) {
            PutPageArrow((u16*)get_menu_lsp_tbl(0x4F), (s16)slot->scroll.col, (s16)slot->scroll.col_count,
                         slot->scroll.move_flags, &posNums, 1);
        }
    }
    if (slot->field_0x23A > 0x24) {
        switch ((s8)slot->page_index) {
        case 0:
            item_page_draw_column0(slot);
            break;
        case 1:
            item_page_draw_column1(slot);
            break;
        case 2:
            item_page_draw_column2(slot);
            break;
        case 3:
            item_page_draw_column3(slot);
            break;
        }
    }
    get_lsp_data(0x3F1, &posFrame);
    draw_sprite_anim_ary((const u16*)get_menu_lsp_tbl(0x45), slot->field_0x23A, &posFrame);
}

#pragma optimization_level reset

/* 0x8034A398: draws one of the four page arrows - a plain row when `flag` is clear, else the frame
 * row shifted by the page's own animation phase plus the arrow glyph, tinted. */
extern "C" void item_page_draw_page_arrow(u16* table, u16 id, s32 flag, _mh_ivec2_* pos)
{
    SprWork spr;

    if (flag == 0) {
        draw_sprite_anim_ary(table, id, pos);
        return;
    }
    id -= 30;
    draw_sprite_anim_idx(table[0], id, pos);
    sprite_frame_apply((_SPR_DATA_*)&spr, table[1], id, NULL);
    u32 tint = color_lerp(spr.colour_0x1C, 0xFFD246FF, cockpit_blink_get()) & 0xFFFFFF00;
    spr.colour_0x1C = tint | (spr.colour_0x1C & 0xFF);
    draw_sprite(*(_SPR_DATA_*)&spr, pos);
}

/* 0x8034A448: the page widget's row - one sprite per row of the page's own table, tinted with the
 * per-page colour word, then the widget's frame and this page's own id. */
extern "C" void item_page_draw_page_widget(s8 page, _mh_ivec2_* pos)
{
    SprWork spr;
    u16* row = (u16*)get_menu_lsp_tbl(0x4D);

    while (*row != 0xFFFF) {
        spr_data_copy((_SPR_DATA_*)&spr, (const _SPR_DATA_*)get_lsp_data(*row, NULL));
        spr.colour_0x1C = item_page_colour_table[page];
        draw_sprite(*(_SPR_DATA_*)&spr, pos);
        row++;
    }
    draw_sprite_idx(0x446, pos);
    draw_sprite_idx(((u16*)get_menu_lsp_tbl(0x4E))[page], pos);
}

/* 0x8034A4FC: draws one column of rows - each row's sprite, the selected row's highlight and its text,
 * walking the entry array, the sprite table and the row ids together. */
extern "C" void item_page_draw_rows(MenuEntry* entries, u8 sel, u8 count, u8 id, u8 id2, s8 first, u8 blend)
{
    SprWork row;
    SprWork text;
    _mh_ivec2_ ofs;
    u16* row_tbl;
    s32 i;

    sprite_frame_apply((_SPR_DATA_*)&row, 0x438, id, &ofs);
    row_tbl = (u16*)get_menu_lsp_tbl(0x52);
    for (i = 0; i < count; i++, entries++) {
        sprite_frame_apply((_SPR_DATA_*)&row, row_tbl[first + i], id, NULL);
        row.pos.x += ofs.x;
        row.pos.y += ofs.y;
        draw_sprite_anim_ary((const u16*)get_menu_lsp_tbl(0x50), id, &row.pos);
        if (i == sel && chk_pointer() == 0) {
            draw_sprite_anim_ary((const u16*)get_menu_lsp_tbl(0x53), id2, &row.pos);
        }
        sprite_frame_apply((_SPR_DATA_*)&text, 0x435, id, NULL);
        if (blend == i) {
            text.colour_0x1C = 0xB45511FF;
        }
        if (entries->selected != 0) {
            text.colour_0x1C = 0xBE5F1BFF;
        }
        draw_font(*(_SPR_DATA_*)&text, (s8*)entries->field_0x08, 0, &row.pos);
    }
}

/* 0x8034A65C: the blank-row variant of the column draw above - rows whose entry is empty are skipped
 * (except the first, which prints the table's own text) and the sprite walk stays on the table. */
extern "C" void item_page_draw_blank_rows(MenuEntry* entries, u8 sel, u8 count, u8 id, u8 id2)
{
    SprWork row;
    SprWork text;
    _mh_ivec2_ ofs;
    u16* row_tbl;
    s32 i;

    sprite_frame_apply((_SPR_DATA_*)&row, 0x438, id, &ofs);
    row_tbl = (u16*)get_menu_lsp_tbl(0x52);
    for (i = 0; i < count; i++, entries++) {
        if (i == 0 || entries->field_0x02 != 0) {
            sprite_frame_apply((_SPR_DATA_*)&row, row_tbl[i], id, NULL);
            row.pos.x += ofs.x;
            row.pos.y += ofs.y;
            draw_sprite_anim_ary((const u16*)get_menu_lsp_tbl(0x50), id, &row.pos);
            if (i == sel && chk_pointer() == 0) {
                draw_sprite_anim_ary((const u16*)get_menu_lsp_tbl(0x53), id2, &row.pos);
            }
            if (i == 0 && entries->field_0x02 == 0) {
                u8** text_tbl = get_str_tbl(0x44);
                sprite_frame_apply((_SPR_DATA_*)&text, 0x435, id, NULL);
                if (entries->selected != 0) {
                    text.colour_0x1C = 0xBE5F1BFF;
                }
                draw_font(*(_SPR_DATA_*)&text, (s8*)*text_tbl, 0, &row.pos);
            } else {
                sprite_frame_apply((_SPR_DATA_*)&text, 0x435, id, NULL);
                if (entries->selected != 0) {
                    text.colour_0x1C = 0xBE5F1BFF;
                }
                draw_font(*(_SPR_DATA_*)&text, (s8*)entries->field_0x08, 0, &row.pos);
            }
        }
    }
}

/* 0x8034A814: the shown item's price - the player's own start-of-quest money for the two special
 * modes, else the item's shop value plus its two modifiers. */
extern "C" u32 item_page_item_price(MenuSlot* slot, u16 id)
{
    _PLW* worker = slot->worker;
    s32 base;

    if (GameMode_ck() == 2) {
        return userdata_item_count_total(id, (void*)lobby_world_block);
    }
    base = Pl_item_timer_get(worker, id);
    base += item_slots_count_sum(id, (void*)&lobby_world_block->field_0x0180, userdata_box_capacity((void*)lobby_world_block));
    if (pl_item_page2_ck(worker) == 1) {
        return base + item_count_find(id, userdata_pouch_get((void*)lobby_world_block, 0), userdata_pouch_size(0));
    }
    return base + item_count_find(id, userdata_pouch_get((void*)lobby_world_block, 1), userdata_pouch_size(1));
}

/* 0x8034A914: the page-0 detail panel - the panel frame, then the row record's own fields rendered
 * as the name/quality/price block the item kind selects. */
extern "C" void item_page_draw_detail0(MenuSlot* slot)
{
    SprWork spr;
    u16 id;
    MenuRowData* data;
    _mh_ivec2_ pos;
    s8 text[0x10];

    if (slot->field_0x002 != 0 || slot->field_0x23B != 0) {
        id = slot->field_0x23B;
        sprite_frame_apply((_SPR_DATA_*)&spr, 0x4D9, id, &pos);
        draw_sprite_anim_ary((const u16*)get_menu_lsp_tbl(0x57), id, &pos);
        draw_sprite_anim_ary((const u16*)get_menu_lsp_tbl(0x58), id, &pos);
        data = &((MenuRowData*)userdata_item_rows_get())[slot->scroll.row];
        switch (data->kind) {
        case 1:
        case 2:
            draw_font_anim_idx(0x4EA, id, (s8*)ItemName(data->item_id), 4, &pos);
            draw_font_anim_idx(0x4FC, id, (s8*)GetEquipName((u8)data->equip_kind, data->equip_id), 0, &pos);
            sprintf(text, "%d", data->field_0x0A);
            draw_font_anim_idx(0x4F7, id, text, 2, &pos);
            sprintf(text, "%d", item_page_item_price(slot, data->item_id));
            draw_font_anim_idx(0x4F8, id, text, 2, &pos);
            sprite_frame_apply((_SPR_DATA_*)&spr, 0x4F0, id, NULL);
            font_set_size(spr.width, spr.height);
            flfntSetColor(spr.colour_0x1C);
            font_print_ex(pos.x + spr.pos.x, pos.y + spr.pos.y, -1, (s8*)"%s", ItemExp(data->item_id));
            break;
        case 3:
            draw_font_anim_idx(0x4EA, id, (s8*)ItemName(data->equip_id), 4, &pos);
            draw_font_anim_idx(0x4FC, id, (s8*)ItemName(data->equip_kind), 0, &pos);
            sprintf(text, "%d", data->item_id);
            draw_font_anim_idx(0x4F7, id, text, 2, &pos);
            sprintf(text, "%d", item_page_item_price(slot, data->equip_id));
            draw_font_anim_idx(0x4F8, id, text, 2, &pos);
            sprite_frame_apply((_SPR_DATA_*)&spr, 0x4F0, id, NULL);
            font_set_size(spr.width, spr.height);
            flfntSetColor(spr.colour_0x1C);
            font_print_ex(pos.x + spr.pos.x, pos.y + spr.pos.y, -1, (s8*)"%s", ItemExp(data->equip_id));
            break;
        case 4:
            draw_font_anim_idx(0x4EA, id, (s8*)ItemName(data->equip_id), 4, &pos);
            draw_font_anim_idx(0x4FC, id, (s8*)((u8**)get_str_tbl(0x44))[5], 0, &pos);
            sprintf(text, "%d", data->item_id);
            draw_font_anim_idx(0x4F7, id, text, 2, &pos);
            sprintf(text, "%d", item_page_item_price(slot, data->equip_id));
            draw_font_anim_idx(0x4F8, id, text, 2, &pos);
            sprite_frame_apply((_SPR_DATA_*)&spr, 0x4F0, id, NULL);
            font_set_size(spr.width, spr.height);
            flfntSetColor(spr.colour_0x1C);
            font_print_ex(pos.x + spr.pos.x, pos.y + spr.pos.y, -1, (s8*)"%s", ItemExp(data->equip_id));
            break;
        case 5:
            draw_font_anim_idx(0x4EA, id, (s8*)((u8**)get_str_tbl(0x44))[3], 4, &pos);
            draw_font_anim_idx(0x4FC, id, (s8*)((u8**)get_str_tbl(0x44))[5], 0, &pos);
            sprintf(text, "%d", data->item_id);
            draw_font_anim_idx(0x4F7, id, text, 2, &pos);
            sprintf(text, "%d", lobby_world_block->field_0x3F04);
            draw_font_anim_idx(0x4F8, id, text, 2, &pos);
            draw_font_anim_idx(0x4F0, id, (s8*)((u8**)get_str_tbl(0x44))[7], 0, &pos);
            break;
        case 6:
            draw_font_anim_idx(0x4EA, id, (s8*)ItemName(data->field_0x0A), 4, &pos);
            draw_font_anim_idx(0x4FC, id, (s8*)((u8**)get_str_tbl(0x44))[6], 0, &pos);
            sprintf(text, "%d", data->field_0x0C);
            draw_font_anim_idx(0x4F7, id, text, 2, &pos);
            sprintf(text, "%d", item_page_item_price(slot, data->field_0x0A));
            draw_font_anim_idx(0x4F8, id, text, 2, &pos);
            sprite_frame_apply((_SPR_DATA_*)&spr, 0x4F0, id, NULL);
            font_set_size(spr.width, spr.height);
            flfntSetColor(spr.colour_0x1C);
            font_print_ex(pos.x + spr.pos.x, pos.y + spr.pos.y, -1, (s8*)"%s", ItemExp(data->field_0x0A));
            break;
        case 7:
        case 8:
        case 9:
            break;
        default:
            draw_font_anim_idx(0x4EA, id, (s8*)((u8**)get_str_tbl(0x44))[1], 4, &pos);
            draw_font_anim_idx(0x4FC, id, (s8*)((u8**)get_str_tbl(0x44))[1], 0, &pos);
            break;
        }
        font_flush();
    }
}

/* 0x8034AF48: the page-0 column draw, then - when the slot is in its "item picked" phase - the item
 * icon's own sprite shifted by the page anchor and the item name put at it. */
extern "C" void item_page_draw_column0(MenuSlot* slot)
{
    SprWork spr;
    _mh_ivec2_ pos;
    _mh_ivec2_* ofs;
    u8 blend = 0xFF;

    if (slot->page_index == 0 && slot->field_0x002 == 3) {
        blend = slot->sub_cursor_0x01D;
    }
    item_page_draw_rows(slot->entries_b, slot->scroll.row, slot->scroll.row_limit, slot->field_0x23A, slot->field_0x23C,
                0, blend);
    if (slot->field_0x002 == 2) {
        sprite_frame_apply((_SPR_DATA_*)&spr, 0x4D9, slot->field_0x23B, &pos);
        ofs = (_mh_ivec2_*)get_lsp_data(0x4DA, NULL);
        pos.x += ofs->x;
        pos.y += ofs->y;
        menu_select_window_draw(slot->field_0x01A, slot->entry_count_a, (s8**)get_menu_msg_tbl(12), &pos, NULL);
    }
}

/* The line gap `item_page_draw_wrapped_text` advances each wrapped line by: `.sdata` 0x807932F8-0x807932FA (2 B),
 * this TU's own object, claimed in `splits.txt`.  `volatile` because the retail code loads it from
 * memory instead of using the immediate (the compiler propagates the initialiser otherwise). */
volatile s16 item_page_line_gap = 2;

/* 0x8034B024: puts a text with embedded newlines at the given sprite, shifting each following line
 * down by the sprite's own height plus the line gap. */
extern "C" void item_page_draw_wrapped_text(u16 id, u16 part, s8* text, const _mh_ivec2_* pos)
{
    SprWork spr;
    s8 buffer[0x200];
    s8* line;

    sprite_frame_apply((_SPR_DATA_*)&spr, id, part, NULL);
    line = buffer;
    strcpy(buffer, text);
    for (;;) {
        s8* brk = (s8*)flfntStrChr((char*)line, 10);
        if (brk == NULL) {
            draw_font(*(_SPR_DATA_*)&spr, line, 0, pos);
            break;
        } else {
            *brk = 0;
            draw_font(*(_SPR_DATA_*)&spr, line, 0, pos);
            line = brk + 1;
            spr.pos.y += spr.height + item_page_line_gap;
        }
    }
}

/* 0x8034B104: the page-0/1/2/3 list - the column's sprite rows and, when the row has a record, its
 * damage/quality block.  The three list widths share the row layout below the data switch. */
extern "C" void item_page_draw_detail1(MenuSlot* slot)
{
    SprWork spr;
    u16 id;
    MenuEntry* entry;
    MenuRowRec* data;
    _mh_ivec2_ pos;
    f32 value_a;
    f32 value_b;
    s8 text[0x10];
    u16 limit_a;
    u16 limit_b;

    if (slot->field_0x002 != 0 || slot->field_0x23B != 0) {
        id = slot->field_0x23B;
        entry = &slot->entries_b[slot->scroll.row];
        data = &((MenuRowRec*)menu_row_table_get())[entry->field_0x06];
        sprite_frame_apply((_SPR_DATA_*)&spr, 0x46C, id, &pos);
        draw_sprite_anim_ary((const u16*)get_menu_lsp_tbl(0x54), id, &pos);
        if (entry->field_0x02 != 0) {
            draw_sprite_anim_ary((const u16*)((u32*)get_menu_lsp_tbl(0x55))[data->mode], id, &pos);
            limit_a = quest_record_a_count_get_wide(data->kind);
            limit_b = quest_record_b_count_get_wide(data->kind);
            Q_UserData* user = get_userdata();
            u16 id_a = user->sizes_0x3BC0[data->kind].size_max;
            u16 id_b = user->sizes_0x3BC0[data->kind].size_min;
            monster_size_value_get(data->kind, id_a, &value_a);
            monster_size_value_get(data->kind, id_b, &value_b);
            u8 res_a = monster_size_crown_get(data->kind, id_a);
            u8 res_b = monster_size_crown_get(data->kind, id_b);
            draw_font_anim_idx(0x493, id, (s8*)entry->field_0x08, 4, &pos);
            draw_font_anim_idx(0x4A9, id, str_tbl_34_get(data->field_0x02), 0, &pos);
            draw_monstericon_anim_idx(0x48E, id, data->kind, &pos);
            item_page_draw_wrapped_text(0x483, id, (s8*)get_menu_msg(0, entry->field_0x06), &pos);
            switch (data->mode) {
            case 1:
                if (limit_a > 0x3E7) {
                    limit_a = 0x3E7;
                }
                if (limit_b > 0x3E7) {
                    limit_b = 0x3E7;
                }
                sprintf(text, "%d", limit_a);
                draw_font_anim_idx(0x4AA, id, text, 0, &pos);
                sprintf(text, "%d", limit_b);
                draw_font_anim_idx(0x4AC, id, text, 0, &pos);
                if (id_a != 0) {
                    sprintf(text, "%6.1f", value_a);
                    draw_font_anim_idx(0x4AE, id, text, 2, &pos);
                    if ((u8)(res_a + 0xFF) <= 1) {
                        sprite_frame_apply((_SPR_DATA_*)&spr, 0x4A6, id, NULL);
                        if (res_a == 2) {
                            spr.uv0_u += 0x14;
                            spr.uv1_u += 0x14;
                        }
                        draw_sprite(*(_SPR_DATA_*)&spr, &pos);
                    }
                } else {
                    draw_font_anim_idx(0x4AE, id, (s8*)((u8**)get_str_tbl(0x44))[2], 2, &pos);
                }
                if (id_b != 0) {
                    sprintf(text, "%6.1f", value_b);
                    draw_font_anim_idx(0x4AF, id, text, 2, &pos);
                    if (res_b == 3) {
                        draw_sprite_anim_idx(0x4A7, id, &pos);
                    }
                } else {
                    draw_font_anim_idx(0x4AF, id, (s8*)((u8**)get_str_tbl(0x44))[2], 2, &pos);
                }
                /* fallthrough */
            case 0:
            case 2:
                sprintf(text, "%d", limit_a);
                draw_font_anim_idx(0x4AA, id, text, 0, &pos);
                if (data->field_0x03 != 0) {
                    sprite_frame_apply((_SPR_DATA_*)&spr, 0x49F, id, NULL);
                    for (s32 i = 0; i < data->field_0x03; i++, spr.pos.x += spr.width) {
                        draw_sprite(*(_SPR_DATA_*)&spr, &pos);
                    }
                }
                break;
            default:
                break;
            }
        } else {
            draw_sprite_anim_ary((const u16*)*get_menu_lsp_tbl(0x55), id, &pos);
            u8** blank = get_str_tbl(0x44);
            draw_font_anim_idx(0x493, id, (s8*)blank[1], 4, &pos);
            draw_font_anim_idx(0x4A9, id, (s8*)blank[1], 0, &pos);
            draw_font_anim_idx(0x4AA, id, (s8*)blank[1], 0, &pos);
            draw_font_anim_idx(0x4A8, id, (s8*)blank[1], 0, &pos);
        }
    }
    font_flush();
}

/* 0x8034B560: the page-2 column draw plus the text flush. */
extern "C" void item_page_draw_column1(MenuSlot* slot)
{
    item_page_draw_blank_rows(slot->entries_b, slot->scroll.row, slot->scroll.row_limit, slot->field_0x23A, slot->field_0x23C);
    font_flush();
}

/* 0x8034B59C: the page-1 detail panel - the panel frame and the selected row's item card (its icon,
 * the three names and the two value lines). */
extern "C" void item_page_draw_detail2(MenuSlot* slot)
{
    SprWork spr;
    MenuEntry* entry;
    _mh_ivec2_ pos;
    s8 text[8];
    u16 id;
    u16 item_a;
    u16 item_b;
    ItemRec* item;

    if (slot->field_0x002 != 0 || slot->field_0x23B != 0) {
        id = slot->field_0x23B;
        sprite_frame_apply((_SPR_DATA_*)&spr, 0x4B0, id, &pos);
        draw_sprite_anim_ary((const u16*)get_menu_lsp_tbl(0x56), id, &pos);
        entry = &slot->entries_b[slot->scroll.row];
        if (entry->field_0x02 != 0) {
            item = (ItemRec*)lb_page_row_pair_get(entry->field_0x06, &item_a, &item_b, 0);
            if (item != NULL) {
                sprite_frame_apply((_SPR_DATA_*)&spr, 0x4C4, id, NULL);
                draw_itemicon_item_id(*(_SPR_DATA_*)&spr, item->id, &pos);
                draw_font_anim_idx(0x4C8, id, (s8*)ItemName(item->id), 4, &pos);
                draw_font_anim_idx(0x4C9, id, (s8*)ItemName(item_a), 0, &pos);
                draw_font_anim_idx(0x4CA, id, (s8*)ItemName(item_b), 0, &pos);
                sprintf(text, "%d%", (s8)lb_combo_rate_get((LbComboRecipe*)item, 3));
                draw_font_anim_idx(0x4D4, id, text, 1, &pos);
                lb_combo_rate_sprintf((char*)text, (LbComboRecipe*)item);
                draw_font_anim_idx(0x4D5, id, text, 1, &pos);
                sprite_frame_apply((_SPR_DATA_*)&spr, 0x4D7, id, NULL);
                font_set_size(spr.width, spr.height);
                flfntSetColor(spr.colour_0x1C);
                font_print_ex(pos.x + spr.pos.x, pos.y + spr.pos.y, -1, (s8*)"%s",
                              ItemExp(item->id));
            }
        } else {
            u8** blank = get_str_tbl(0x44);
            draw_font_anim_idx(0x4C8, id, (s8*)blank[1], 4, &pos);
            draw_font_anim_idx(0x4C9, id, (s8*)blank[1], 0, &pos);
            draw_font_anim_idx(0x4CA, id, (s8*)blank[1], 0, &pos);
        }
    }
    font_flush();
}

/* 0x8034B7EC: the page-3 column draw plus the text flush. */
extern "C" void item_page_draw_column2(MenuSlot* slot)
{
    item_page_draw_blank_rows(slot->entries_b, slot->scroll.row, slot->scroll.row_limit, slot->field_0x23A, slot->field_0x23C);
    font_flush();
}

/* 0x8034B828: the page-2/3 detail draw - the empty-column variant when the slot is closed, else the
 * column's own rows plus the quality glyph of the first row that has one. */
extern "C" void item_page_draw_column3(MenuSlot* slot)
{
    SprWork spr;
    SprWork glyph;
    _mh_ivec2_ pos;
    _mh_ivec2_ posGlyph;
    s8 has_glyph;
    u8* str;
    u8 base;
    u8 kind;

    sprite_frame_apply((_SPR_DATA_*)&spr, 0x438, slot->field_0x23A, &posGlyph);
    if (slot->field_0x002 != 0xA) {
        has_glyph = (slot->field_0x2F5 != 0);
        if (has_glyph == 1) {
            sprite_frame_apply((_SPR_DATA_*)&glyph, *(u16*)get_menu_lsp_tbl(0x52), slot->field_0x23A, NULL);
            glyph.pos.x += posGlyph.x;
            glyph.pos.y += posGlyph.y;
            draw_sprite_anim_ary((const u16*)get_menu_lsp_tbl(0x51), slot->field_0x23A, &glyph.pos);
            draw_sprite_anim_ary((const u16*)get_menu_lsp_tbl(0x50), slot->field_0x23A, &glyph.pos);
            kind = slot->field_0x2F5;
            base = slot->kind_row_base[(kind - 1) * 2];
            switch (kind) {
            case 1:
                base += slot->field_0x01D;
                str = (u8*)get_str_tbl(0x45)[base];
                break;
            case 2:
                base += slot->field_0x01E;
                str = (u8*)get_str_tbl(0x46)[base];
                break;
            case 3:
                base += slot->field_0x01F;
                str = (u8*)get_str_tbl(0x47)[base];
                break;
            default:
                str = NULL;
                break;
            }
            if (str != NULL) {
                draw_font_idx(0x439, (s8*)str, 5, &glyph.pos);
            }
        }
        item_page_draw_rows(slot->entries_b, slot->scroll.row, slot->scroll.row_limit, slot->field_0x23A,
                    slot->field_0x23C, has_glyph, 0xFF);
        return;
    }
    kind = slot->field_0x2F5;
    base = slot->kind_row_base[kind * 2];
    item_page_draw_closed_column(kind, (u8)(slot->scroll.rows_per_page * slot->scroll.col +
                          (base + slot->scroll.row)),
                slot->scroll.light_colour, slot->scroll.dark_colour, slot->field_0x23A, slot->field_0x008, 2);
}

/* 0x8034BA30: the "closed" page column - the option's own value rows, its name/effect text and the
 * two value strings, all walked by the record `item_page_option_row_index` selected. */
extern "C" void item_page_draw_closed_column(u8 kind, u8 index, s8 light, s8 dark, u8 id, u16 arg5, s32 flags)
{
    SprWork spr;
    _mh_ivec2_ pos;
    _mh_ivec2_ posText;
    u8** values;
    s8* value;
    s8 selected;

    selected = item_page_option_row_index(kind, index, light);
    sprite_frame_apply((_SPR_DATA_*)&spr, 0x438, id, &pos);
    if (selected >= 0 && get_option_cfg(7) == 0) {
        flags &= 0xFE;
    } else {
        flags |= 1;
    }
    item_page_draw_option_frame(light, dark, arg5, 5, flags, &posText);
    values = NULL;
    switch (kind) {
    case 2:
        values = get_str_tbl(0x47);
        break;
    case 3:
        values = get_str_tbl(0x48);
        break;
    }
    if (values != NULL) {
        draw_font_idx(0x514, (s8*)values[index], 4, &posText);
    }
    value = item_page_option_value_string(kind, index, light, NULL);
    if (value != NULL) {
        if (selected >= 0 && get_option_cfg(7) == 0) {
            draw_font_idx(0x515, value, 0, &posText);
            return;
        }
        draw_font_idx(0x516, value, 0, &posText);
    }
}

/* 0x8034BBB0: the record index the option's value table selects, or -1 when the kind has none. */
extern "C" s8 item_page_option_row_index(u8 kind, u8 index, s8 light)
{
    s32 table = 0;
    u8 row = index;

    switch (kind) {
    case 2:
        if (index >= 0x0C && 0x1A > index) {
            row -= 0x0C;
            table = menu_row_limit_get(4);
        }
        break;
    case 3:
        table = menu_row_limit_get(5);
        break;
    }
    if (table != 0) {
        return ((s8*)table)[row * 4 + light];
    }
    return -1;
}

/* 0x8034BC58: the value string the option card shows for one row, from the row's table, the variant table the option
 * config selects and two "same as the player's" tests; the status code the card colours by goes to `out`. */
extern "C" s8* item_page_option_value_string(u8 kind, u8 index, s8 light, s8* out)
{
    u8** head;
    u8** table;
    u8** variant_a = NULL;
    u8** variant_b = NULL;
    u8** chosen;
    s8* value;
    u8 row = index;
    s8 status;

    head = get_str_tbl(0x49);
    if (head == NULL) {
        if (out != NULL) {
            *out = -1;
        }
        return NULL;
    }
    switch (kind) {
    case 0:
    case 1:
        if (out != NULL) {
            *out = 4;
        }
        return NULL;
    case 2:
        table = get_str_tbl(0x4A);
        if (index >= 0x0C && 0x1A > index) {
            row -= 0x0C;
            variant_a = get_str_tbl(0x4B);
            variant_b = get_str_tbl(0x4C);
        }
        break;
    case 3:
        table = get_str_tbl(0x4D);
        variant_a = get_str_tbl(0x4E);
        variant_b = get_str_tbl(0x4F);
        break;
    default:
        if (out != NULL) {
            *out = -1;
        }
        return NULL;
    }
    switch (get_option_cfg(7)) {
    case 0:
        chosen = (u8**)table[index];
        status = 1;
        break;
    case 2:
        if (variant_a == NULL) {
            chosen = (u8**)table[index];
            status = 1;
        } else {
            chosen = (u8**)variant_a[row];
            value = (s8*)chosen[light];
            if (strcmp(value, (const s8*)head[0]) == 0) {
                chosen = (u8**)table[index];
                status = 1;
            } else if (strcmp(value, (const s8*)head[1]) == 0) {
                chosen = NULL;
                status = 0;
            } else {
                status = 2;
            }
        }
        break;
    case 1:
        if (variant_b == NULL) {
            chosen = (u8**)table[index];
            status = 1;
        } else {
            chosen = (u8**)variant_b[row];
            value = (s8*)chosen[light];
            if (strcmp(value, (const s8*)head[0]) == 0) {
                chosen = (u8**)table[index];
                status = 1;
            } else if (strcmp(value, (const s8*)head[1]) == 0) {
                chosen = NULL;
                status = 0;
            } else {
                status = 3;
            }
        }
        break;
    default:
        chosen = NULL;
        status = -1;
        break;
    }
    if (out != NULL) {
        *out = status;
    }
    value = NULL;
    if (chosen != NULL) {
        value = (s8*)chosen[light];
    }
    return value;
}

/* 0x8034BEF4: the "closed" season card - the frame row, the two arrow columns and the value glyph. */
extern "C" void item_page_draw_option_frame(s8 a, s8 b, u16 c, u16 d, u8 flags, _mh_ivec2_* pos)
{
    SprWork spr;
    u32 glyph;
    s32 arrow = 3;

    sprite_frame_apply((_SPR_DATA_*)&spr, 0x4FE, d, pos);
    draw_sprite_anim_ary((const u16*)get_menu_lsp_tbl(0x5A), d, pos);
    if ((flags & 8) == 0) {
        if ((flags & 4) != 0) {
            arrow |= 0x80;
        }
        PutPageArrow((u16*)get_menu_lsp_tbl(0x5B), a, b, c, pos, arrow);
    }
    glyph = ((flags & 1) == 0) ? 0x51B : 0x51E;
    draw_sprite_anim_idx(glyph, d, pos);
}

/* 0x8034BFC8: whether the season card may be shown at all - the option gate, the index's sign and the
 * three task predicates the season table answers. */
extern "C" u32 item_page_option_available(s8 index)
{
    u32 result = 0;

    if (get_option_cfg(7) != 0) {
        return 0;
    }
    if (index < 0) {
        return 0;
    }
    if (hud_notice_exists_ck(1, (u8)index) == 1) {
        return 0;
    }
    ainpc_entry_kill_kind(1);
    if (hud_notice_spawn(1, (u8)index, 0, 0, 1, 1, 0) != 0) {
        result = 1;
    }
    if (index == 0xB && result == 1) {
        result = 0;
        if (hud_notice_spawn(1, 0x15, 0, 0, 1, 1, 0) != 0) {
            result = 1;
        }
    }
    return result;
}
