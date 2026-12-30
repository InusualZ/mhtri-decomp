/*
 * lobby/lb_barter.cpp - the whale event (the trader's visit: `kujira_event_over_ck`, `lb_kujira_*`) and the trade
 *   screen it opens (lobby screen 11, `lb_barter_*`).
 * RANGE. .text 0x802FF234-0x8030121C (32 functions); extab 0x800158B4-0x80015964, extabindex 0x80034374-0x8003447C,
 *   .data 0x805DABA8-0x805DAFE8, .sdata 0x80792A38-0x80792A58, .sdata2 0x8079AD88-0x8079AD98.  Seams (from the former
 *   `lobby/lb_unlock.cpp` band): `enemy/em023_prog.cpp` ends with its `__sinit` at 0x802FF180; the unit's `.sdata2`
 *   run (0x8079AD88) and `.data` (`lb_barter_goods_b` at 0x805DABA8) begin right after em023's; `lobby/fn_8030121C.cpp`
 *   follows.
 * FLAGS. The lobby library's `cflags_lobby` (Wii/1.3) and the file-scope `#pragma peephole off`, the source moved
 *   byte-identically.  lb_barter_entry_flags takes a scoped `#pragma optimization_level 4` (same size, row matches).
 * NAMES. No `__FILE__` string covers the range; named from what the code does (the trade screen is most of it).
 *   GUESS: lb_kujira_* and kujira_event_over_ck (the whale event), lb_barter_* (its screen) and the data rows
 *   lb_barter_* tables, lb_barter_rate_weights_a/_b, lb_kujira_stay_ranges (see DATA).
 * DATA. The `.data` tables are defined at the foot in retail order (after their users, so no function addresses them
 *   from a hoisted section base; `.data` byte-identical).  GUESS: `lb_barter_src_a0..a2`/`_b0..b2` (the offer tables
 *   of each kind).  The `.sdata` tables (0x80792A38-0x80792A58) follow them, each placed with
 *   `__declspec(section ".sdata")`: retail addresses every one with `lis`/`addi` while the objects sit in `.sdata`.
 *   Measured alternatives: defined after their users with no placement MWCC puts each object it has seen used into
 *   `.data` (0x18 bytes move); defined before them the uses become `@sda21`; a function-local `static` lands in
 *   `.sdata` but is addressed `@sda21` (and named `@LOCAL@`); `#pragma section RW ".sdata" ".sdata"` leaves them in
 *   `.data`.  The explicit placement is the one shape that gives both (playbook 496; the owner approved it for this
 *   unit on 2026-12-30).
 * RESIDUALS. None.
 * SHAPES. `lb_barter_stock_add` updates the five page rows in one counted loop that advances the `page` pointer (playbook
 *   441).  lb_barter_step tests the unsigned tab range 0..1 separately from the signed test for tab 2; the positive
 *   equality arm leads to the settlement check, the other arms break from the outer step switch.
 * SHAPES. `lb_barter_price_scale` multiplies two `f32` locals in place (one expression keeps both products in f0).
 *   `lb_barter_page_fill_kind` steps `ref`, `out`, `i` in that order in the `for` header (retail's increment order).
 * SHAPES. `lb_barter_settle_ok_ck` returns `bool`, `ready_0x058` is a `bool` and `lb_barter_step` keeps the old value in a
 *   `bool`: retail stores the call result unmasked and `lb_barter_tabs_draw` tests it unmasked (a `u8` return masks both).
 * SHAPES. The loops index their tables (`a[i]`, not walking pointers), loop counters are `s16` where retail unrolls by
 *   two and `s32` where it unrolls fully, row indices into the u16 reference table are `u16`, `toggle_word_step`'s last
 *   argument is a `u16`, and the goods table is picked with a conditional expression.
 * SHAPES. `lb_barter_cart_slot_find` is an inline scan body behind a one-line wrapper: the first loop's `return` then
 *   jumps to the inlined body's end like retail's single exit (idea 219); `slot` is declared first and the first loop
 *   steps `row++, i++`.  `lb_barter_refs_kind_build` walks the first table through its own pointer `src_a` (declared
 *   after `src`).
 * SHAPES. lb_kujira_day_step: `i` is an `s16` (counts 0..2 against a bit mask; an `s32` measures 98.04 %), and it reads
 *   `lb_kujira_stay_ranges` as a flat byte table, `[n * 2]` and `[n * 2 + 1]`: retail's second address is
 *   `add r3,index,base` (playbook 433); a 2-byte {min, max} struct array sums `base,index` (99.91 -> 100).
 */
#include "types.h"
#include "lobby/lb_unlock.h"
#include "lobby/lb_barter.h"
#include "lobby/lb_unlock_cond_ck.h"
#include "userdata_util.h"
#include "ef/fn_800CDB2C.h"
#include "ef/eft_res.h"
#include "enemy/fn_8012EC74.h"
#include "Runtime.PPCEABI.H/memset.h"
#include "MSL_C/printf.h"
#include "lobby/LbStr.h"
#include "menu/menu_message.h"
#include "ef/eft052.h"
#include "enemy/em020_ai.h"
#include "stage/stg_w.h"
#include "mh3_pad/lb_param_w.h"
#include "lobby/lb_ship_open.h"
#include "ef/eft038.h"
#include "lobby/lb_npc_appear_ck.h"
#include "lobby/lb_entry_changed_clr.h"
#include "lobby/lb_npc_dress_refresh_all.h"
#include "lobby/lb_world_submode_get.h"
#include "lobby/fn_801E7530.h"
#include "userdata_online_first_set.h"
#include "pl.h"
#include "ef.h"
#include "enemy/ENEMY_WORK.h"
#include "mh3_pad.h"
#include "nw4r/math.h"
#include "camera/camera.h"
#include "camera/camera_angle_x_get.h"
#include "stage/get_now_mapno.h"
#include "Pl/pl_hit_sphere.h"
#include "sound/mhchar_mat_alpha_set.h"
#include "ef/get_move_work_adrs.h"
#include "ef/get_move_work_max.h" /* get_move_work_max (rule 2) */
#include "ef/effect.h"
#include "ef/ef_effect.h"
#include "ef/push_eft_effect_heap_num.h"
#include "ef/res_eft_create_ex.h"
#include "stage/stage_torch_unlit_ck.h"
#include "stage/stage_area_objects_refresh.h"
#include "sound/se_torch_slot_req.h"
#include "sound/fn_800D7F54.h"
#include "light/light.h"
#include "light/light_point_scale_set.h"
#include "lobby/lb_server_sel_trans.h"
#include "enemy/em_common.h"
#include "enemy/fn_8012BDF4.h"
#include "unsplit/enemy.h"
#include "enemy/enemy_control.h"
#include "enemy/ENEMY_DATA.h"
#include "enemy/em_se_record.h"
#include "enemy/em_act_arm_unless_down.h"
#include "enemy/em_angle_approach.h"
#include "enemy/em_hit_arm_set.h"
#include "enemy/em_hit_by_set.h"
#include "enemy/em_hit_window_set_default.h"
#include "enemy/em_mot_end_ck.h"
#include "enemy/em_mot_speed_set.h"
#include "enemy/em_motion_kind_set.h"
#include "enemy/em_move_target_set.h"
#include "enemy/em_se_tbl_play.h"
#include "enemy/em_se_tbl_play_alt.h"
#include "enemy/em_turn_seq_start.h"
#include "enemy/em_turn_seq_step.h"
#include "enemy/fn_8011D448.h"
#include "enemy/em015_act13_early_ck.h"
#include "enemy/em018_act13_early_ck.h"
#include "ef/eft_slot.h"
#include "ef/eft_slot_shape_hit_ck.h"
#include "lobby/fn_8030121C.h"
#include "lobby/lb_talk_page_open.h"
#include "lobby/lb_panel_close.h"
#include "lobby/lb_cmd_pressed_ck.h"
#include "lobby/weight_table_index_u8.h"
#include "lobby/lb_kujira_gift_items.h"
#include "ef/system_core.h"
#include "ef/eft052_item_get_open.h"
#include "userdata_item.h"

