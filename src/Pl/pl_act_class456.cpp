/*
 * Pl/pl_act_class456.cpp - the player act-state handlers of `_PLW::field_0x002` classes 4-6 (the guns: the act-group
 *   phase test, the guard-row latch, the attack set, melee, reload, ready, fire and crouch-fire acts and their
 *   alternate-form twins) and their dispatcher `pl_weapon456_act_dispatch`.
 * RANGE. .text 0x80287244-0x80288B98 (16 functions); .data 0x805CB060-0x805CBBE0, .sdata 0x80792190-0x807921A8,
 *   .sdata2 0x8079A228-0x8079A270, extab 0x80012F8C-0x80012FF4, extabindex 0x800305D0-0x8003066C.  The unit is
 *   Matching.
 *   Left seam 0x80287244 (see `Pl/pl_act_class2.cpp`).  Right seam 0x80288B98, after `pl_weapon456_act_dispatch`: the
 *   `.data` run (the hit ids and table, `pl_act4_phase_ck`'s jump table at +0x84, the fire and melee tables, the
 *   dispatcher's jump table at +0x234 and the guard scan rows) ends at 0x805CBBE0 where the class-7 hit ids begin, and
 *   the `.sdata2` run ends at 0x8079A270 where `Pl/pl_motion.cpp`'s pool starts with 0.0f again.
 * FLAGS. The library's `cflags_pl`; the unit is under `#pragma optimization_level 4` (its switches test case ranges
 *   with `subi`+`cmplwi`, playbook 108).  `pl_weapon456_act_fire` uses scoped `opt_propagation off` and
 *   `opt_common_subs off`: the latter leaves the shell table load after the float argument (playbooks 178 and 208),
 *   with the float before the table in the callback declaration; the act-step snapshot preserves dispatch and the
 *   byte stride stays live in r24 across the paired motion calls; a separate rapid-shot index puts the masked index
 *   in r4 (all 0x77C instruction bytes and 84 relocations verified, the float pool values included).
 * NAMES. No `__FILE__` string covers the range; the file is named from what the code does after
 *   `Pl/pl_act_class3.cpp`.  GUESS (from each body, its dispatcher case and its callers): every `pl_weapon456_*`,
 *   `pl_act4_phase_ck` (registry), `pl_scan_rows_id252_ck`, `pl_gun_guard_row_latch`, the data rows `pl_weapon456_*`
 *   and the types `PlGunFireMotion`, `GunAmmoEntry`, `PlPhysicsMuzzle`; registry names (GUESS) for the foreign callees
 *   `pl_aim_motion_set`, `pl_gun_reload_tier_get`, `pl_gun_ammo_entry_get`, `pl_act_state_enter_aim`,
 *   `pl_gun_shot_se_req`, `pl_gun_empty_se_req`, `pl_camera_lock_clear`, `pl_motion_stick_move`, `eft042_set`.
 *   GUESS (data): `pl_weapon456_hit_params` (0x805CB060, the block `pl_weapon456_hit_ids` names) and the nine fire
 *   step tables `pl_weapon456_fire_steps_5_N`/`_6_N`/`pl_weapon456_alt_fire_steps_N` (0x805CB3E8-0x805CB748, named
 *   after the fire step lists that hold them).
 * DATA. Every `.data`/`.sdata` table is defined here in retail order (byte-identical, relocations included): the hit
 *   block, table and `.sdata` id list before `pl_act4_phase_ck` (its jump table follows them), the fire motions, fire
 *   step lists, crouch frames and act lists before the dispatcher (its jump table follows them), the melee and fire
 *   step tables and the guard scan rows `Pl/pl_act_step.cpp` reads at the foot; `config.yml` blocks dtk's false
 *   pointer relocations over 0x805CB2C4-0x805CBBE0.  `pl_scan_rows_guard_a` is written as 231 halfwords (playbook
 *   146): retail's object starts 4-aligned at 0x805CB894 and a 0x1D0-byte object would be 8-aligned.
 * RESIDUALS. Every row is written.
 *  - `pl_gun_reload_tier_get` is declared returning `u8` (its leaf header): the callers store the result with a raw
 *    `stb r3` and extend it before a compare, while `Pl/pl_act.cpp` defines it returning `s32`.
 * SHAPES. The `.sdata` id lists are sized extern arrays (an unsized one gives `lis`/`addi`, the target `@sda21`).
 */


#include "types.h"
#include "pl.h"
#include "Pl/fn_802693C4.h"
#include "Pl/pl_act_class456.h"
#include "Pl/pl_act.h"
#include "Pl/Pl_master_ck.h"
#include "Pl/pl_skill.h"
#include "unsplit/Pl.h"
#include "MSL/mathf.h"
#include "Pl/pl_act_gauge_gate.h"
#include "Pl/pl_act_hold_notify.h"
#include "Pl/pl_act4_phase_ck.h"
#include "Pl/pl_act_guard_gauge_adjust.h"
#include "Pl/pl_atk_act_flag_set.h"
#include "Pl/pl_hit_result_best_get.h"
#include "Pl/pl_now_area_ck.h"
#include "Pl/pl_stick_dir_ck.h"
#include "camera/camera_main.h"
#include "ef/eft029_fx.h"
#include "mh3_pad.h"
#include "sound/fn_800D7F54.h"
#include "stage/shell_set_func_ptr.h"
#include "Pl/pl_camera_lock_clear.h"
#include "Pl/pl_aim_motion_set.h"
#include "Pl/pl_gun_reload_tier_get.h"
#include "Pl/pl_gun_ammo_entry_get.h"
#include "Pl/pl_act_state_enter_aim.h"
#include "Pl/pl_motion_stick_move.h"
#include "Pl/pl_weapon_alt_form_ck.h"
#include "Pl/pl_item_slot_item_get.h"
#include "Pl/pl_item_add.h"
#include "menu/eft043_set.h"
#include "sound/pl_gun_shot_se_req.h"
#include "sound/pl_gun_empty_se_req.h"
#include "ef/eft042_set.h"
#include "ef/cp_vector.h"
#include "camera/camera_pl_quake2_req.h"

