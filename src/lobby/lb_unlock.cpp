/* lobby/lb_unlock.cpp - the lobby progress/unlock predicates: the progress-entry unlock, the unlock-condition id
 *   tables and their walks, the world mode/upgrade/event getters, the NPC appearance check and the pig dress refresh.
 * RANGE. .text 0x802FAFC8-0x802FBA94 (19 functions); extab 0x800156C4-0x8001572C, extabindex 0x8003408C-0x80034128,
 *   .data 0x805D8BA0-0x805D8FF8 (the two id tables, then the three switch tables), .sdata 0x80792948-0x80792A18 (the
 *   required-flag lists).  Seams: the screen-filter effect before it is `ef/eft036.cpp` (0x802FA804-0x802FAFC8; it
 *   reaches none of this unit's data and this unit none of its); `ef/eft038.cpp` follows after the `.data` 4-byte fill
 *   at 0x805D8FF4.
 * FLAGS. `cflags_lobby` and file-scope `#pragma peephole off`: retail keeps `slwi` after `clrlwi` and `srwi` + `clrlwi`
 *   apart where the pass folds them into one `rlwinm` (`lb_unlock_cond_tbl0_ck`, `lb_progress_flag_b8_ck`).
 * NAMES. No `__FILE__` string and no runtime-dump name covers the range (`LbCheckKujiraEvent__Fv` is the one real
 *   name); the file is `lb_unlock`, the owner's name (2026-12-30).  Every other name is a GUESS from the body and
 *   its callers: lb_unlock_cond_*, lb_progress_unlock, lb_npc_appear_ck, lb_unlock_rank_get, lb_world_mode_get,
 *   lb_world_upgrade_get, lb_event_*, lb_pig_dress_refresh; the data rows lb_unlock_cond_tbl0/1 and
 *   lb_unlock_cond_req_<id> (the progress flags unlock id <id> requires).
 * DATA. The `.sdata` lists and the two id tables are defined in retail order above their users (no hoisted base
 *   appears: every function scores 100 % with data pooling on).
 * RESIDUALS. None.
 * SHAPES. The six id-table predicates take a `u32` and narrow it in a temporary.  `light_point_scale_set` takes its
 *   float before the flag byte, and the two `lb_npc_talk_ok_*` results are compared unsigned.
 */
#include "types.h"
#include "lobby/lb_unlock.h"
#include "lobby/lb_barter.h" /* lb_kujira_work_reset, kujira_event_over_ck */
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

#pragma peephole off