#include "lobby/lb_progress_unlock.h"

#pragma peephole off

extern "C" {

/* Whether the whale-event work's countdown byte has gone negative. */
u32 kujira_event_over_ck(void) {
    return lobby_world_block->work_0x4832.count_0x02 < 0;
}

/* Re-opens the whale-event work: clears the bit field, mirrors it into the flag byte, draws a new
 * seed and seeds the countdown. */
void lb_kujira_work_reset(void) {
    LbKujiraWork* work = &lobby_world_block->work_0x4832;

    work->bits_0x01 = 0;
    lb_kujira_bit_set(0);
    work->flag_0x00 = work->bits_0x01;
    lb_kujira_seed_roll(work);
    work->count_0x02 = -4;
}

/* Sets the `kind`-th bit of the whale-event work's bit field. */
void lb_kujira_bit_set(u32 raw) {
    lobby_world_block->work_0x4832.bits_0x01 |= (u8)(1 << (u8)raw);
}

/* The whale event's daily step: counts the visit down towards 0; when a stay ends it draws the next seed and an
 * absence from the range the unlocked bits select (shortened by the item it was given), when an absence ends it
 * starts a four-day stay and unlocks the progress entries the village rank has reached. */
void lb_kujira_day_step(void) {
    LbKujiraWork* work = &lobby_world_block->work_0x4832;
    s32 step;
    u8 n;
    s16 i;
    u8 lo;
    u8 hi;
    s8 cur;

    cur = work->count_0x02;
    if (cur != 0) {
        step = 1;
        if (cur > 0) {
            step = -1;
        }
        work->count_0x02 = cur + step;
        if (work->count_0x02 == 0) {
            if (step > 0) {
                lb_kujira_seed_roll(work);
                n = 0;
                work->flag_0x00 = work->bits_0x01;
                for (i = 0; i < 3; i++) {
                    if (work->flag_0x00 & (1 << i)) {
                        n++;
                    }
                }
                if (n != 0) {
                    n--;
                }
                lo = lb_kujira_stay_ranges[n * 2];
                hi = lb_kujira_stay_ranges[n * 2 + 1];
                work->count_0x02 = lo + ran_suu(1) % (hi - lo);
                switch (work->item_0x06) {
                case 0xFB:
                    work->count_0x02 -= 1;
                    break;
                case 0xED:
                    work->count_0x02 -= 2;
                    break;
                }
                work->item_0x06 = 0;
            } else {
                work->field_0x03 = 0;
                work->count_0x02 = -4;
                if (lb_unlock_cond_ck(12) != 0) {
                    lb_progress_unlock(0x2F);
                }
                if (lb_unlock_cond_ck(16) != 0) {
                    lb_progress_unlock(0x32);
                }
            }
        }
    }
}

/* Draws the whale-event work's trade seed. */
void lb_kujira_seed_roll(LbKujiraWork* work) {
    work->seed_0x04 = ran_suu(1);
}

/* Opens the trade screen (lobby screen 11): clears its work, rolls the price rate of every goods row from the seed's
 * mood table and picks one to four wanted goods. */
void lb_barter_open(s32 arg_a, s32 arg_b) {
    LbBarterWork* work;
    u16 seed;
    u8* weights;
    u8 i;
    s16 n;
    s16 j;
    u8 k;
    s16 count;
    work = lobby_w.menu_0x0AC;
    u16 list[192];

    memset(work, 0, 0x2000);
    work->arg_0x05C = arg_a;
    work->arg_0x060 = arg_b;
    lobby_w.field_0x000 = 11;
    lobby_w.field_0x008 = 1;
    lb_talk_page_open(0);
    seed = lobby_world_block->work_0x4832.seed_0x04;
    weights = lb_barter_rate_weight_tbls[(u8)weight_table_index_u8(lb_barter_mood_weights, 2, seed % 100)];
    for (i = 0; i < 192; i++) {
        seed = rand_lcg_step(seed);
        work->rates_0x074[i] = weight_table_index_u8(weights, 3, seed % 100);
    }
    n = 0;
    for (j = 0; j < 192; j++) {
        if (lb_barter_goods_b[j].item_0x00 == 0) {
            break;
        }
        if (lb_barter_goods_b[j].flag_0x04 != 0) {
            list[n] = lb_barter_goods_b[j].item_0x00;
            n++;
        }
    }
    seed = rand_lcg_step(seed);
    count = seed % 4 + 1;
    for (k = 0; k < count; k++) {
        seed = rand_lcg_step(seed);
        work->wanted_0x134[k] = list[(s16)(seed % n)];
    }
}

/* Closes the trade screen's panel. */
void lb_barter_close(void) {
    lb_panel_close();
}

/* The number of trade kinds the unlock table has opened (ids 9, 12 and 16). */
s16 lb_barter_kind_count(void) {
    s16 n = 0;

    if (lb_unlock_cond_ck(9) != 0) {
        n = 1;
    }
    if (lb_unlock_cond_ck(12) != 0) {
        n++;
    }
    if (lb_unlock_cond_ck(16) != 0) {
        n++;
    }
    return n;
}

/* Whether a trade offer row is open: its unlock condition is accepted, its progress flag (if any) is set, and a
 * once-only row has not been taken yet. */
u32 lb_barter_src_ok_ck(LbBarterSrc* src) {
    if (lb_unlock_cond_ck(src->cond_0x06) == 1 && (src->flag_0x08 == 0xFFFF || userdata_progress_flag_ck(src->flag_0x08) != 0)) {
        if (src->once_0x0A == 1) {
            if (userdata_progress_flag_ck(src->item_0x00) == 0) {
                return 1;
            }
        } else {
            return 1;
        }
    }
    return 0;
}

/* Lists every open offer row of the kinds `mask` selects into the work's reference table. */
void lb_barter_refs_build(LbBarterWork* work, u8* mask) {
    u16 n = 0;
    u16 kind;
    LbBarterSrc* src;
    u16 index;
    u16 end;

    memset(work->refs_0x146, 0xFFFF, 0x300);
    for (kind = 0; kind < 3; kind++) {
        if (*mask & (1 << kind)) {
            if (work->mode_0x010 == 0) {
                work->srcs_0x064[kind] = lb_barter_src_a[kind];
                end = 0;
            } else {
                work->srcs_0x064[kind] = lb_barter_src_b[kind];
                end = 0xFFFF;
            }
            src = work->srcs_0x064[kind];
            for (index = 0; src->item_0x00 != end; index++, src++) {
                if (lb_barter_src_ok_ck(src) == 1) {
                    work->refs_0x146[n].index_0x00 = index;
                    work->refs_0x146[n].kind_0x02 = kind;
                    n++;
                }
            }
        }
    }
}

/* The price rate (percent) of goods row `index`. */
u8 lb_barter_rate_get(LbBarterWork* work, u16 index) {
    return lb_barter_rate_pct[work->rates_0x074[index]];
}

/* Scales `price` by `rate` percent. */
u16 lb_barter_price_scale(u16 price, u8 rate) {
    f32 value = price;
    f32 scale = rate;

    scale *= 0.01f;
    value *= scale;
    return value;
}

/* The price of goods row `index` at its rolled rate. */
u16 lb_barter_row_price_get(LbBarterWork* work, u16 price, u16 index) {
    return lb_barter_price_scale(price, lb_barter_rate_get(work, index));
}

/* Fills the five-row page `page` of the current tab: the offer rows the reference table lists (tab 1) or the stock
 * rows that have goods (tab 0), with their prices at the rolled rates in the selling mode. */
void lb_barter_page_fill(LbBarterWork* work, s16 page) {
    LbBarterRef* ref;
    LbBarterEntry* out = work->page_0x448;
    LbBarterSrc* srcs;
    s16 first;
    s16 last;
    s32 rows;
    s32 limit;
    s16 i;

    if (work->tab_0x030 == 0) {
        rows = 5;
        limit = 64;
    } else {
        rows = 5;
        limit = 192;
        ref = work->refs_0x146;
    }
    first = page * rows;
    last = first + rows - 1;
    memset(out, 0, rows * sizeof(LbBarterEntry));
    i = 0;
    work->shown_0x04C = 0;
    for (;;) {
        if (work->tab_0x030 == 1) {
            if (ref->index_0x00 == 0xFFFF) {
                break;
            }
        } else if (work->stock_0x484[i].price_0x02 == 0) {
            break;
        }
        if (i >= first && i <= last) {
            if (work->tab_0x030 == 1) {
                srcs = work->srcs_0x064[ref->kind_0x02];
                out->item_0x00 = srcs[ref->index_0x00].item_0x00;
                if (work->type_0x000 == 2) {
                    out->count_0x04 = 1;
                    out->rate_0x08 = lb_barter_rate_get(work, ref->index_0x00);
                    out->price_0x02 = lb_barter_row_price_get(work, srcs[ref->index_0x00].price_0x04, ref->index_0x00);
                    out->flag_0x09 = 0;
                } else {
                    out->count_0x04 = srcs[ref->index_0x00].count_0x02;
                    out->rate_0x08 = 0;
                    out->price_0x02 = srcs[ref->index_0x00].price_0x04;
                    out->flag_0x09 = srcs[ref->index_0x00].once_0x0A;
                }
            } else {
                lb_barter_entry_copy(out, &work->stock_0x484[i]);
            }
            work->shown_0x04C++;
            out++;
        }
        i++;
        if (i >= limit) {
            break;
        }
        if (work->tab_0x030 == 1) {
            ref++;
        }
    }
    work->page_0x03C = page;
    work->pages_0x03E = menu_page_count(i, rows);
    if (work->pages_0x03E == 0) {
        work->pages_0x03E = 1;
    }
    work->rows_0x034 = work->shown_0x04C + 1;
    if (work->cursor_0x032 >= work->shown_0x04C) {
        work->cursor_0x032 = work->shown_0x04C - 1;
    }
}

/* Copies a trade row. */
void lb_barter_entry_copy(LbBarterEntry* dst, LbBarterEntry* src) {
    dst->item_0x00 = src->item_0x00;
    dst->price_0x02 = src->price_0x02;
    dst->count_0x04 = src->count_0x04;
    dst->rate_0x08 = src->rate_0x08;
    dst->flag_0x09 = src->flag_0x09;
}

/* Adds `delta` to the stock count of `item`, and on the stock tab to the matching rows of the page. */
void lb_barter_stock_add(LbBarterWork* work, u16 item, s32 delta) {
    s32 i;
    LbBarterEntry* stock;
    LbBarterEntry* page;
    s32 j;

    for (i = 0; i < 64; i++) {
        if (item == work->stock_0x484[i].item_0x00) {
            stock = &work->stock_0x484[i];
            stock->count_0x04 += delta;
            if (work->tab_0x030 != 0) {
                return;
            }
            for (j = 0, page = work->page_0x448; j < 5; j++, page++) {
                if (page->item_0x00 == stock->item_0x00) {
                    page->count_0x04 = stock->count_0x04;
                }
            }
            return;
        }
    }
}

/* The stock count of `item`, 0 when it is not stocked. */
s32 lb_barter_stock_get(LbBarterWork* work, u16 item) {
    s32 i;

    for (i = 0; i < 64; i++) {
        if (item == work->stock_0x484[i].item_0x00) {
            return work->stock_0x484[i].count_0x04;
        }
    }
    return 0;
}

/* Whether `item` is one of the goods the trader wants. */
s32 lb_barter_wanted_ck(LbBarterWork* work, u16 item) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (item == work->wanted_0x134[i]) {
            return 1;
        }
    }
    return 0;
}