extern "C" {

/* One gun-ammo record `pl_gun_ammo_entry_get` hands back (fields read by the fire act only). size: 0x4 (approximation:
 * the fire act reads +0x01-+0x03) */
typedef struct GunAmmoEntry {
    /* +0x00 */ u8 ammo_0x00;    /* the ammo kind the record is looked up by */
    /* +0x01 */ u8 shots_0x01;   /* shots per trigger: the rapid-fire count is this minus one */
    /* +0x02 */ u8 power_0x02;   /* the shell's scale in percent */
    /* +0x03 */ u8 reload_0x03;  /* 1-4: picks the chained shot's frame and motion row */
} GunAmmoEntry;

/* The actor's physics block as the fire act reads it: the muzzle position the empty-magazine sound plays at.
 * size: 0xA24 (approximation: only +0xA18 is read) */
typedef struct PlPhysicsMuzzle {
    /* +0x000 */ u8 pad_0x000[0xA18];
    /* +0xA18 */ nw4r::math::VEC3 muzzle_pos_0xA18;
} PlPhysicsMuzzle;

#pragma optimization_level 4

/* The hit parameters, the hit table and the `.sdata` list naming the parameter block. */
u32 pl_weapon456_hit_params[20] = {
    0x000B000B, 0x00010000, 0x00000000, 0x42A00000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x42700000,
    0xFFFF0000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon456_hit_table[13] = {
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x0000001A, 0x00040002, 0x0100001E, 0x00020000, 0x00000109, 0x00000005,
    0x00000000
};

u32* pl_weapon456_hit_ids[1] = {pl_weapon456_hit_params};

/* 1 when the actor is in act group 4 at one of the acts of `phase` (0: acts 19/21/42/44/46/48, 1: acts 20/22/43/45/47/49);
 * always 0 while the item page owns the screen. */
u32 pl_act4_phase_ck(_PLW* self, s32 phase)
{
    if (pl_item_page2_ck(self) == 0) {
        return 0;
    }
    if (self->field_0x00A == 4) {
        switch (self->act_no) {
        case 19:
        case 21:
        case 42:
        case 44:
        case 46:
        case 48:
            if (phase == 0) {
                return 1;
            }
            break;
        case 20:
        case 22:
        case 43:
        case 45:
        case 47:
        case 49:
            if (phase == 1) {
                return 1;
            }
            break;
        }
    }
    return 0;
}

/* Latches +0x276 while a magazine is loaded and the actor's scan rows hold the id-252 guard row. */
void pl_gun_guard_row_latch(_PLW* self)
{
    if (self->field_0x269 != 0 && pl_scan_rows_id252_ck(self) == 1) {
        self->field_0x276 = 1;
    }
}

/* One 22-byte row of the actor's scan table (`_PLW`+0x318, the table `pl_act_step.cpp` walks): the mode
 * byte ends the scan at 0xFF. size: 0x16 */
typedef struct ShellScanRow {
    /* +0x00 */ u8 mode;         /* 0xFF terminates the scan; the low 7 bits are the row's kind */
    /* +0x01 */ u8 pad_0x01[0x1];
    /* +0x02 */ u16 id;           /* 252 marks the row the scan looks for */
    /* +0x04 */ u8 pad_0x04[0x12];
} ShellScanRow;

/* Scans the actor's 22-byte row table for a kind-4 row carrying id 252, stopping at the 0xFF mode
 * byte; the table is only walked while the actor's scan byte is not held off. */
u32 pl_scan_rows_id252_ck(_PLW* self)
{
    ShellScanRow* row = (ShellScanRow*)self->field_0x318;

    if (row == 0 || self->field_0x313 > 0) {
        return 0;
    }
    while (row->mode != 0xFF) {
        if ((row->mode & ~0x80) == 4 && (s32)row->id == 252) {
            return 1;
        }
        row++;
    }
    return 0;
}

/* Builds the actor's weapon-4/5/6 attack entry from an attack value, the caller's kind picking the flag bits. */
void pl_weapon456_attack_set(_PLW* self, s16 value, u8 kind)
{
    if (kind != 0) {
        pl_hit_attack_build(self, &self->hit_0x484, (u8*)pl_weapon456_hit_table, (u16)value, (s32*)pl_weapon456_hit_ids, 4);
    } else {
        pl_hit_attack_build(self, &self->hit_0x484, (u8*)pl_weapon456_hit_table, (u16)value, (s32*)pl_weapon456_hit_ids, 7);
    }
}

/* The gunner's melee bash: motion 0x459 with attack 1 and the weapon class's step table; back to the idle slot when
 * the motion ends. */
void pl_weapon456_act_melee(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        pl_camera_lock_clear(self);
        Pl_act_set_motion(self, 0, 1, 0);
        switch (self->field_0x002) {
        case 4:
            Pl_act_set_step_table(self, (u32)pl_weapon456_steps_melee_4, 0);
            break;
        case 5:
            Pl_act_set_step_table(self, (u32)pl_weapon456_steps_melee_5, 0);
            break;
        case 6:
            Pl_act_set_step_table(self, (u32)pl_weapon456_steps_melee_6, 0);
            break;
        }
        Pl_chr_set_attr_default(self, 0x459, 4, 0);
        pl_weapon456_attack_set(self, 1, 1);
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 0, 0, 0);
        }
        break;
    }
}

/* The gunner's reload: motion 0x450 with the aim pair 0x45A/0x45B, the magazine refilled up to the loaded count
 * and the motion speed set by the reload tier; back to the aim state when it ends. */
void pl_weapon456_act_reload(_PLW* self)
{
    if (self->camera_lock_0x5E5 != 0) {
        self->camera_lock_0x5E5 = 5;
    }
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 0, 0, 0);
        Pl_chr_set_attr_default(self, 0x450, 0, 0);
        pl_aim_motion_set(self, 0x45A, 0x45B);
        self->field_0x269 = self->ammo_capacity_0x26A;
        if (self->magazine_0x270 < self->ammo_capacity_0x26A) {
            self->field_0x269 = self->magazine_0x270;
        }
        switch (pl_gun_reload_tier_get(self, self->held_item_kind_0x26C)) {
        case 0:
            self->field_0x354 = 1.25f;
            break;
        default:
            self->field_0x354 = 1.0f;
            break;
        case 2:
            self->field_0x354 = 0.75f;
            break;
        }
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            pl_act_state_enter_aim(self, 0, 0, 0, 0x406, 0x407);
        }
        break;
    }
}