extern "C" {

/* The progress flags each unlock id requires (`lb_unlock_cond_tbl0_ck`/`lb_unlock_cond_tbl1_ck`), `.sdata` lists ended
 * by 0xFFFF, then the two id tables that point at them (ids 0..27 and 28..40, the last of each a hole). */
u16 lb_unlock_cond_req_00[] = {0xFFFF};
u16 lb_unlock_cond_req_01[] = {0x13, 0xFFFF};
u16 lb_unlock_cond_req_02[] = {0x67, 0xFFFF};
u16 lb_unlock_cond_req_03[] = {0x15, 0xFFFF};
u16 lb_unlock_cond_req_04[] = {0x16, 0xFFFF};
u16 lb_unlock_cond_req_05[] = {0x17, 0xFFFF};
u16 lb_unlock_cond_req_06[] = {0x18, 0xFFFF};
u16 lb_unlock_cond_req_07[] = {0x1B, 0xFFFF};
u16 lb_unlock_cond_req_08[] = {0x24, 0xFFFF};
u16 lb_unlock_cond_req_09[] = {0x1C, 0xFFFF};
u16 lb_unlock_cond_req_10[] = {0x1D, 0xFFFF};
u16 lb_unlock_cond_req_11[] = {0x1E, 0xFFFF};
u16 lb_unlock_cond_req_12[] = {0x1F, 0xFFFF};
u16 lb_unlock_cond_req_13[] = {0x20, 0xFFFF};
u16 lb_unlock_cond_req_14[] = {0x21, 0xFFFF};
u16 lb_unlock_cond_req_15[] = {0x22, 0xFFFF};
u16 lb_unlock_cond_req_16[] = {0x23, 0xFFFF};
u16 lb_unlock_cond_req_17[] = {0x25, 0xFFFF};
u16 lb_unlock_cond_req_18[] = {0x26, 0xFFFF};
u16 lb_unlock_cond_req_19[] = {0x27, 0xFFFF};
u16 lb_unlock_cond_req_20[] = {0x28, 0xFFFF};
u16 lb_unlock_cond_req_21[] = {0x29, 0xFFFF};
u16 lb_unlock_cond_req_22[] = {0x2A, 0xFFFF};
u16 lb_unlock_cond_req_23[] = {0x2B, 0x2C, 0x58, 0xFFFF};
u16 lb_unlock_cond_req_24[] = {0x2D, 0x2E, 0xFFFF};
u16 lb_unlock_cond_req_25[] = {0x30, 0xFFFF};
u16 lb_unlock_cond_req_26[] = {0x31, 0xFFFF};
u16 lb_unlock_cond_req_28[] = {0xFFFF};
u16 lb_unlock_cond_req_29[] = {0xA2, 0xFFFF};
u16 lb_unlock_cond_req_30[] = {0x3C, 0x33, 0xFFFF};
u16 lb_unlock_cond_req_31[] = {0x3D, 0x1CC, 0xFFFF};
u16 lb_unlock_cond_req_32[] = {0x3E, 0x34, 0xFFFF};
u16 lb_unlock_cond_req_33[] = {0x3F, 0x1CD, 0xFFFF};
u16 lb_unlock_cond_req_34[] = {0x40, 0x35, 0xFFFF};
u16 lb_unlock_cond_req_35[] = {0x41, 0x1CE, 0xFFFF};
u16 lb_unlock_cond_req_36[] = {0x42, 0x36, 0xFFFF};
u16 lb_unlock_cond_req_37[] = {0x43, 0x1CF, 0xFFFF};
u16 lb_unlock_cond_req_38[] = {0x44, 0x37, 0xFFFF};
u16 lb_unlock_cond_req_39[] = {0x45, 0x1D0, 0xFFFF};

u16* lb_unlock_cond_tbl0[28] = {
    lb_unlock_cond_req_00, lb_unlock_cond_req_01, lb_unlock_cond_req_02, lb_unlock_cond_req_03,
    lb_unlock_cond_req_04, lb_unlock_cond_req_05, lb_unlock_cond_req_06, lb_unlock_cond_req_07,
    lb_unlock_cond_req_08, lb_unlock_cond_req_09, lb_unlock_cond_req_10, lb_unlock_cond_req_11,
    lb_unlock_cond_req_12, lb_unlock_cond_req_13, lb_unlock_cond_req_14, lb_unlock_cond_req_15,
    lb_unlock_cond_req_16, lb_unlock_cond_req_17, lb_unlock_cond_req_18, lb_unlock_cond_req_19,
    lb_unlock_cond_req_20, lb_unlock_cond_req_21, lb_unlock_cond_req_22, lb_unlock_cond_req_23,
    lb_unlock_cond_req_24, lb_unlock_cond_req_25, lb_unlock_cond_req_26, NULL,
};

u16* lb_unlock_cond_tbl1[13] = {
    lb_unlock_cond_req_28, lb_unlock_cond_req_29, lb_unlock_cond_req_30, lb_unlock_cond_req_31,
    lb_unlock_cond_req_32, lb_unlock_cond_req_33, lb_unlock_cond_req_34, lb_unlock_cond_req_35,
    lb_unlock_cond_req_36, lb_unlock_cond_req_37, lb_unlock_cond_req_38, lb_unlock_cond_req_39,
    NULL,
};

/* Marks progress entry `id` reached once and applies what it unlocks: the village scene mode, the village/farm/ship
 * levels, the kitchen pair records, the trade ship and the online profile. */
void lb_progress_unlock(s32 id) {
    char text[0x80];
    s8* name;

    if (userdata_progress_flag_ck(id) == 1) {
        return;
    }
    userdata_progress_flag_set(id);
    switch (id) {
    case 0x31:
        lobby_world_block->mode_0x3E01 = 9;
        break;
    case 0x29:
        lobby_world_block->mode_0x3E01 = 5;
        lb_entry_changed_clr();
        break;
    case 0x28:
        lobby_world_block->mode_0x3E01 = 4;
        lb_entry_changed_clr();
        memset(lobby_world_block->kitchen_pairs_0x516C, 0, 0x14);
        break;
    case 0x26:
        if (lobby_world_block->village_rank_0x3E02 < 3) {
            lobby_world_block->village_rank_0x3E02 = 3;
        }
        break;
    case 0x23:
        lb_kujira_bit_set(2);
        memset(lobby_world_block->kitchen_pairs_0x516C, 0, 0x14);
        break;
    case 0x21:
        if (lobby_world_block->village_rank_0x3E02 < 2) {
            lobby_world_block->village_rank_0x3E02 = 2;
        }
        break;
    case 0x1F:
        lobby_world_block->mode_0x3E01 = 3;
        lb_kujira_bit_set(1);
        break;
    case 0x1C:
        lobby_world_block->mode_0x3E01 = 2;
        lb_kujira_work_reset();
        break;
    case 0x24:
        lb_progress_unlock(0x1A);
        break;
    case 0x17:
        lb_ship_open();
        break;
    case 0x67:
        lb_param_w.hunt_option_0x0A = 1;
        break;
    case 0x4D:
        if (lobby_world_block->grade_0x4654[1] < 2) {
            lobby_world_block->grade_0x4654[1] = 2;
        }
        break;
    case 0x4E:
        if (lobby_world_block->grade_0x4654[1] < 3) {
            lobby_world_block->grade_0x4654[1] = 3;
        }
        break;
    case 0x51:
        if (lobby_world_block->grade_0x4654[3] < 1) {
            lobby_world_block->grade_0x4654[3] = 1;
        }
        break;
    case 0x52:
        if (lobby_world_block->grade_0x4654[3] < 2) {
            lobby_world_block->grade_0x4654[3] = 2;
        }
        break;
    case 0x53:
        if (lobby_world_block->grade_0x4654[3] < 3) {
            lobby_world_block->grade_0x4654[3] = 3;
        }
        break;
    case 0x4F:
        if (lobby_world_block->grade_0x4654[0] < 2) {
            lobby_world_block->grade_0x4654[0] = 2;
        }
        break;
    case 0x50:
        if (lobby_world_block->grade_0x4654[0] < 3) {
            lobby_world_block->grade_0x4654[0] = 3;
        }
        break;
    case 0x54:
        if (lobby_world_block->grade_0x4654[2] < 1) {
            lobby_world_block->grade_0x4654[2] = 1;
        }
        break;
    case 0x55:
        if (lobby_world_block->grade_0x4654[2] < 2) {
            lobby_world_block->grade_0x4654[2] = 2;
        }
        break;
    case 0x56:
        if (lobby_world_block->grade_0x4654[2] < 3) {
            lobby_world_block->grade_0x4654[2] = 3;
        }
        break;
    case 0x1A:
        lobby_world_block->mode_0x3E01 = 1;
        if (lobby_world_block->village_rank_0x3E02 < 1) {
            lobby_world_block->village_rank_0x3E02 = 1;
        }
        break;
    case 0x5D:
        if (lobby_world_block->ships_0x4670 < 2) {
            lobby_world_block->ships_0x4670 = 2;
        }
        break;
    case 0x5E:
        if (lobby_world_block->ships_0x4670 < 3) {
            lobby_world_block->ships_0x4670 = 3;
        }
        break;
    case 0x03:
        if (lobby_world_block->level_0x3F3A < 2) {
            lobby_world_block->level_0x3F3A = 2;
        }
        break;
    case 0x00:
        if (lobby_world_block->level_0x3F3A < 1) {
            lobby_world_block->level_0x3F3A = 1;
        }
        break;
    case 0x04:
        if (lobby_world_block->level_0x3F46 < 2) {
            lobby_world_block->level_0x3F46 = 2;
        }
        break;
    case 0x01:
        if (lobby_world_block->level_0x3F46 < 1) {
            lobby_world_block->level_0x3F46 = 1;
        }
        break;
    case 0x05:
        if (lobby_world_block->level_0x3F52 < 2) {
            lobby_world_block->level_0x3F52 = 2;
        }
        break;
    case 0x02:
        if (lobby_world_block->level_0x3F52 < 1) {
            lobby_world_block->level_0x3F52 = 1;
        }
        break;
    case 0x59:
        name = get_player_name_str(3);
        sprintf(text, (const char*)LbStr(0, 0x200), name);
        hud_msg_push(0, text);
        break;
    case 0xA2:
        userdata_online_first_set();
        lobby_net_profile_part1_send(lobby_world_block);
        break;
    case 0x3D:
        memset(lobby_world_block->kitchen_pairs_0x525C, 0, 0x14);
        break;
    case 0x3F:
        memset(lobby_world_block->kitchen_pairs_0x525C, 0, 0x14);
        break;
    }
}

/* Walks the id table for ids 0..27 and reports whether every entry it points at is accepted by the
 * `0x8004D27C` predicate; ids above 27 and table holes answer 0, and the 0xFFFF terminator answers 1. */
u32 lb_unlock_cond_tbl0_ck(u32 raw) {
    u16 id = (u16)raw;
    u16* entry;

    if (id > 27) {
        return 0;
    }
    entry = lb_unlock_cond_tbl0[id];
    if (entry == NULL) {
        return 0;
    }
    while (*entry != 0xFFFF) {
        if (userdata_progress_flag_ck(*entry) == 0) {
            return 0;
        }
        entry++;
    }
    return 1;
}

/* The same walk for the second id table, which covers ids 28..39; the table is indexed from its own
 * base, so the id is rebased by 28. */
u32 lb_unlock_cond_tbl1_ck(u32 raw) {
    u16 id = (u16)raw;
    u16* entry;

    if (id <= 27) {
        return 0;
    }
    entry = lb_unlock_cond_tbl1[id - 28];
    if (entry == NULL) {
        return 0;
    }
    while (*entry != 0xFFFF) {
        if (userdata_progress_flag_ck(*entry) == 0) {
            return 0;
        }
        entry++;
    }
    return 1;
}

/* Dispatches an id to the table that covers it: 0xFFFF (the empty id) and id 0 answer directly, ids
 * 28 and above go to the second table, the rest to the first. */
u32 lb_unlock_cond_ck(u32 raw) {
    u16 id = (u16)raw;

    if (id == 0xFFFF) {
        return 0;
    }
    if (id == 0) {
        return 1;
    }
    if (id >= 28) {
        return lb_unlock_cond_tbl1_ck(id);
    }
    return lb_unlock_cond_tbl0_ck(id);
}

/* Whether `id` and `id + 1` together form the run boundary the caller is looking for: `id` accepted
 * and the next id rejected. */
u32 lb_unlock_cond_last_ck(u16 id) {
    if (lb_unlock_cond_ck((u16)id) == 1 && lb_unlock_cond_ck((u16)(id + 1)) == 0) {
        return 1;
    }
    return 0;
}

/* Returns the first id of the requested table that `lb_unlock_cond_ck` accepts: ids 27 downwards for kind 0
 * and 39 down to 28 for kind 1; any other kind answers 0. */
u16 lb_unlock_cond_top_get(u32 raw) {
    u16 id;

    switch ((u8)raw) {
    case 0:
        for (id = 27; id >= 0; id--) {
            if (lb_unlock_cond_ck(id) != 0) {
                return id;
            }
        }
        break;
    case 1:
        for (id = 39; id >= 28; id--) {
            if (lb_unlock_cond_ck(id) != 0) {
                return id;
            }
        }
        break;
    default:
        return 0;
    }
    return 0;
}

/* The mode byte of the block `lobby_world_block` points at, +0x3E01. */
u8 lb_world_mode_get(void) {
    return lobby_world_block->mode_0x3E01;
}

/* The lobby work block's scene byte at +0x003. */
u8 lb_event_kind_get(void) {
    return lobby_w.field_0x003;
}

/* Whether the NPC of `kind` is placed on the current map: in the online lobby by its kind and the whale event, in
 * the village by the unlock conditions, the farm plots, the ship count and the NPCs' own talk checks. */
u32 lb_npc_appear_ck(u8 kind) {
    u8 slot;

    if (game_ready_ck() == 1) {
        switch (kind) {
        case 0x1B:
        case 0x1C:
        case 0x1D:
        case 0x26:
        case 0x27:
        case 0x28:
        case 0x29:
        case 0x2A:
        case 0x2B:
        case 0x30:
        case 0x31:
        case 0x32:
        case 0x33:
        case 0x38:
        case 0x39:
        case 0x3A:
        case 0x3B:
        case 0x3C:
        case 0x3D:
        case 0x3E:
        case 0x3F:
        case 0x40:
        case 0x41:
        case 0x42:
        case 0x47:
        case 0x48:
            return 1;
        case 0x1E:
        case 0x1F:
        case 0x20:
        case 0x21:
        case 0x22:
        case 0x23:
        case 0x2C:
        case 0x35:
        case 0x36:
        case 0x44:
        case 0x45:
        case 0x46:
            if (LbCheckKujiraEvent() == 0) {
                return 1;
            }
            break;
        case 0x24:
        case 0x25:
        case 0x34:
        case 0x37:
            if (LbCheckKujiraEvent() == 1) {
                return 1;
            }
            break;
        case 0x49:
            if ((u32)lb_npc_talk_ok_npc73(kind) == 1) {
                return 1;
            }
            break;
        }
    } else {
        switch (kind) {
        case 2:
        case 3:
        case 5:
        case 6:
        case 7:
        case 8:
        case 14:
        case 15:
        case 16:
        case 19:
        case 25:
            return 1;
        case 1:
            if (lb_unlock_cond_ck(12) == 1) {
                return lb_unlock_cond_last_ck(20) != 1;
            }
            break;
        case 4:
            if (lb_unlock_cond_ck(1) == 1) {
                return 1;
            }
            break;
        case 9:
            if (kujira_event_over_ck() == 1) {
                return 1;
            }
            break;
        case 10:
        case 11:
        case 12:
            if (lb_unlock_cond_ck(7) == 1 && userdata_progress_flag_ck(0x1A) != 0) {
                switch (kind) {
                case 10:
                    slot = 0;
                    break;
                case 11:
                    slot = 1;
                    break;
                case 12:
                    slot = 2;
                    break;
                }
                if (slot + 1 > lb_world_submode_get() || lb_part_slot_open_ck(slot) == 1) {
                    return 1;
                }
            }
            break;
        case 13:
            if (lb_unlock_cond_ck(9) == 1) {
                return 1;
            }
            break;
        case 17:
            if (lb_unlock_cond_ck(9) == 1 && kujira_event_over_ck() == 1) {
                return 1;
            }
            break;
        case 20:
            if (lobby_world_block->ships_0x4670 >= 1) {
                return 1;
            }
            break;
        case 21:
            if (lobby_world_block->ships_0x4670 >= 2) {
                return 1;
            }
            break;
        case 22:
            if (lobby_world_block->ships_0x4670 >= 3) {
                return 1;
            }
            break;
        case 23:
            if ((u32)lb_npc_talk_ok_npc23(kind) == 1) {
                return 1;
            }
            break;
        }
    }
    return 0;
}

/* The village rank the unlock table has reached: 0 once id 6 is accepted, otherwise 1..4 from the top accepted id. */
u8 lb_unlock_rank_get(void) {
    if (lb_unlock_cond_ck(6) == 0) {
        switch (lb_unlock_cond_top_get(0)) {
        case 0:
        case 1:
            return 1;
        case 2:
        case 3:
            return 2;
        case 4:
            return 3;
        case 5:
            return 4;
        }
    }
    return 0;
}

/* Whether the lobby currently stands in id 5's area. */
u8 lb_unlock_cond5_get(void) {
    return lb_unlock_cond_ck(5);
}

/* A per-kind state byte of the block `lobby_world_block` points at, +0x4654. */
u8 lb_world_upgrade_get(u32 raw) {
    return lobby_world_block->states_0x4654[(u8)raw];
}

/* Whether id 22 is accepted and the 0x58 event flag is up. */
u32 lb_unlock_cond22_flag_ck(void) {
    if (lb_unlock_cond_ck(22) == 1 && userdata_progress_flag_ck(0x58) == 1) {
        return 1;
    }
    return 0;
}

/* Whether the 0xB8 event flag is up. */
u8 lb_progress_flag_b8_ck(void) {
    return userdata_progress_flag_ck(0xB8) == 1;
}

/* The lobby's "new area reached" gate: id 0's boundary, or id 20's boundary with mode 4 selected. */
u32 lb_event_state_ck(void) {
    if (lb_unlock_cond_last_ck(0) != 0) {
        return 1;
    }
    if (lb_unlock_cond_last_ck(20) != 0) {
        if ((u8)lb_world_mode_get() == 4) {
            return 1;
        }
    }
    return 0;
}

} /* extern "C" */

/* Whether the whale event is up; outside the block above because the map spells it mangled (C++ linkage, rule 9). */
u32 LbCheckKujiraEvent(void) {
    return lobby_w.kujira_0x15F == 1;
}

extern "C" {

/* The second event gate byte of the lobby work block, +0x161. */
u32 lb_event_gate2_ck(void) {
    return lobby_w.field_0x161 == 1;
}

/* Re-dresses the lobby NPCs with the village scene mode forced to 8 and the lobby's dress byte at 2, then restores
 * the mode to 0xFF. */
void lb_pig_dress_refresh(void) {
    lobby_world_block->mode_0x3E01 = 8;
    lobby_w.field_0x079 = 2;
    lb_npc_dress_refresh_all();
    stage_area_objects_refresh();
    lobby_world_block->mode_0x3E01 = 0xFF;
}

/* Whether id 5 is accepted. */
u8 lb_unlock_cond5_on_ck(void) {
    return lb_unlock_cond_ck(5) == 1;
}

} /* extern "C" */