/* Fills the stock rows with the goods the player owns: in the selling mode a wanted good fetches 150 % of its price,
 * the others 100 %. */
void lb_barter_stock_build(LbBarterWork* work) {
    LbBarterEntry* stock;
    LbBarterGoods* goods;
    s16 i;
    s32 count;

    memset(work->stock_0x484, 0, sizeof(work->stock_0x484));
    i = 0;
    goods = (work->type_0x000 == 2) ? lb_barter_goods_b : lb_barter_goods_a;
    stock = work->stock_0x484;
    while (goods->item_0x00 != 0) {
        count = userdata_item_count_total(goods->item_0x00, (u8*)lobby_world_block);
        if (count != 0) {
            stock->item_0x00 = goods->item_0x00;
            stock->count_0x04 = count;
            if (work->type_0x000 == 2) {
                if (lb_barter_wanted_ck(work, goods->item_0x00) != 0) {
                    stock->rate_0x08 = 150;
                } else {
                    stock->rate_0x08 = 100;
                }
                stock->price_0x02 = lb_barter_price_scale(goods->price_0x02, stock->rate_0x08);
            } else {
                stock->price_0x02 = goods->price_0x02;
            }
            stock++;
        }
        goods++;
        i++;
        if (i >= 64) {
            break;
        }
    }
}