/* The gunner's load-and-reload: a load motion picked by the weapon class and form, then the reload of
 * `pl_weapon456_act_reload` at the stored tier; back to the idle slot when it ends. */
void pl_weapon456_act_load_reload(_PLW* self, s32 kind)
{
    if (self->camera_lock_0x5E5 != 0) {
        self->camera_lock_0x5E5 = 5;
    }
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 0, 0, 0);
        self->field_0x18 = 1;
        pl_act_clear_flag5bb(self);
        if (kind == 0) {
            if (pl_weapon_alt_form_ck(self) == 0) {
                Pl_chr_set_attr_default(self, 0x46A, 4, 0);
            } else {
                Pl_chr_set_attr_default(self, 0x46B, 4, 0);
            }
        } else if (self->field_0x002 == 6) {
            if (pl_weapon_alt_form_ck(self) == 0) {
                Pl_chr_set_attr_default(self, 0x46A, 4, 0);
            } else {
                Pl_chr_set_attr_default(self, 0x46C, 4, 0);
            }
        } else if (pl_weapon_alt_form_ck(self) == 0) {
            Pl_chr_set_attr_default(self, 0x46A, 4, 0);
        } else {
            Pl_chr_set_attr_default(self, 0x46B, 4, 0);
        }
        self->field_0x006 = 1;
        self->field_0x269 = self->ammo_capacity_0x26A;
        if (self->magazine_0x270 < self->ammo_capacity_0x26A) {
            self->field_0x269 = self->magazine_0x270;
        }
        self->field_0x006 = pl_gun_reload_tier_get(self, self->held_item_kind_0x26C);
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            Pl_chr_set_attr_default(self, 0x450, 0, 30);
            pl_aim_motion_set(self, 0x45A, 0x45B);
            switch (self->field_0x006) {
            case 0:
                self->field_0x354 = 1.25f;
                break;
            default:
                self->field_0x354 = 1.0f;
                break;
            case 2:
                self->field_0x354 = 0.75f;
                break;
            }
        }
        break;
    case 2:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 0, 0, 0);
        }
        break;
    }
}

/* The gunner's ready motion (0x458) with the aim pair 0x45C/0x45D; back to the aim state when it ends. */
void pl_weapon456_act_ready(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 0, 0, 0);
        Pl_chr_set_attr_default(self, 0x458, 0, 0);
        pl_aim_motion_set(self, 0x45C, 0x45D);
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            pl_act_state_enter_aim(self, 0, 0, 0, 0x406, 0x407);
        }
        break;
    }
}

/* Plays the shot sound of the actor's current fire motion (shot 0/1/2 by motion, both forms) at the gunner
 * position, in the actor's own area only. */
void pl_weapon456_shot_se(_PLW* self, s32 alt)
{
    u32 shot = 0xFF;

    nw4r::math::VEC3 pos;
    if (pl_now_area_ck(self) != 0) {
        switch (Get_motion_no(self)) {
        case 0x451:
        case 0x482:
            shot = 0;
            break;
        case 0x44D:
        case 0x47E:
            shot = 1;
            break;
        case 0x454:
        case 0x485:
            shot = 2;
            break;
        }
        if (shot != 0xFF) {
            Pl_get_gunner_pos(self, &pos, 1);
            pl_gun_shot_se_req(self, &pos, alt, shot);
        }
    }
}

#pragma push
#pragma opt_propagation off
#pragma opt_common_subs off
/* The gunner's fire act: the `index` fire motion of the form's table (or the charge motion for `mode` 1), the shot
 * at frame 4 with its sound, shell, ammo use and empty-magazine sound; rapid shots (+0x007) chain the next motion,
 * and the alternate form's indices 2/5 recoil the actor along its aim. */