/* Empties both carts, rebuilds the stock and shows its first page. */
void lb_barter_reset(LbBarterWork* work) {
    work->page_0x03C = 0;
    work->cursor_0x032 = 0;
    work->cart_row_0x038 = 0;
    work->cart_col_0x03A = 0;
    memset(work->get_0x784, 0, sizeof(work->get_0x784));
    memset(work->pay_0x7D4, 0, sizeof(work->pay_0x7D4));
    lb_barter_stock_build(work);
    lb_barter_page_fill(work, 0);
}

/* Whether the trade can be settled: something is taken and the payment covers it. */
bool lb_barter_settle_ok_ck(LbBarterWork* work) {
    u16 get = lb_barter_cart_total(work, work->get_0x784);
    u16 pay = lb_barter_cart_total(work, work->pay_0x7D4);

    if (get != 0 && get <= pay) {
        return 1;
    }
    return 0;
}

/* The cart row `item` goes to: in the buying mode (or for a stackable row) the row that already holds it, otherwise
 * the first empty row; -1 when there is none. */
static inline s16 lb_barter_cart_slot_scan(LbBarterWork* work, LbBarterCartRow* cart, u16 item, u8 once) {
    s16 slot = -1;
    s16 i;
    LbBarterCartRow* row;

    if (work->mode_0x010 == 0 || once == 1) {
        row = cart;
        for (i = 0; i < 10; row++, i++) {
            if (row->item_0x00 == item && row->count_0x02 != 0) {
                if (once == 0) {
                    slot = i;
                }
                return slot;
            }
        }
    }
    for (i = 0; i < 10; i++) {
        if (cart[i].price_0x04 == 0) {
            slot = i;
            break;
        }
    }
    return slot;
}

s16 lb_barter_cart_slot_find(LbBarterWork* work, LbBarterCartRow* cart, u16 item, u8 once) {
    return lb_barter_cart_slot_scan(work, cart, item, once);
}

/* The cart's total: price times count in the buying mode, the price sum otherwise. */
u16 lb_barter_cart_total(LbBarterWork* work, LbBarterCartRow* cart) {
    u16 total = 0;
    s16 i;

    for (i = 0; i < 10; i++) {
        if (cart[i].price_0x04 != 0) {
            total += (u16)(cart[i].price_0x04 * (work->mode_0x010 == 0 ? cart[i].count_0x02 : 1));
        }
    }
    return total;
}

#pragma push
#pragma optimization_level 4
/* Why page row `index` cannot go into `cart`: 0x10 an empty row, 4 out of stock, 2 over the limit, 1 no cart row, 8 a
 * once-only row already taken, 0x20 a full stack. */
u32 lb_barter_entry_flags(LbBarterWork* work, LbBarterCartRow* cart, s16 index) {
    u32 flags = 0;
    u16 total;
    s16 limit;
    s16 slot;

    if (work->page_0x448[index].price_0x02 == 0) {
        return 0x10;
    }
    if (work->tab_0x030 == 0 && lb_barter_stock_get(work, work->page_0x448[index].item_0x00) == 0) {
        flags |= 4;
    }
    if (work->mode_0x010 == 1 && work->tab_0x030 == 0 && work->pay_0x7D4[0].count_0x02 != 0) {
        flags |= 2;
    }
    total = lb_barter_cart_total(work, cart);
    if (work->mode_0x010 == 0) {
        limit = 1000;
    } else if (work->tab_0x030 == 0) {
        limit = 5;
    } else {
        limit = lb_barter_cart_total(work, work->pay_0x7D4);
    }
    if (work->tab_0x030 == 0) {
        if (total >= limit) {
            flags |= 2;
        }
    } else if (total + work->page_0x448[index].price_0x02 > limit) {
        flags |= 2;
    }
    slot = lb_barter_cart_slot_find(work, cart, work->page_0x448[index].item_0x00, work->page_0x448[index].flag_0x09);
    if (slot == -1) {
        flags |= 1;
    } else if (cart[slot].flag_0x06 == 1) {
        if (userdata_progress_flag_ck(cart[slot].item_0x00) == 1) {
            flags |= 8;
        }
        if (cart[slot].price_0x04 != 0) {
            flags |= 1;
        }
    } else if (cart[slot].count_0x02 >= 99) {
        flags |= 0x20;
    }
    return flags;
}
#pragma pop

/* Puts `count` of page row `entry` into `cart`, taking them off the stock on the stock tab. */
void lb_barter_cart_add(LbBarterWork* work, LbBarterCartRow* cart, LbBarterEntry* entry, s16 count) {
    s16 slot = lb_barter_cart_slot_find(work, cart, entry->item_0x00, entry->flag_0x09);
    LbBarterCartRow* row;

    if (slot != -1) {
        row = &cart[slot];
        if (row->price_0x04 == 0) {
            row->item_0x00 = entry->item_0x00;
            row->price_0x04 = entry->price_0x02;
            row->flag_0x06 = entry->flag_0x09;
        }
        row->count_0x02 += (u16)count;
        if (work->tab_0x030 == 0) {
            lb_barter_stock_add(work, row->item_0x00, -count);
        }
    }
}

/* Settles the trade: hands the paid goods over, unlocks the progress entries the taken once-only rows stand for and
 * opens the item hand-over window on the rest; returns how many goods it hands over. */
s16 lb_barter_settle(LbBarterWork* work) {
    s32 i;
    s16 n;

    for (i = 0; i < 10; i++) {
        if (work->pay_0x7D4[i].item_0x00 != 0) {
            eft052_page_count_add(work->pay_0x7D4[i].item_0x00, work->pay_0x7D4[i].count_0x02);
        }
    }
    memset(work->req_0x824, 0, 0x29);
    memset(work->got_0x13C, 0xFFFF, sizeof(work->got_0x13C));
    n = 0;
    work->shown_0x04C = 0;
    for (i = 0; i < 10; i++) {
        if (work->get_0x784[i].flag_0x06 == 1) {
            work->got_0x13C[work->shown_0x04C] = work->get_0x784[i].item_0x00;
            lb_progress_unlock(work->get_0x784[i].item_0x00);
            work->shown_0x04C++;
        } else if (work->get_0x784[i].item_0x00 != 0) {
            work->req_0x824[n].item_0x00 = work->get_0x784[i].item_0x00;
            work->req_0x824[n].count_0x02 = (s16)work->get_0x784[i].count_0x02;
            n++;
        }
    }
    if (n != 0) {
        eft052_item_get_open((Eft052ItemGetReq*)work->req_0x824, lb_item_get_data + 0x60);
    }
    return n;
}

/* Restarts the trade screen on its top step with the current kinds. */
void lb_barter_restart(LbBarterWork* work, u8* mask) {
    work->step_0x001 = 0;
    work->ready_0x058 = 0;
    lb_barter_refs_build(work, mask);
    lb_barter_reset(work);
}

/* One frame of the trade screen: the tab choice (0), picking page rows into a cart (1), taking rows back out of the
 * cart (2), the settle confirmation (3), the hand-over (6, then 4) and the leave confirmation (5).  Returns 1 once the
 * trade is done and 2 when the player leaves. */
s32 lb_barter_step(LbBarterWork* work, u8* mask) {
    s32 result = 0;
    s32 sel = work->cart_row_0x038 + work->cart_col_0x03A * 5;
    bool ready;
    LbBarterCartRow* cart;

    work->frames_0x054++;
    if (work->blink_0x070 != 0) {
        if (++work->blink_0x070 > 6) {
            work->blink_0x070 = 0;
        }
    }
    ready = work->ready_0x058;
    switch (work->step_0x001) {
    case 0:
        if (lb_cmd_pressed_ck(0x10) != 0) {
            const s16 tab = work->tab_0x030;
            if ((u32)tab > 1) {
                if (tab == 2) {
                    /* Continue to the settlement check. */
                } else {
                    break;
                }
            } else {
                lb_barter_page_fill(work, 0);
                work->step_0x001 = 1;
                work->cart_row_0x038 = 0;
                work->cart_col_0x03A = 0;
                work->repeat_0x002 = 0;
                if (work->shown_0x04C == 0) {
                    work->cursor_0x032 = work->rows_0x034 - 1;
                } else {
                    work->cursor_0x032 = 0;
                }
                sysSE_req(5);
                break;
            }
            if (lb_barter_settle_ok_ck(work) != 0) {
                work->step_0x001 = 3;
                work->dialog_0x050 = 0;
                sysSE_req(0);
            } else {
                sysSE_req(2);
            }
        } else if (lb_cmd_pressed_ck(0x20) != 0) {
            if (lb_barter_cart_total(work, work->pay_0x7D4) == 0 && lb_barter_cart_total(work, work->get_0x784) == 0) {
                result = 2;
                sysSE_req(1);
            } else {
                work->step_0x001 = 5;
                work->dialog_0x050 = 0;
                sysSE_req(1);
            }
        } else if (lb_cmd_repeat_ck(3) != 0) {
            s32 tabs = lb_barter_settle_ok_ck(work) == 0 ? 2 : 3;
            work->tab_0x030 = menu_cursor_step(work->tab_0x030, tabs, lb_cmd_repeat_get(), 1, 2);
            lb_barter_refs_build(work, mask);
        }
        break;
    case 1:
        if (lb_cmd_pressed_ck(0x10) != 0 || (work->repeat_0x002 != 0 && lb_cmd_repeat_ck(0x10) != 0)) {
            if (work->cursor_0x032 == work->rows_0x034 - 1) {
                work->step_0x001 = 0;
                sysSE_req(0);
            } else {
                if (work->tab_0x030 == 1) {
                    if (lb_barter_entry_flags(work, work->get_0x784, work->cursor_0x032) == 0) {
                        if (work->page_0x448[work->cursor_0x032].flag_0x09 == 0 && work->mode_0x010 == 1) {
                            lb_barter_cart_add(work, work->get_0x784, &work->page_0x448[work->cursor_0x032],
                                              (s16)work->page_0x448[work->cursor_0x032].count_0x04);
                        } else {
                            lb_barter_cart_add(work, work->get_0x784, &work->page_0x448[work->cursor_0x032], 1);
                        }
                        work->blink_0x070 = 1;
                        sysSE_stop(16);
                    } else {
                        sysSE_req(2);
                    }
                } else if (lb_barter_entry_flags(work, work->pay_0x7D4, work->cursor_0x032) == 0) {
                    lb_barter_cart_add(work, work->pay_0x7D4, &work->page_0x448[work->cursor_0x032], 1);
                    work->blink_0x070 = 1;
                    sysSE_stop(16);
                } else {
                    sysSE_req(2);
                }
                work->ready_0x058 = lb_barter_settle_ok_ck(work);
                if (ready == 0 && work->ready_0x058 == 1) {
                    sysSE_stop(25);
                } else if (ready == 1 && work->ready_0x058 == 0) {
                    sysSE_stop(26);
                }
                work->repeat_0x002 = 1;
            }
        } else if (lb_cmd_pressed_ck(0x20) != 0) {
            work->step_0x001 = 0;
            sysSE_req(1);
        } else if (lb_cmd_pressed_ck(0x80) != 0) {
            if (work->cursor_0x032 != work->rows_0x034 - 1) {
                if (work->tab_0x030 == 0) {
                    if (lb_barter_cart_total(work, work->pay_0x7D4) != 0) {
                        work->step_0x001 = 2;
                        sysSE_stop(15);
                        work->repeat_0x002 = 0;
                    }
                } else if (lb_barter_cart_total(work, work->get_0x784) != 0) {
                    work->step_0x001 = 2;
                    sysSE_stop(15);
                    work->repeat_0x002 = 0;
                }
            }
        } else if (lb_cmd_repeat_ck(3) != 0) {
            work->cursor_0x032 = menu_cursor_step(work->cursor_0x032, work->rows_0x034, lb_cmd_repeat_get(), 1, 2);
            work->repeat_0x002 = 0;
        } else if (lb_cmd_repeat_ck(12) != 0 && work->cursor_0x032 < work->rows_0x034 - 1) {
            work->page_0x03C = menu_cursor_step_fixed_tail(work->page_0x03C, work->pages_0x03E, lb_cmd_repeat_get(), 4, 8,
                                                           &work->moved_0x044);
            lb_barter_page_fill(work, work->page_0x03C);
            work->repeat_0x002 = 0;
        }
        break;
    case 2:
        if (lb_cmd_pressed_ck(0x10) != 0 || (work->repeat_0x002 != 0 && lb_cmd_repeat_ck(0x10) != 0)) {
            if (work->tab_0x030 == 1) {
                cart = work->get_0x784;
            } else {
                cart = work->pay_0x7D4;
            }
            if (cart[sel].count_0x02 != 0) {
                if (work->mode_0x010 == 1) {
                    cart[sel].count_0x02 = 0;
                } else {
                    cart[sel].count_0x02--;
                }
                if (work->tab_0x030 == 0) {
                    lb_barter_stock_add(work, cart[sel].item_0x00, 1);
                }
                if (cart[sel].count_0x02 == 0) {
                    memset(&cart[sel], 0, sizeof(LbBarterCartRow));
                    work->repeat_0x002 = 0;
                }
                work->blink_0x070 = 1;
                sysSE_stop(17);
            } else {
                sysSE_req(2);
            }
            work->ready_0x058 = lb_barter_settle_ok_ck(work);
            if (ready == 0 && work->ready_0x058 == 1) {
                sysSE_stop(25);
            } else if (ready == 1 && work->ready_0x058 == 0) {
                sysSE_stop(26);
            }
            work->repeat_0x002 = 1;
        } else if (lb_cmd_pressed_ck(0x20) != 0) {
            work->step_0x001 = 1;
            work->repeat_0x002 = 0;
            sysSE_req(1);
        } else if (lb_cmd_pressed_ck(0x80) != 0) {
            work->step_0x001 = 1;
            work->repeat_0x002 = 0;
            sysSE_stop(15);
        } else if (lb_cmd_repeat_ck(12) != 0) {
            if (work->mode_0x010 == 0 || work->tab_0x030 == 1) {
                work->cart_row_0x038 = menu_cursor_step(work->cart_row_0x038, 5, lb_cmd_repeat_get(), 4, 8);
                work->repeat_0x002 = 0;
            }
        } else if (lb_cmd_repeat_ck(3) != 0 && work->mode_0x010 == 0) {
            work->cart_col_0x03A = menu_cursor_step(work->cart_col_0x03A, 2, lb_cmd_repeat_get(), 1, 2);
            work->repeat_0x002 = 0;
        }
        break;
    case 3:
        switch (((s32 (*)(u32*, u16, s32, s32, u16))toggle_word_step)(&work->dialog_0x050, lobby_cmd_trig_get(), 4, 8,
                                                                    0xFFFF)) {
        case 1:
            work->count_0x046 = lb_barter_settle(work);
            if (work->shown_0x04C != 0) {
                work->step_0x001 = 6;
                work->got_index_0x007 = 0;
                sysSE_stop(21);
            } else {
                work->step_0x001 = 4;
                sysSE_stop(21);
            }
            break;
        case 2:
            work->step_0x001 = 0;
            break;
        }
        break;
    case 5:
        switch (lb_yes_no_step(&work->dialog_0x050)) {
        case 1:
            result = 2;
            break;
        case 2:
            work->step_0x001 = 0;
            break;
        }
        break;
    case 6:
        if (lb_cmd_pressed_ck(0x10) != 0) {
            work->blink_0x070 = 1;
            if (++work->got_index_0x007 >= work->shown_0x04C) {
                if (work->count_0x046 != 0) {
                    work->step_0x001 = 4;
                    sysSE_stop(21);
                } else {
                    result = 1;
                    sysSE_req(0);
                }
            } else {
                sysSE_req(27);
            }
        }
        break;
    case 4:
        switch (eft052_item_get_step()) {
        case 1:
        case 2:
            result = 1;
            break;
        }
        break;
    }
    return result;
}