void pl_weapon456_act_fire(_PLW* self, s32 index, s32 mode, s32 alt, u8 special)
{
    PlGunFireMotion* rows;
    u32 steps;
    s32 next;
    f32 frame;
    f32 scale;
    GunAmmoEntry* entry;

    steps = 0;
    if (self->camera_lock_0x5E5 != 0) {
        self->camera_lock_0x5E5 = 5;
    }
    rows = (alt == 0) ? pl_weapon456_fire_motions : pl_weapon456_alt_fire_motions;
    // Keep the table row's byte offset across the paired motion calls.
    u8* motion_bytes = reinterpret_cast<u8*>(rows);
    u8 act_step = self->act_step_0x05;
    switch (act_step) {
    case 0:
        self->act_step_0x05++;
        self->field_0x006 = 0;
        if (special == 0) {
            self->field_0x007 = 0;
        } else {
            entry = (GunAmmoEntry*)pl_gun_ammo_entry_get(self, self->held_item_kind_0x26C);
            if (entry == 0) {
                self->field_0x007 = 0;
            } else {
                self->field_0x007 = entry->shots_0x01 - 1;
                if (Pl_Skill_ck(self, 0xCB) == 1) {
                    self->field_0x007++;
                }
            }
        }
        self->field_0x058 = self->field_0x0A8;
        self->param_0x54 = self->field_0x0AC;
        if (alt == 0) {
            Pl_act_set_motion(self, 0, 1, 0);
        } else {
            Pl_act_set_motion(self, 3, 1, 0);
        }
        if (mode == 1) {
            if (alt == 0) {
                Pl_chr_set_attr_default(self, 0x46E, 2, 0);
            } else {
                Pl_chr_set_attr_default(self, 0x4A0, 2, 0);
            }
        } else {
            s32 row_offset = static_cast<s32>(sizeof(*rows)) * index;
            Pl_chr_set_attr_default(self, reinterpret_cast<PlGunFireMotion*>(motion_bytes + row_offset)->motion, 0, 0);
            pl_aim_motion_set(self,
                              reinterpret_cast<PlGunFireMotion*>(motion_bytes + row_offset)->up_motion,
                              reinterpret_cast<PlGunFireMotion*>(motion_bytes + row_offset)->down_motion);
            self->act_step_0x05 = 2;
        }
        if (alt == 0) {
            switch (self->field_0x002) {
            case 5:
                steps = pl_weapon456_fire_steps_5[index];
                break;
            case 6:
                steps = pl_weapon456_fire_steps_6[index];
                break;
            }
        } else if (self->field_0x002 != 4) {
            steps = pl_weapon456_alt_fire_steps[index];
        }
        if (steps != 0 && special == 0) {
            Pl_act_set_step_table(self, steps, 0);
        }
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            s32 row_offset;
            if (mode == 1) {
                row_offset = static_cast<s32>(sizeof(*rows)) * index;
                Pl_chr_set_attr_default(self, reinterpret_cast<PlGunFireMotion*>(motion_bytes + row_offset)->motion, 0, 2);
            } else {
                row_offset = static_cast<s32>(sizeof(*rows)) * index;
                Pl_chr_set_attr_default(self, reinterpret_cast<PlGunFireMotion*>(motion_bytes + row_offset)->motion, 0, 0);
            }
            pl_aim_motion_set(self,
                              reinterpret_cast<PlGunFireMotion*>(motion_bytes + row_offset)->up_motion,
                              reinterpret_cast<PlGunFireMotion*>(motion_bytes + row_offset)->down_motion);
        }
        break;
    case 2:
    case 3:
        if (Pl_frame_check(self, 0, 4.0f, 0.0f) == 1 && self->act_step_0x05 == 2) {
            self->act_step_0x05++;
            pl_act_hold_notify(self, 0);
            camera_pl_quake2_req(self, 1);
            if (special == 0) {
                pl_weapon456_shot_se(self, alt);
                shell_set_func_ptr->method_0x44(self, self->held_item_kind_0x26C, 1.0f, shell_set_func_ptr);
            } else {
                entry = (GunAmmoEntry*)pl_gun_ammo_entry_get(self, self->held_item_kind_0x26C);
                if (entry == 0) {
                    pl_weapon456_shot_se(self, alt);
                    shell_set_func_ptr->method_0x44(self, self->held_item_kind_0x26C, 1.0f, shell_set_func_ptr);
                } else {
                    scale = entry->power_0x02;
                    scale *= 0.01f;
                    pl_weapon456_shot_se(self, alt);
                    shell_set_func_ptr->method_0x44(self, self->held_item_kind_0x26C, scale, shell_set_func_ptr);
                }
            }
            if (self->field_0x006 == 0) {
                self->field_0x006++;
                self->field_0x269--;
                if (Pl_motion_input_ck(1) == 0 && pl_item_slot_item_get(self, self->item_slot_sel) != 0x35) {
                    pl_item_add(self, pl_item_slot_item_get(self, self->item_slot_sel), -1);
                }
                if (self->magazine_0x270 == 0) {
                    self->field_0x269 = 0;
                }
                self->magazine_shown_0x272 = self->magazine_0x270;
                self->capacity_shown_0x275 = self->ammo_capacity_0x26A;
                self->field_0x274 = self->field_0x269;
            }
            if (self->field_0x007 == 0 && self->field_0x269 == 0 && Pl_master_ck(self) == 1 &&
                pl_now_area_ck(self) == 1) {
                pl_gun_empty_se_req(self, &((PlPhysicsMuzzle*)self->physics_0x13C)->muzzle_pos_0xA18);
            }
        }
        if (self->field_0x5E6 == 0 && Pl_frame_check(self, 0, 28.0f, 0.0f) == 1) {
            eft042_set((MHchar*)self, 2);
        }
        if (Pl_motion_end_ck(self) == 1) {
            if (alt == 0) {
                pl_act_state_enter_aim(self, 0, 0, 0, 0x406, 0x407);
            } else {
                pl_act_state_enter_aim(self, 3, 6, 0, 0x438, 0x439);
            }
            break;
        }
        if (alt == 1 && (index == 2 || index == 5)) {
            pl_model_set_state(self, 1);
            if (Pl_frame_check(self, 3, 8.0f, 110.0f) == 1) {
                nw4r::math::VEC3 step;
                nw4r::math::VEC3 pos;
                _CP_VECTOR aim;

                Pl_get_gunner_pos(self, &pos, 0);
                Pl_get_gunner_vec(self, &aim);
                step.x = 0.0f;
                step.y = 0.0f;
                step.z = -10.0f * cosf(6.2831855f * (90.0f * ((pl_rig_get_motion_frame(self) - 8.0f) / 102.0f)) /
                                       360.0f);
                rotVecX(&step, aim.x);
                rotVecY(&step, aim.y);
                self->motion_pos_0x3C += step.x;
                self->motion_pos_0x40 += step.y;
                self->motion_pos_0x44 += step.z;
            }
        }
        if (self->field_0x007 != 0) {
            entry = (GunAmmoEntry*)pl_gun_ammo_entry_get(self, self->held_item_kind_0x26C);
            if (entry == 0) {
                frame = 26.0f;
                next = 2;
            } else {
                switch (entry->reload_0x03) {
                case 1:
                    frame = 26.0f;
                    next = 0;
                    break;
                case 2:
                    frame = 26.0f;
                    next = 1;
                    break;
                case 3:
                    frame = 34.0f;
                    next = 1;
                    break;
                case 4:
                    frame = 26.0f;
                    next = 2;
                    break;
                }
            }
            if (Pl_frame_check(self, 1, frame, 0.0f) == 1) {
                self->act_step_0x05 = 2;
                self->field_0x007--;
                s32 shot_index = (self->field_0x007 != 0) ? 0 : next;
                if (self->field_0x0B6 & 0x8000) {
                    self->field_0x0B6 = (self->field_0x0B6 << 1) | 1;
                } else {
                    self->field_0x0B6 = self->field_0x0B6 << 1;
                }
                s32 row_offset = static_cast<s32>(sizeof(*rows)) * shot_index;
                Pl_chr_set_attr_default(self, reinterpret_cast<PlGunFireMotion*>(motion_bytes + row_offset)->motion, 0, 0);
                pl_aim_motion_set(self,
                                  reinterpret_cast<PlGunFireMotion*>(motion_bytes + row_offset)->up_motion,
                                  reinterpret_cast<PlGunFireMotion*>(motion_bytes + row_offset)->down_motion);
            }
        }
        break;
    }
}
#pragma pop

/* The alternate-form reload: motion 0x481 with the aim pair 0x48B/0x48C, the magazine refilled and the motion speed
 * set by the reload tier; back to the alternate aim state when it ends. */