/* Seeds the trade screen's top menu: one row per opened trade kind, then rows 3 and 4; takes the visit's kind bits
 * and the item the trader was given. */
void lb_barter_menu_init(LbBarterWork* work) {
    LbBlockView* block = lobby_world_block;
    u8 i;

    work->cursor_0x032 = 0;
    work->field_0x006 = 0;
    memset(work->menu_0x009, 0, sizeof(work->menu_0x009));
    work->menu_count_0x036 = lb_barter_kind_count();
    work->rows_0x034 = 0;
    for (i = 0; i < work->menu_count_0x036; i++) {
        work->menu_0x009[work->rows_0x034] = i;
        work->rows_0x034++;
    }
    work->menu_0x009[work->rows_0x034] = 3;
    work->rows_0x034++;
    work->menu_0x009[work->rows_0x034] = 4;
    work->rows_0x034++;
    work->ship_bits_0x003 = block->work_0x4832.bits_0x01;
    work->item_0x004 = block->work_0x4832.item_0x06;
    if (work->item_0x004 >= 747) {
        work->item_0x004 = 0;
    }
}

/* The item-hold strip entry the trade screen hands `eft052_hold_entry_set` (`ef/eft052.cpp`'s `CockpitHoldEntry`
 * layout).  size: 0x1C */
typedef struct LbBarterHoldEntry {
    /* +0x00 */ s32 limit_0x00;
    /* +0x04 */ s16 msg_0x04;
    /* +0x06 */ s16 msg2_0x06;
    /* +0x08 */ s16 title_0x08;
    /* +0x0A */ s16 count_msg_0x0A;
    /* +0x0C */ s16 item_count_0x0C;
    /* +0x0E */ u16 sprite_0x0E;
    /* +0x10 */ u16 highlight_0x10;
    /* +0x12 */ u16 pad_0x12;
    /* +0x14 */ u16* items_0x14;
    /* +0x18 */ u8 kind_0x18;
    /* +0x19 */ u8 pad_0x19[3];
} LbBarterHoldEntry;

/* Opens the item hold strip on the trader's gift items the player owns. */
void lb_barter_hold_open(LbBarterWork* work) {
    LbBarterHoldEntry entry;
    s32 i;

    memset(work->hold_items_0x850, 0, sizeof(work->hold_items_0x850));
    work->count_0x046 = 0;
    for (i = 0; i < 2; i++) {
        if (userdata_item_count_total(lb_kujira_gift_items[i], (u8*)lobby_world_block) != 0) {
            work->hold_items_0x850[work->count_0x046] = lb_kujira_gift_items[i];
            work->count_0x046++;
        }
    }
    entry.limit_0x00 = 0;
    entry.msg_0x04 = 342;
    entry.msg2_0x06 = 348;
    entry.count_msg_0x0A = -1;
    entry.title_0x08 = 343;
    entry.sprite_0x0E = 5093;
    entry.highlight_0x10 = work->item_0x004;
    entry.item_count_0x0C = work->count_0x046;
    entry.items_0x14 = work->hold_items_0x850;
    entry.kind_0x18 = 0;
    eft052_hold_entry_set(&entry, 0);
}

/* Lists the open offer rows of kind `kind` from both tables: the first table's rows from 0, the second's from the
 * first page after them, and counts the pages of each. */