void pl_weapon456_alt_act_reload(_PLW* self)
{
    if (self->camera_lock_0x5E5 != 0) {
        self->camera_lock_0x5E5 = 5;
    }
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        self->field_0x006 = 1;
        Pl_act_set_motion(self, 3, 0, 0);
        Pl_chr_set_attr_default(self, 0x481, 0, 0);
        pl_aim_motion_set(self, 0x48B, 0x48C);
        self->field_0x269 = self->ammo_capacity_0x26A;
        if (self->magazine_0x270 < self->ammo_capacity_0x26A) {
            self->field_0x269 = self->magazine_0x270;
        }
        switch (pl_gun_reload_tier_get(self, self->held_item_kind_0x26C)) {
        case 0:
            self->field_0x354 = 1.25f;
            break;
        default:
            self->field_0x354 = 1.0f;
            break;
        case 2:
            self->field_0x354 = 0.75f;
            break;
        }
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            pl_act_state_enter_aim(self, 3, 0, 0, 0x438, 0x439);
        }
        break;
    }
}

/* The alternate-form ready motion (0x489) with the aim pair 0x48D/0x48E. */
void pl_weapon456_alt_act_ready(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 3, 0, 0);
        Pl_chr_set_attr_default(self, 0x489, 0, 0);
        pl_aim_motion_set(self, 0x48D, 0x48E);
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            pl_act_state_enter_aim(self, 3, 0, 0, 0x438, 0x439);
        }
        break;
    }
}

/* The alternate-form load-and-reload (`pl_weapon456_act_load_reload` with motions 0x49C-0x49E and 0x481). */
void pl_weapon456_alt_act_load_reload(_PLW* self, s32 kind)
{
    if (self->camera_lock_0x5E5 != 0) {
        self->camera_lock_0x5E5 = 5;
    }
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 3, 0, 0);
        self->field_0x18 = 1;
        if (self->field_0x002 == 6) {
            if (kind == 0) {
                if (pl_weapon_alt_form_ck(self) == 1) {
                    Pl_chr_set_attr_default(self, 0x49D, 4, 0);
                } else {
                    Pl_chr_set_attr_default(self, 0x49C, 4, 0);
                }
            } else if (pl_weapon_alt_form_ck(self) == 1) {
                Pl_chr_set_attr_default(self, 0x49E, 4, 0);
            } else {
                Pl_chr_set_attr_default(self, 0x49C, 4, 0);
            }
        } else if (pl_weapon_alt_form_ck(self) == 1) {
            Pl_chr_set_attr_default(self, 0x49D, 4, 0);
        } else {
            Pl_chr_set_attr_default(self, 0x49C, 4, 0);
        }
        self->field_0x006 = 1;
        self->field_0x269 = self->ammo_capacity_0x26A;
        if (self->magazine_0x270 < self->ammo_capacity_0x26A) {
            self->field_0x269 = self->magazine_0x270;
        }
        self->field_0x006 = pl_gun_reload_tier_get(self, self->held_item_kind_0x26C);
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            Pl_chr_set_attr_default(self, 0x481, 0, 30);
            pl_aim_motion_set(self, 0x48B, 0x48C);
            switch (self->field_0x006) {
            case 0:
                self->field_0x354 = 1.25f;
                break;
            default:
                self->field_0x354 = 1.0f;
                break;
            case 2:
                self->field_0x354 = 0.75f;
                break;
            }
        }
        break;
    case 2:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 3, 0, 0);
        }
        break;
    }
}

/* The alternate-form melee bash: motion 0x48A with attack 1 and the weapon class's step table. */
void pl_weapon456_alt_act_melee(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        pl_camera_lock_clear(self);
        Pl_act_set_motion(self, 3, 1, 0);
        Pl_chr_set_attr_default(self, 0x48A, 4, 0);
        switch (self->field_0x002) {
        case 4:
            Pl_act_set_step_table(self, (u32)pl_weapon456_alt_steps_melee_4, 0);
            break;
        case 5:
        case 6:
            Pl_act_set_step_table(self, (u32)pl_weapon456_alt_steps_melee_56, 0);
            break;
        }
        pl_weapon456_attack_set(self, 1, 1);
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 3, 0, 0);
        }
        break;
    }
}

/* The crouch fire: motion 0x3E9 (form 0) or 0x41A (alternate form) with effect 43 on for five frames, held for the
 * ammo's frame count while the stick steers; then the `index` follow-up act of the form's list. */
void pl_weapon456_act_crouch_fire(_PLW* self, s32 index, s32 alt)
{
    s32 ammo;

    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        self->field_0x36A = 6;
        if (alt == 0) {
            Pl_act_set_motion(self, 0, 1, 0);
            Pl_chr_set_attr_default(self, 0x3E9, 4, 0);
            pl_aim_motion_set(self, 0x406, 0x407);
        } else {
            Pl_act_set_motion(self, 3, 1, 0);
            Pl_chr_set_attr_default(self, 0x41A, 4, 0);
            pl_aim_motion_set(self, 0x438, 0x439);
        }
        eft043_set(self, 1);
        switch (self->held_item_kind_0x26C) {
        default:
            ammo = 0;
            break;
        case 40:
            ammo = 1;
            break;
        case 41:
            ammo = 2;
            break;
        }
        self->field_0x28 = pl_weapon456_crouch_frames[ammo];
        self->field_0x006 = 5;
        self->field_0x058 = self->field_0x0A8;
        self->param_0x54 = self->field_0x0AC;
        break;
    case 1:
        if (self->field_0x006 != 0) {
            if (--self->field_0x006 == 0) {
                eft043_set(self, 0);
            }
        }
        if (Pl_master_ck(self) != 0) {
            if (--self->field_0x28 <= 0) {
                if (alt == 0) {
                    pl_act_enter_raw(self, 4, pl_weapon456_crouch_acts[index], 5);
                } else {
                    pl_act_enter_raw(self, 4, pl_weapon456_alt_crouch_acts[index], 0x85);
                }
            } else if (alt == 0) {
                pl_motion_stick_move(self, 0x3E9, 0);
            } else {
                pl_motion_stick_move(self, 0x41A, 0);
            }
        }
        break;
    }
}

/* The fire step tables the fire step lists name (defined at the foot). */
extern u32 pl_weapon456_fire_steps_5_0[];
extern u32 pl_weapon456_fire_steps_5_1[];
extern u32 pl_weapon456_fire_steps_5_2[];
extern u32 pl_weapon456_fire_steps_6_0[];
extern u32 pl_weapon456_fire_steps_6_1[];
extern u32 pl_weapon456_fire_steps_6_2[];
extern u32 pl_weapon456_alt_fire_steps_0[];
extern u32 pl_weapon456_alt_fire_steps_1[];
extern u32 pl_weapon456_alt_fire_steps_2[];

/* The fire act's motion rows and fire step lists and the crouch fire's frames and act lists, defined after their
 * acts and before the dispatcher (its jump table follows them). */
PlGunFireMotion pl_weapon456_fire_motions[6] = {
    {0x451, 0x452, 0x453},
    {0x44D, 0x44E, 0x44F},
    {0x454, 0x455, 0x456},
    {0x451, 0x452, 0x453},
    {0x44D, 0x44E, 0x44F},
    {0x454, 0x455, 0x456},
};

PlGunFireMotion pl_weapon456_alt_fire_motions[6] = {
    {0x482, 0x483, 0x484},
    {0x47E, 0x47F, 0x480},
    {0x485, 0x486, 0x487},
    {0x482, 0x483, 0x484},
    {0x47E, 0x47F, 0x480},
    {0x485, 0x486, 0x487},
};

u32 pl_weapon456_fire_steps_5[6] = {
    (u32)pl_weapon456_fire_steps_5_0,
    (u32)pl_weapon456_fire_steps_5_1,
    (u32)pl_weapon456_fire_steps_5_2,
    (u32)pl_weapon456_fire_steps_5_0,
    (u32)pl_weapon456_fire_steps_5_1,
    (u32)pl_weapon456_fire_steps_5_2
};

u32 pl_weapon456_fire_steps_6[6] = {
    (u32)pl_weapon456_fire_steps_6_0,
    (u32)pl_weapon456_fire_steps_6_1,
    (u32)pl_weapon456_fire_steps_6_2,
    (u32)pl_weapon456_fire_steps_6_0,
    (u32)pl_weapon456_fire_steps_6_1,
    (u32)pl_weapon456_fire_steps_6_2
};

u32 pl_weapon456_alt_fire_steps[6] = {
    (u32)pl_weapon456_alt_fire_steps_0,
    (u32)pl_weapon456_alt_fire_steps_1,
    (u32)pl_weapon456_alt_fire_steps_2,
    (u32)pl_weapon456_alt_fire_steps_0,
    (u32)pl_weapon456_alt_fire_steps_1,
    (u32)pl_weapon456_alt_fire_steps_2
};

s32 pl_weapon456_crouch_frames[3] = {0x0000001E, 0x00000028, 0x00000032};

u16 pl_weapon456_crouch_acts[3] = {20, 43, 47};

u16 pl_weapon456_alt_crouch_acts[3] = {22, 45, 49};

/* The weapon-4/5/6 act dispatcher: the actor's act number picks its handler and its arguments. */
void pl_weapon456_act_dispatch(_PLW* self)
{
    switch (self->act_no) {
    case 0:
        pl_weapon456_act_melee(self);
        break;
    case 1:
        pl_weapon456_act_reload(self);
        break;
    case 2:
        pl_weapon456_act_load_reload(self, 0);
        break;
    case 3:
        pl_weapon456_act_load_reload(self, 1);
        break;
    case 4:
        pl_weapon456_act_ready(self);
        break;
    case 5:
        pl_weapon456_act_fire(self, 0, 0, 0, 0);
        break;
    case 6:
        pl_weapon456_act_fire(self, 1, 0, 0, 0);
        break;
    case 7:
        pl_weapon456_act_fire(self, 2, 0, 0, 0);
        break;
    case 8:
        pl_weapon456_act_fire(self, 0, 1, 0, 0);
        break;
    case 9:
        pl_weapon456_act_fire(self, 1, 1, 0, 0);
        break;
    case 10:
        pl_weapon456_act_fire(self, 2, 1, 0, 0);
        break;
    case 11:
        pl_weapon456_act_fire(self, 0, 0, 1, 0);
        break;
    case 12:
        pl_weapon456_act_fire(self, 1, 0, 1, 0);
        break;
    case 13:
        pl_weapon456_act_fire(self, 2, 0, 1, 0);
        break;
    case 14:
        pl_weapon456_alt_act_reload(self);
        break;
    case 15:
        pl_weapon456_alt_act_ready(self);
        break;
    case 16:
        pl_weapon456_alt_act_load_reload(self, 0);
        break;
    case 17:
        pl_weapon456_alt_act_load_reload(self, 1);
        break;
    case 18:
        pl_weapon456_alt_act_melee(self);
        break;
    case 19:
        pl_weapon456_act_crouch_fire(self, 0, 0);
        break;
    case 20:
        pl_weapon456_act_fire(self, 3, 0, 0, 0);
        break;
    case 21:
        pl_weapon456_act_crouch_fire(self, 0, 1);
        break;
    case 22:
        pl_weapon456_act_fire(self, 3, 0, 1, 0);
        break;
    case 23:
        pl_weapon456_act_fire(self, 0, 1, 1, 0);
        break;
    case 24:
        pl_weapon456_act_fire(self, 1, 1, 1, 0);
        break;
    case 25:
        pl_weapon456_act_fire(self, 2, 1, 1, 0);
        break;
    case 26:
        pl_weapon456_act_fire(self, 0, 0, 0, 1);
        break;
    case 27:
        pl_weapon456_act_fire(self, 0, 0, 0, 2);
        break;
    case 28:
        pl_weapon456_act_fire(self, 0, 0, 0, 3);
        break;
    case 29:
        pl_weapon456_act_fire(self, 0, 0, 0, 4);
        break;
    case 30:
        pl_weapon456_act_fire(self, 0, 1, 0, 1);
        break;
    case 31:
        pl_weapon456_act_fire(self, 0, 1, 0, 2);
        break;
    case 32:
        pl_weapon456_act_fire(self, 0, 1, 0, 3);
        break;
    case 33:
        pl_weapon456_act_fire(self, 0, 1, 0, 4);
        break;
    case 34:
        pl_weapon456_act_fire(self, 0, 0, 1, 1);
        break;
    case 35:
        pl_weapon456_act_fire(self, 0, 0, 1, 2);
        break;
    case 36:
        pl_weapon456_act_fire(self, 0, 0, 1, 3);
        break;
    case 37:
        pl_weapon456_act_fire(self, 0, 0, 1, 4);
        break;
    case 38:
        pl_weapon456_act_fire(self, 0, 1, 1, 1);
        break;
    case 39:
        pl_weapon456_act_fire(self, 0, 1, 1, 2);
        break;
    case 40:
        pl_weapon456_act_fire(self, 0, 1, 1, 3);
        break;
    case 41:
        pl_weapon456_act_fire(self, 0, 1, 1, 4);
        break;
    case 42:
        pl_weapon456_act_crouch_fire(self, 1, 0);
        break;
    case 43:
        pl_weapon456_act_fire(self, 4, 0, 0, 0);
        break;
    case 44:
        pl_weapon456_act_crouch_fire(self, 1, 1);
        break;
    case 45:
        pl_weapon456_act_fire(self, 4, 0, 1, 0);
        break;
    case 46:
        pl_weapon456_act_crouch_fire(self, 2, 0);
        break;
    case 48:
        pl_weapon456_act_crouch_fire(self, 2, 1);
        break;
    case 47:
        pl_weapon456_act_fire(self, 5, 0, 0, 0);
        break;
    case 49:
        pl_weapon456_act_fire(self, 5, 0, 1, 0);
        break;
    }
}