void lb_barter_refs_kind_build(LbBarterWork* work, u8 kind) {
    u16 m;
    u16 n = 0;
    LbBarterSrc* src_a;
    LbBarterSrc* src;
    u16 index2;
    u16 index;

    memset(work->refs_0x146, 0xFFFF, 0x300);
    work->kind_0x008 = kind;
    src_a = lb_barter_src_a[kind];
    for (index = 0; src_a->item_0x00 != 0; index++, src_a++) {
        if (lb_barter_src_ok_ck(src_a) == 1) {
            work->refs_0x146[n].index_0x00 = index;
            work->refs_0x146[n].kind_0x02 = kind;
            n++;
        }
    }
    work->pages_a_0x040 = menu_page_count(n, 5);
    src = lb_barter_src_b[kind];
    index2 = 0;
    for (m = work->pages_a_0x040 * 5; src->item_0x00 != 0xFFFF; index2++, src++) {
        if (lb_barter_src_ok_ck(src) == 1) {
            work->refs_0x146[m].index_0x00 = index2;
            work->refs_0x146[m].kind_0x02 = kind;
            m++;
        }
    }
    work->pages_0x03E = menu_page_count(m, 5);
}

/* Fills the five-row page `page` of the current kind's offer list: rows of the first table are priced at the base
 * rate, rows of the second carry their own count, price and once flag. */
void lb_barter_page_fill_kind(LbBarterWork* work, s16 page) {
    LbBarterEntry* out = work->page_0x448;
    LbBarterRef* ref;
    LbBarterSrc* srcs;
    s16 i;

    memset(out, 0, 5 * sizeof(LbBarterEntry));
    work->shown_0x04C = 0;
    ref = &work->refs_0x146[(s16)(page * 5)];
    if (page < work->pages_a_0x040) {
        srcs = lb_barter_src_a[work->kind_0x008];
    } else {
        srcs = lb_barter_src_b[work->kind_0x008];
    }
    for (i = 0; i < 5; ref++, out++, i++) {
        if (ref->index_0x00 == 0xFFFF) {
            break;
        }
        out->item_0x00 = srcs[ref->index_0x00].item_0x00;
        if (page < work->pages_a_0x040) {
            out->count_0x04 = 1;
            out->rate_0x08 = lb_barter_rate_pct[1];
            out->price_0x02 = srcs[ref->index_0x00].price_0x04;
            out->flag_0x09 = 0;
        } else {
            out->count_0x04 = srcs[ref->index_0x00].count_0x02;
            out->rate_0x08 = 0;
            out->price_0x02 = srcs[ref->index_0x00].price_0x04;
            out->flag_0x09 = srcs[ref->index_0x00].once_0x0A;
        }
        work->shown_0x04C++;
    }
    work->page_0x03C = page;
    if (work->cursor_b_0x042 >= work->shown_0x04C) {
        work->cursor_b_0x042 = work->shown_0x04C - 1;
    }
}

/* The trade screen's `.data` tables, defined after their users in retail order: the trader's two goods tables and the
 * six per-kind offer tables (`lb_barter_src_a`/`_b` name three each). */
LbBarterGoods lb_barter_goods_b[17] = {
    {0x10C, 0x3C, 0x1, 0x0},
    {0x10B, 0x78, 0x1, 0x0},
    {0x10A, 0x78, 0x1, 0x0},
    {0xFC, 0xF, 0x1, 0x0},
    {0xF8, 0x2D, 0x1, 0x0},
    {0xE5, 0x1E, 0x1, 0x0},
    {0xDB, 0x2D, 0x1, 0x0},
    {0xFB, 0x4B, 0x1, 0x0},
    {0xE9, 0x4B, 0x1, 0x0},
    {0x152, 0x64, 0x1, 0x0},
    {0xED, 0x96, 0x1, 0x0},
    {0xE6, 0x96, 0x1, 0x0},
    {0xE3, 0x69, 0x1, 0x0},
    {0xF9, 0xD2, 0x1, 0x0},
    {0xBF, 0x168, 0x1, 0x0},
    {0xFE, 0x3E8, 0x0, 0x0},
    {0x0, 0x0, 0x0, 0x0},
};

LbBarterGoods lb_barter_goods_a[10] = {
    {0xDC, 0x1, 0x0, 0x0},
    {0xFA, 0x1, 0x0, 0x0},
    {0xE7, 0x1, 0x0, 0x0},
    {0x9D, 0x1, 0x0, 0x0},
    {0xFD, 0x2, 0x0, 0x0},
    {0xF1, 0x2, 0x0, 0x0},
    {0xF2, 0x3, 0x0, 0x0},
    {0xFF, 0x4, 0x0, 0x0},
    {0xC1, 0x4, 0x0, 0x0},
    {0x0, 0x0, 0x0, 0x0},
};