#pragma optimization_level reset


/* The melee and fire step tables (byte-coded records, written as words) and the two guard scan-row tables
 * `Pl/pl_act_step.cpp` reads. */
u32 pl_weapon456_steps_melee_4[11] = {
    0x840000FB, 0x00058019, 0x00040000, 0x0000000E, 0x00240040, 0x0000FF00,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon456_steps_melee_5[28] = {
    0x840000FB, 0x00058019, 0x00040000, 0x0000000E, 0x00240040, 0x00000000,
    0x000F0000, 0x8016003E, 0x00000000, 0x00010024, 0x00000000, 0x00000010,
    0x00008016, 0x003F0000, 0x00000001, 0x00240000, 0x00000000, 0x00080000,
    0x80160004, 0x00000000, 0x00010024, 0x00000000, 0xFF000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon456_steps_melee_6[34] = {
    0x840000FB, 0x00058019, 0x00040000, 0x0000000E, 0x00240040, 0x00000000,
    0x00860000, 0x8016003D, 0x00000000, 0x00010024, 0x00000000, 0x0000000F,
    0x00008016, 0x003E0000, 0x00000001, 0x00240000, 0x00000000, 0x00100000,
    0x8016003F, 0x00000000, 0x00010024, 0x00000000, 0x00000008, 0x00008016,
    0x00040000, 0x00000001, 0x00240000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon456_fire_steps_5_0[22] = {
    0x0000000F, 0x00008016, 0x003E0000, 0x00000001, 0x001A0000, 0x00000000,
    0x00100000, 0x8016003F, 0x00000000, 0x0001001A, 0x00000000, 0x00000008,
    0x00008016, 0x00040000, 0x00000001, 0x001A0000, 0x0000FF00, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon456_fire_steps_5_1[22] = {
    0x0000000F, 0x00008016, 0x003E0000, 0x00000001, 0x00540000, 0x00000000,
    0x00100000, 0x8016003F, 0x00000000, 0x00010054, 0x00000000, 0x00000008,
    0x00008016, 0x00040000, 0x00000001, 0x00540000, 0x0000FF00, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon456_fire_steps_5_2[22] = {
    0x0000000F, 0x00008016, 0x003E0000, 0x00000001, 0x006E0000, 0x00000000,
    0x00100000, 0x8016003F, 0x00000000, 0x0001006E, 0x00000000, 0x00000008,
    0x00008016, 0x00040000, 0x00000001, 0x006E0000, 0x0000FF00, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon456_fire_steps_6_0[28] = {
    0x0000007B, 0x00008016, 0x003D0000, 0x00000001, 0x001A0000, 0x00000000,
    0x000F0000, 0x8016003E, 0x00000000, 0x0001001A, 0x00000000, 0x00000010,
    0x00008016, 0x003F0000, 0x00000001, 0x001A0000, 0x00000000, 0x00080000,
    0x80160004, 0x00000000, 0x0001001A, 0x00000000, 0xFF000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon456_fire_steps_6_1[28] = {
    0x0000007B, 0x00008016, 0x003D0000, 0x00000001, 0x00540000, 0x00000000,
    0x000F0000, 0x8016003E, 0x00000000, 0x00010054, 0x00000000, 0x00000010,
    0x00008016, 0x003F0000, 0x00000001, 0x00540000, 0x00000000, 0x00080000,
    0x80160004, 0x00000000, 0x00010054, 0x00000000, 0xFF000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon456_fire_steps_6_2[28] = {
    0x0000007B, 0x00008016, 0x003D0000, 0x00000001, 0x006E0000, 0x00000000,
    0x000F0000, 0x8016003E, 0x00000000, 0x0001006E, 0x00000000, 0x00000010,
    0x00008016, 0x003F0000, 0x00000001, 0x006E0000, 0x00000000, 0x00080000,
    0x80160004, 0x00000000, 0x0001006E, 0x00000000, 0xFF000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon456_alt_fire_steps_0[33] = {
    0x00000019, 0x00808016, 0x00440000, 0x00000001, 0x001A0000, 0x00000000,
    0x001A0080, 0x80160045, 0x00000000, 0x0001001A, 0x00000000, 0x00000064,
    0x00808016, 0x00400000, 0x00000017, 0x001A0000, 0x00000000, 0x00650080,
    0x80160041, 0x00000000, 0x0001001A, 0x00000000, 0x0000001B, 0x00808016,
    0x00190000, 0x00000001, 0x001A0000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon456_alt_fire_steps_1[33] = {
    0x00000019, 0x00808016, 0x00440000, 0x00000001, 0x00540000, 0x00000000,
    0x001A0080, 0x80160045, 0x00000000, 0x00010054, 0x00000000, 0x00000064,
    0x00808016, 0x00400000, 0x00000017, 0x00540000, 0x00000000, 0x00650080,
    0x80160041, 0x00000000, 0x00010054, 0x00000000, 0x0000001B, 0x00808016,
    0x00190000, 0x00000001, 0x00540000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon456_alt_fire_steps_2[33] = {
    0x00000019, 0x00808016, 0x00440000, 0x00000001, 0x006E0000, 0x00000000,
    0x001A0080, 0x80160045, 0x00000000, 0x0001006E, 0x00000000, 0x00000064,
    0x00808016, 0x00400000, 0x00000017, 0x006E0000, 0x00000000, 0x00650080,
    0x80160041, 0x00000000, 0x0001006E, 0x00000000, 0x0000001B, 0x00808016,
    0x00190000, 0x00000001, 0x006E0000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon456_alt_steps_melee_4[11] = {
    0x840000FB, 0x00858019, 0x00040000, 0x0000000E, 0x00240040, 0x0000FF00,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon456_alt_steps_melee_56[39] = {
    0x840000FB, 0x00858019, 0x00040000, 0x0000000E, 0x00240040, 0x00000000,
    0x00190080, 0x80160044, 0x00000000, 0x00010024, 0x00000000, 0x0000001A,
    0x00808016, 0x00450000, 0x00000001, 0x00240000, 0x00000000, 0x00640080,
    0x80160040, 0x00000000, 0x00170024, 0x00000000, 0x00000065, 0x00808016,
    0x00410000, 0x00000001, 0x00240000, 0x00000000, 0x001B0080, 0x80160019,
    0x00000000, 0x00010024, 0x00000000, 0xFF000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000,
};

/* Written as halfwords, its trailing zero halfword dropped: retail's object starts 4-aligned after a predecessor that
 * ends off an 8-byte boundary, and MWCC 8-aligns every initialised object whose size is a multiple of 8, so the
 * object is not the full 0x1D0-byte run the map row covers (playbook 146; the alignment fill supplies the tail). */
u16 pl_scan_rows_guard_a[231] = {
    0x8900, 0x00F8, 0x0000, 0x8000, 0x0000, 0x0000, 0x0000, 0x002F, 0x0000, 0x0000, 0x0000, 0x0600,
    0x001B, 0x0000, 0x8000, 0x0000, 0x0000, 0x0000, 0x0012, 0x0000, 0x0000, 0x0000, 0x0600, 0x002B,
    0x0000, 0x8000, 0x0000, 0x0000, 0x0000, 0x002A, 0x0000, 0x0000, 0x0000, 0x0600, 0x003F, 0x0000,
    0x8000, 0x0000, 0x0000, 0x0000, 0x002B, 0x0000, 0x0000, 0x0000, 0x0000, 0x0014, 0x0010, 0x8000,
    0x0000, 0x0000, 0x0000, 0x0027, 0x0000, 0x0000, 0x0000, 0x0000, 0x001E, 0x0000, 0x8000, 0x0003,
    0x0000, 0x0000, 0x0024, 0x0000, 0x0000, 0x0000, 0x0000, 0x00A6, 0x0000, 0x8016, 0x0034, 0x0000,
    0x0000, 0x0031, 0x0000, 0x0000, 0x0000, 0x0000, 0x00B1, 0x0000, 0x8016, 0x0034, 0x0000, 0x0000,
    0x0032, 0x0000, 0x0000, 0x0000, 0x0000, 0x0004, 0x0000, 0x0017, 0x000E, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0003, 0x0000, 0x0016, 0x000D, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x8400, 0x0002, 0x0000, 0x8016, 0x000F, 0x0000, 0x0000, 0x0025, 0x0000, 0x0000,
    0x0000, 0x8400, 0x00FC, 0x0005, 0x8019, 0x0008, 0x0000, 0x0000, 0x000E, 0x0000, 0x0000, 0x0000,
    0x0400, 0x0001, 0x0005, 0x8019, 0x0005, 0x0000, 0x0000, 0x0010, 0x0000, 0x0000, 0x0000, 0x8400,
    0x00FC, 0x0005, 0x8019, 0x0004, 0x0000, 0x0000, 0x000E, 0x0000, 0x0000, 0x0000, 0x0400, 0x0004,
    0x0005, 0x8019, 0x0004, 0x0000, 0x0000, 0x000F, 0x0000, 0x0000, 0x0000, 0x0400, 0x0000, 0x0000,
    0x0019, 0x0006, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0008, 0x0000, 0x8016,
    0x0004, 0x0000, 0x0000, 0x0001, 0x0000, 0x0000, 0x0000, 0x8B00, 0x00FA, 0x0000, 0x8000, 0x0000,
    0x0000, 0x0000, 0x002E, 0x0000, 0x0000, 0x0000, 0x0100, 0x000A, 0x0000, 0xC009, 0x0000, 0x0000,
    0x0000, 0x4024, 0x0000, 0x0000, 0x0000, 0x0100, 0x0000, 0x0000, 0xC009, 0x0000, 0x0000, 0x0000,
    0x4011, 0x0000, 0x0000, 0x0000, 0xFF00, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000,
};

u32 pl_scan_rows_guard_b[95] = {
    0x890000F7, 0x00008000, 0x00000000, 0x0000002F, 0x00000000, 0x00000600,
    0x00230000, 0x80000000, 0x00000000, 0x00120000, 0x00000000, 0x0000009E,
    0x00108000, 0x00000000, 0x00000027, 0x00000000, 0x00000000, 0x00530000,
    0x0017000E, 0x00000000, 0x00000000, 0x00000000, 0x0000002E, 0x00000016,
    0x000D0000, 0x00000000, 0x00000000, 0x00008400, 0x00040000, 0x8016000F,
    0x00000000, 0x00250000, 0x00000000, 0x840000FC, 0x00858019, 0x00080000,
    0x0000000E, 0x00000000, 0x00000400, 0x000E0085, 0x80190005, 0x00000000,
    0x00100000, 0x00000000, 0x840000FC, 0x00858019, 0x00040000, 0x0000000E,
    0x00000000, 0x00000400, 0x000F0085, 0x80190004, 0x00000000, 0x000F0000,
    0x00000000, 0x04000012, 0x00800019, 0x00060000, 0x00000000, 0x00000000,
    0x00000000, 0x00170000, 0x801C0020, 0x00000000, 0x00160000, 0x00000000,
    0x00000018, 0x0000001C, 0x00210000, 0x00000000, 0x00000000, 0x00000000,
    0x001B0080, 0x80160019, 0x00000000, 0x00010000, 0x00000000, 0x8B0000F9,
    0x00008000, 0x00000000, 0x0000002E, 0x00000000, 0x00000100, 0x00060080,
    0xC0090000, 0x00000000, 0x401C0000, 0x00000000, 0xFF000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
};

} /* extern "C" */