LbBarterSrc lb_barter_src_a0[12] = {
    {0x24, 0x0, 0x46, 0x9, 0xFFFF, 0x0, 0x0},
    {0x27, 0x0, 0x28, 0x9, 0xFFFF, 0x0, 0x0},
    {0x184, 0x0, 0x1E, 0x9, 0xFFFF, 0x0, 0x0},
    {0xCC, 0x0, 0xF, 0x9, 0xFFFF, 0x0, 0x0},
    {0x76, 0x0, 0x96, 0x9, 0xFFFF, 0x0, 0x0},
    {0xEA, 0x0, 0x3C, 0x9, 0xFFFF, 0x0, 0x0},
    {0xF5, 0x0, 0x50, 0x9, 0xFFFF, 0x0, 0x0},
    {0xEE, 0x0, 0x32, 0xC, 0xFFFF, 0x0, 0x0},
    {0xE1, 0x0, 0x96, 0xC, 0xFFFF, 0x0, 0x0},
    {0xE2, 0x0, 0x64, 0xC, 0xFFFF, 0x0, 0x0},
    {0x16E, 0x0, 0x78, 0xC, 0xFFFF, 0x0, 0x0},
    {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
};

LbBarterSrc lb_barter_src_a1[13] = {
    {0x147, 0x0, 0xC8, 0xC, 0xFFFF, 0x0, 0x0},
    {0x108, 0x0, 0x1E, 0xC, 0xFFFF, 0x0, 0x0},
    {0x258, 0x0, 0x2D, 0xC, 0xFFFF, 0x0, 0x0},
    {0x7, 0x0, 0x69, 0xC, 0xFFFF, 0x0, 0x0},
    {0x34, 0x0, 0x10E, 0xC, 0xFFFF, 0x0, 0x0},
    {0x4, 0x0, 0xD2, 0xC, 0xFFFF, 0x0, 0x0},
    {0x3, 0x0, 0xB4, 0xC, 0xFFFF, 0x0, 0x0},
    {0x5, 0x0, 0x96, 0x10, 0xFFFF, 0x0, 0x0},
    {0x12, 0x0, 0x10E, 0x10, 0xFFFF, 0x0, 0x0},
    {0x15, 0x0, 0xF0, 0x10, 0xFFFF, 0x0, 0x0},
    {0xF, 0x0, 0xF0, 0x10, 0xFFFF, 0x0, 0x0},
    {0x148, 0x0, 0x258, 0x10, 0xFFFF, 0x0, 0x0},
    {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
};

LbBarterSrc lb_barter_src_a2[10] = {
    {0x33, 0x0, 0x276, 0x10, 0xFFFF, 0x0, 0x0},
    {0x156, 0x0, 0x1E, 0x10, 0xFFFF, 0x0, 0x0},
    {0x130, 0x0, 0x1E, 0x10, 0xFFFF, 0x0, 0x0},
    {0x232, 0x0, 0x2D, 0x10, 0xFFFF, 0x0, 0x0},
    {0x14, 0x0, 0x186, 0x15, 0xFFFF, 0x0, 0x0},
    {0x17, 0x0, 0x122, 0x15, 0xFFFF, 0x0, 0x0},
    {0x167, 0x0, 0x64, 0x15, 0xFFFF, 0x0, 0x0},
    {0x165, 0x0, 0x3C, 0x15, 0xFFFF, 0x0, 0x0},
    {0x247, 0x0, 0x64, 0x15, 0xFFFF, 0x0, 0x0},
    {0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
};

LbBarterSrc lb_barter_src_b0[12] = {
    {0x109, 0x1, 0x1, 0x9, 0xFFFF, 0x0, 0x0},
    {0x242, 0x1, 0x1, 0x9, 0xFFFF, 0x0, 0x0},
    {0x204, 0x1, 0x1, 0x9, 0xFFFF, 0x0, 0x0},
    {0x207, 0x1, 0x2, 0x9, 0xFFFF, 0x0, 0x0},
    {0x0, 0x0, 0x1, 0x9, 0xFFFF, 0x1, 0x0},
    {0x1, 0x0, 0x2, 0xE, 0xFFFF, 0x1, 0x0},
    {0x2, 0x0, 0x2, 0x12, 0xFFFF, 0x1, 0x0},
    {0x46, 0x0, 0x1, 0xC, 0xFFFF, 0x1, 0x0},
    {0x47, 0x0, 0x2, 0xC, 0xFFFF, 0x1, 0x0},
    {0x48, 0x0, 0x3, 0x10, 0xFFFF, 0x1, 0x0},
    {0x49, 0x0, 0x4, 0x10, 0xFFFF, 0x1, 0x0},
    {0xFFFF, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
};

LbBarterSrc lb_barter_src_b1[13] = {
    {0x4B, 0x0, 0x2, 0xC, 0xFFFF, 0x1, 0x0},
    {0xEB, 0x1, 0x1, 0xC, 0xFFFF, 0x0, 0x0},
    {0xEC, 0x1, 0x1, 0xC, 0xFFFF, 0x0, 0x0},
    {0x243, 0x1, 0x2, 0xC, 0xFFFF, 0x0, 0x0},
    {0x1BC, 0x1, 0x2, 0x10, 0xFFFF, 0x0, 0x0},
    {0x20A, 0x1, 0x2, 0x10, 0xFFFF, 0x0, 0x0},
    {0x20D, 0x1, 0x3, 0x10, 0xFFFF, 0x0, 0x0},
    {0x6, 0x0, 0x2, 0x10, 0xFFFF, 0x1, 0x0},
    {0x7, 0x0, 0x3, 0x10, 0xFFFF, 0x1, 0x0},
    {0x8, 0x0, 0x3, 0x15, 0xFFFF, 0x1, 0x0},
    {0x256, 0x1, 0x3, 0x15, 0xFFFF, 0x0, 0x0},
    {0x254, 0x1, 0x4, 0x15, 0xFFFF, 0x0, 0x0},
    {0xFFFF, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
};

LbBarterSrc lb_barter_src_b2[14] = {
    {0xF0, 0x1, 0x2, 0x10, 0xFFFF, 0x0, 0x0},
    {0x9, 0x0, 0x1, 0x10, 0xFFFF, 0x1, 0x0},
    {0xA, 0x0, 0x2, 0x10, 0xFFFF, 0x1, 0x0},
    {0x3, 0x0, 0x2, 0x10, 0x0, 0x1, 0x0},
    {0x4, 0x0, 0x3, 0x10, 0x1, 0x1, 0x0},
    {0x5, 0x0, 0x4, 0x10, 0x2, 0x1, 0x0},
    {0xB, 0x0, 0x2, 0x15, 0xFFFF, 0x1, 0x0},
    {0xC, 0x0, 0x3, 0x15, 0xFFFF, 0x1, 0x0},
    {0x4C, 0x0, 0x3, 0x15, 0xFFFF, 0x1, 0x0},
    {0x216, 0x1, 0x4, 0x15, 0xFFFF, 0x0, 0x0},
    {0x219, 0x1, 0x4, 0x15, 0xFFFF, 0x0, 0x0},
    {0x5C, 0x0, 0x4, 0x1A, 0xFFFF, 0x1, 0x0},
    {0xD, 0x0, 0x2, 0x1A, 0xFFFF, 0x1, 0x0},
    {0xFFFF, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
};

LbBarterSrc* lb_barter_src_a[3] = {
    lb_barter_src_a0,
    lb_barter_src_a1,
    lb_barter_src_a2,
};

LbBarterSrc* lb_barter_src_b[3] = {
    lb_barter_src_b0,
    lb_barter_src_b1,
    lb_barter_src_b2,
};

/* The trade screen's `.sdata` tables, after their users in retail order: the price rate of each rate class (percent),
 * the two rate-class weight tables the mood picks between, the mood weights, the whale event's absence ranges and the
 * two weight tables' list.  Retail keeps them in `.sdata` yet addresses each one absolutely (`lis`/`addi`), the
 * form an explicit section placement gives (see DATA). */
__declspec(section ".sdata") u8 lb_barter_rate_pct[3] = {80, 100, 120};
__declspec(section ".sdata") u8 lb_barter_rate_weights_a[3] = {10, 80, 10};
__declspec(section ".sdata") u8 lb_barter_rate_weights_b[3] = {30, 60, 10};
__declspec(section ".sdata") u8 lb_barter_mood_weights[2] = {70, 30};
__declspec(section ".sdata") u8 lb_kujira_stay_ranges[6] = {4, 6, 5, 8, 6, 10};
__declspec(section ".sdata") u8* lb_barter_rate_weight_tbls[2] = {lb_barter_rate_weights_a, lb_barter_rate_weights_b};

} /* extern "C" */
