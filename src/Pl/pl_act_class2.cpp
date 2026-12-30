/*
 * Pl/pl_act_class2.cpp - the player act-state handlers of `_PLW::field_0x002` class 2 (the weapon-2 attack set, its
 *   row/charge/lunge/rapid acts and their alternate-form twins) and their dispatcher `pl_weapon2_act_dispatch`.
 * RANGE. .text 0x80284204-0x80287244 (35 functions); .data 0x805C9568-0x805CB060, .sdata 0x80792188-0x80792190,
 *   .sdata2 0x8079A1D8-0x8079A228, extab 0x80012E7C-0x80012F8C, extabindex 0x80030438-0x800305D0.  The unit is
 *   Matching.
 *   Left seam 0x80284204: `Pl/pl_act.cpp` ends with `pl_weapon1_act_dispatch`, as every class TU ends with its
 *   dispatcher (`Pl/pl_act_class3.cpp`).  Right seam 0x80287244, after `pl_weapon2_act_dispatch`: the class-2 `.data`
 *   run (its hit table, rows, the dispatcher's jump table at +0x77C, its step tables and the kind-2 step tables
 *   `Pl/pl_act_step.cpp` reads) ends at 0x805CB060 where the weapon-4/5/6 hit ids begin, the `.sdata2` pool breaks
 *   at 0x8079A228 (0.0f and 6.2831855f are pooled again after it), and the unwind run breaks after the dispatcher.
 * FLAGS. The library's `cflags_pl` (-O3).
 * NAMES. No `__FILE__` string covers the range; the file is named from what the code does after
 *   `Pl/pl_act_class3.cpp` (the class number is `_PLW::field_0x002`, the dispatcher's selector in
 *   `Pl/pl_act_step.cpp`).  GUESS (from each body, its dispatcher case and its callers): every `pl_weapon2_*`,
 *   `pl_charge_stage2_get`, the data rows `pl_weapon2_*` and the type `ShellAtkRow`; the registry name (GUESS) for the
 *   foreign callee `pl_stick_dir_ck`.  GUESS (data):
 *   `pl_weapon2_hit_params_a/b` (0x805C9568/0x805C95B8, the blocks `pl_weapon2_hit_ids` names) and
 *   `pl_evade_steps_kind2` (0x805CAD74, the kind-2 table `Pl/pl_act_step.cpp`'s evade acts hand
 *   `Pl_act_set_step_table`, after `pl_evade_steps_kind1`).
 * DATA. Every `.data`/`.sdata` table is defined here in retail order (both sections byte-identical, relocations
 *   included): the hit blocks, table and `.sdata` id list at the top, the charge act lists before
 *   `pl_weapon2_hit_react` (its jump table follows them), the rows and rapid step tables before the dispatcher (its
 *   jump table follows them), the step tables and the kind-2 tables `Pl/pl_act_step.cpp` reads at the foot.  The
 *   byte-coded step records are written as words; `config.yml` blocks dtk's false pointer relocations over
 *   0x805C9DC8-0x805CB060.  `pl_weapon2_steps_row_b` is written as 55 halfwords (playbook 146): retail's object
 *   starts 4-aligned after `pl_weapon2_steps_row_a` ends at 0x805C9E4C, and a 0x70-byte object would be 8-aligned.
 * RESIDUALS. Every row is written.
 * SHAPES. The `.sdata` id list is a sized extern array (an unsized one gives `lis`/`addi`, the target `@sda21`).
 *   A shared tail reached by `b` from switch cases is `do { switch ... continue / break ...; tail } while (0)`
 *   (playbook 183: `pl_weapon2_hit_react`, `pl_weapon2_alt_act_charge`).  Narrow sums: `field_0x0B6 += (u16)3`
 *   keeps the raw `sth`.  Retail compares a `u16` result signed (`(s32)Get_motion_no(...)`, an `s32` local) and a
 *   `s32` flag result unsigned (`pl_part_flag2_ck(...) == 1`).  `pl_hit_attack_build` takes the hit table as bytes
 *   and the id list as `s32*`: the word tables are cast at the one call.
 * FLAGS. `pl_weapon2_act_shell_fire` and `pl_weapon2_alt_act_shell_fire` take a scoped `#pragma opt_common_subs off`
 *   (same size, rows match).
 */


#include "types.h"
#include "pl.h"
#include "Pl/fn_802693C4.h"
#include "Pl/pl_act_class2.h"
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

/* The hit parameters, the hit table and the `.sdata` list naming the two parameter blocks. */
u32 pl_weapon2_hit_params_a[20] = {
    0x00070007, 0x00010000, 0x00000000, 0x42480000, 0x00000000,
    0x00000000, 0x42B40000, 0x00000000, 0x00000000, 0x43200000,
    0xFFFF0000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_hit_params_b[20] = {
    0x03E80000, 0x00000000, 0x00000000, 0x43480000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0xFFFF0000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_hit_table[228] = {
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000016, 0x0008000F, 0x0100200A, 0x00010000, 0x00000100, 0x00020403,
    0x00000000, 0x00340008, 0x00340100, 0x00280001, 0x00000000, 0x01000F00,
    0x08030000, 0x00000030, 0x000A0014, 0x01000028, 0x00010000, 0x00000100,
    0x0F040403, 0x00000000, 0x00220008, 0x00410300, 0x00280001, 0x00000000,
    0x01001B00, 0x00030000, 0x00000010, 0x0006000F, 0x03000028, 0x00010000,
    0x00000100, 0xEC040403, 0x00000000, 0x0014000A, 0x00160100, 0x000A0001,
    0x00000000, 0x01000F02, 0x04030000, 0x00000000, 0x000A0023, 0x03000028,
    0x00010000, 0x00000100, 0x00040403, 0x00000000, 0x00140008, 0x00140100,
    0x000A0001, 0x00000000, 0x0100F100, 0x02030000, 0x00000000, 0x000A004C,
    0x02000032, 0x00010000, 0x00010100, 0x00000603, 0x00000000, 0x00060008,
    0x00140100, 0x000A0001, 0x00000000, 0x0100FE00, 0x00010000, 0x00000000,
    0x000C000A, 0x0100000A, 0x00010000, 0x00000100, 0xFE000001, 0x00000000,
    0x00000010, 0x000A0100, 0x000A0001, 0x00000000, 0x0100FE00, 0x00010000,
    0x0000000C, 0x00080028, 0x02000032, 0x00010000, 0x00000100, 0x1B000401,
    0x00000000, 0x00140008, 0x00240300, 0x000A0001, 0x00000000, 0x01001B02,
    0x04030000, 0x0000001E, 0x000A003C, 0x0100000A, 0x00010000, 0x00000100,
    0x1B020403, 0x00000000, 0x00100006, 0x000F0300, 0x00280001, 0x00000000,
    0x01000004, 0x04030000, 0x0000001A, 0x0006000F, 0x0100200A, 0x00010000,
    0x00000100, 0x00020403, 0x00000000, 0x002E0008, 0x00340100, 0x00280001,
    0x00000000, 0x01000F00, 0x08030000, 0x0000002E, 0x00080014, 0x01000028,
    0x00010000, 0x00000100, 0x0F000803, 0x00000000, 0x0010000A, 0x000F0300,
    0x00280001, 0x00000000, 0x01000F04, 0x04030000, 0x0000001E, 0x00080041,
    0x01000028, 0x00010000, 0x00000100, 0x1B000003, 0x00000000, 0x0014000A,
    0x00160100, 0x000A0001, 0x00000000, 0x01000F02, 0x04030000, 0x00000014,
    0x00080024, 0x0100000A, 0x00010000, 0x00000100, 0x1B020403, 0x00000000,
    0x00100008, 0x00140100, 0x000A0001, 0x00000000, 0x0100F100, 0x02030000,
    0x00000010, 0x000C000F, 0x03000028, 0x00010000, 0x00000100, 0x00040403,
    0x00000000, 0x00340008, 0x00140100, 0x00280001, 0x00000000, 0x01000F00,
    0x08030000, 0x00000022, 0x0008005A, 0x03000028, 0x00010000, 0x00000100,
    0x30000003, 0x00000000, 0x001E000C, 0x003C0300, 0x00280001, 0x00000000,
    0x01001B04, 0x04030000, 0x00000010, 0x000C000F, 0x03000028, 0x00010000,
    0x00000100, 0xEC040403, 0x00000000, 0x001E0008, 0x005A0100, 0x00280001,
    0x00000000, 0x01003000, 0x00030000, 0x00000000, 0x000C000A, 0x0100000A,
    0x00010000, 0x00000100, 0xFE000001, 0x00000000, 0x00000010, 0x000A0100,
    0x000A0001, 0x00000000, 0x0100FE00, 0x00010000, 0x0000000C, 0x00080028,
    0x02000032, 0x00010000, 0x00000100, 0x1B000401, 0x00000000, 0x00060008,
    0x00140100, 0x000A0001, 0x00000000, 0x0100FE00, 0x00010000, 0x00000000
};

u32* pl_weapon2_hit_ids[2] = {pl_weapon2_hit_params_a, pl_weapon2_hit_params_b};

/* Builds the actor's weapon-2 attack entry from a signed attack value: the magnitude is the attack index, the sign,
 * the attack-flag predicate and the caller's flag pick the entry's flag bits; then runs the shared set-up. */
void pl_weapon2_attack_set(_PLW* self, s16 value, u8 flag)
{
    u16 magnitude;
    u16 flags;

    if (value < 0) {
        magnitude = (u16)-value;
        flags = 16;
    } else {
        magnitude = (u16)value;
        flags = (Pl_atk_act_flag_ck(self, 1) == 1) ? 16 : 0;
    }
    if (flag != 0) {
        pl_hit_attack_build(self, &self->hit_0x484, (u8*)pl_weapon2_hit_table, magnitude, (s32*)pl_weapon2_hit_ids,
                    (u16)(flags | 4));
    } else {
        pl_hit_attack_build(self, &self->hit_0x484, (u8*)pl_weapon2_hit_table, magnitude, (s32*)pl_weapon2_hit_ids,
                    (u16)(flags | 7));
    }
}

/* Applies one attack row: picks the field set the kind/mode selects, sets the motion, adds the row's frame
 * offset onto the actor's frame counters and runs the row's attack value and motion gate. */
void pl_weapon2_row_apply(_PLW* self, u8 kind, ShellAtkRow* row, u32 table)
{
    u16 motion;
    u16 add;
    s16 a;
    s16 b;
    s16 attack;

    if (kind == 1 || row->mode == 0xFFFF) {
        motion = row->motion_0x0A;
        a = row->param_0x0C;
        b = row->param_0x0E;
        attack = row->attack_0x10;
        add = 0;
        Pl_act_set_step_table(self, table, 0);
        if (kind == 0) {
            self->act_step_0x05++;
        }
    } else {
        motion = row->mode;
        a = row->value_0x02;
        b = row->value_0x04;
        attack = 0;
        add = row->add_0x06;
    }
    Pl_chr_set_attr_default(self, motion, a, b);
    if (add != 0) {
        self->field_0x058 += add;
        self->field_0x0A8 = self->field_0x058;
    }
    if (attack != 0) {
        pl_weapon2_attack_set(self, attack, 0);
    }
    if (row->gate_0x08 > 0) {
        pl_act_set_motion_gate(self, row->gate_0x08);
    }
}

/* Advances the actor's charge gauge by one frame, saturating at 999. */
void pl_weapon2_charge_gauge_step(_PLW* self)
{
    if (self->charge_gauge_0x310 < 999) {
        self->charge_gauge_0x310++;
    } else {
        self->charge_gauge_0x310 = 999;
    }
}

/* The charge rate in frames per level the actor's gun skills buy: 30 frames, or the 1.25x / 0.83x
 * skill-adjusted rate. */
s32 pl_charge_cycle_get(_PLW* self)
{
    f32 rate = 30.0f;

    if (Pl_Skill_ck(self, 191) == 1) {
        rate /= 1.25f;
    } else if (Pl_Skill_ck(self, 192) == 1) {
        rate /= 0.83f;
    }
    return (s32)rate;
}

/* The actor's charge level: the charge gauge divided by the skill-adjusted rate, in the byte the
 * charge callers write at +0x312 and clamp. */
u8 pl_charge_stage2_get(_PLW* self)
{
    return (u8)(self->charge_gauge_0x310 / (s16)pl_charge_cycle_get(self));
}

/* Releases a held charge (master actor only): with the release flag up or the hold timer run out, enters the act
 * the charge stage picks from one of the two stage lists; otherwise the follow-up flag enters the recoil act. */
void pl_weapon2_charge_release(_PLW* self, s32 base, s32 mode)
{
    u8 stage;

    if (Pl_master_ck(self) != 0) {
        if (pl_part_flag2_ck(self, 5) == 1 || self->field_0x378 <= 0) {
            stage = pl_charge_stage2_get(self);
            self->charge_level_0x312 = stage;
            if (stage >= 3) {
                stage = 2;
            }
            if (mode == 0) {
                pl_act_enter(self, 4, pl_weapon2_charge_acts_a[base + stage * 2], 0x10C);
            } else {
                pl_act_enter(self, 4, pl_weapon2_charge_acts_b[base + stage * 2], 0x18C);
            }
        } else if (pl_part_flag2_ck(self, 7) == 1) {
            if (self->kind_0x09 == 3) {
                pl_act_enter(self, 0, 0x1B, 0x8C);
            } else {
                pl_act_enter(self, 0, 8, 0xC);
            }
        }
    }
}

/* The charge-release act lists by stage. */
u16 pl_weapon2_charge_acts_a[6] = {12, 14, 11, 13, 16, 18};

u16 pl_weapon2_charge_acts_b[6] = {31, 32, 33, 34, 35, 36};

/* Latches the first landed hit of a weapon-2 swing (+0x565) and shakes the camera (harder for the heavy acts); a
 * bounced hit knocks the actor back.  With no hit by frame `frame`, the act's miss is latched once (+0x566). */
void pl_weapon2_hit_react(_PLW* self, f32 frame)
{
    s32 quake;

    if (self->field_0x565 == 0) {
        do {
            switch (self->act_no) {
            case 4:
            case 16:
            case 18:
            case 26:
            case 35:
            case 36:
                continue;
            case 0:
            case 22:
            case 44:
            case 45:
            case 46:
            case 47:
            case 48:
            case 49:
                quake = 64;
                break;
            default:
                quake = 0;
                break;
            }
            switch (pl_hit_result_best_get(self)) {
            case 2:
                self->field_0x565 = 1;
                camera_pl_quake_req(self, quake);
                break;
            case 3:
            case 4:
                self->field_0x565 = 1;
                camera_pl_quake_req(self, quake | 1);
                break;
            case 0:
            case 1:
            case 5:
                self->field_0x565 = 1;
                camera_pl_quake_req(self, quake);
                if (self->kind_0x09 == 3) {
                    pl_act_enter(self, 4, 27, 0x4080);
                } else {
                    pl_act_enter(self, 4, 5, 0x4000);
                }
                break;
            }
        } while (0);
    }
    if (self->field_0x566 == 0 && self->field_0x565 == 0 && frame > 0.0f &&
        Pl_frame_check(self, 0, frame, 0.0f) == 1) {
        self->field_0x566 = 1;
        pl_act_hold_notify(self, 2);
        camera_pl_quake_req(self, 0);
    }
}

/* The row act on `pl_weapon2_rows_a`: arm the motion, wait for the motion gate and apply the row's second half,
 * then back to the idle slot when the motion ends. */
void pl_weapon2_act_row_a(_PLW* self, s32 kind)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 0, 1, 0);
        pl_weapon2_row_apply(self, 0, &pl_weapon2_rows_a[kind], (u32)pl_weapon2_steps_row_a);
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            pl_weapon2_row_apply(self, 1, &pl_weapon2_rows_a[kind], (u32)pl_weapon2_steps_row_a);
        }
        break;
    case 2:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 0, 6, 0);
        } else {
            pl_weapon2_hit_react(self, -1.0f);
        }
        break;
    }
}

/* The row act on `pl_weapon2_rows_b`: the step table is picked by the kind, and the first step also clears the
 * actor's frame counter. */
void pl_weapon2_act_row_b(_PLW* self, s32 kind)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 0, 1, 0);
        self->field_0x28 = 0;
        if (kind == 1) {
            pl_weapon2_row_apply(self, 0, &pl_weapon2_rows_b[kind], (u32)pl_weapon2_steps_row_b1);
        } else {
            pl_weapon2_row_apply(self, 0, &pl_weapon2_rows_b[kind], (u32)pl_weapon2_steps_row_b);
        }
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            if (kind == 1) {
                pl_weapon2_row_apply(self, 1, &pl_weapon2_rows_b[kind], (u32)pl_weapon2_steps_row_b1);
            } else {
                pl_weapon2_row_apply(self, 1, &pl_weapon2_rows_b[kind], (u32)pl_weapon2_steps_row_b);
            }
        }
        break;
    case 2:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 0, 6, 0);
        } else {
            pl_weapon2_hit_react(self, 56.0f);
        }
        break;
    }
}

/* The lead-in swing: motion 0x458 with attack 3, then motion 0x44E once it ends; back to the idle slot when the
 * second motion ends. */
void pl_weapon2_act_lead_swing(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_chr_set_attr_default(self, 0x458, 2, 0);
        Pl_act_set_motion(self, 0, 1, 0);
        pl_weapon2_attack_set(self, 3, 0);
        Pl_act_set_step_table(self, (u32)pl_weapon2_steps_lead, 0);
        break;
    case 1:
        if ((s32)Get_motion_no(self) == 0x458) {
            if (Pl_motion_end_ck(self) == 1) {
                Pl_chr_set_attr_default(self, 0x44E, 4, 0x4A);
                Pl_act_set_step_table(self, (u32)pl_weapon2_steps_lead_swing, 0);
            } else {
                pl_weapon2_hit_react(self, 52.0f);
            }
        } else if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 0, 6, 0);
        }
        break;
    }
}

/* The row act on `pl_weapon2_rows_c`: kind 0 drives the first step table, the others the second. */
void pl_weapon2_act_row_c(_PLW* self, s32 kind)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 0, 1, 0);
        if (kind == 0) {
            pl_weapon2_row_apply(self, 0, &pl_weapon2_rows_c[kind], (u32)pl_weapon2_steps_row_c);
        } else {
            pl_weapon2_row_apply(self, 0, &pl_weapon2_rows_c[kind], (u32)pl_weapon2_steps_row_c1);
        }
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            if (kind == 0) {
                pl_weapon2_row_apply(self, 1, &pl_weapon2_rows_c[kind], (u32)pl_weapon2_steps_row_c);
            } else {
                pl_weapon2_row_apply(self, 1, &pl_weapon2_rows_c[kind], (u32)pl_weapon2_steps_row_c1);
            }
        }
        break;
    case 2:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 0, 6, 0);
        } else {
            pl_weapon2_hit_react(self, 40.0f);
        }
        break;
    }
}

/* A single motion (0x4C5) with its step table; back to the slot-10 motion when it ends. */
void pl_weapon2_act_step_motion(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 0, 0, 0);
        Pl_chr_set_attr_default(self, 0x4C5, 0, 0);
        Pl_act_set_step_table(self, (u32)pl_weapon2_steps_step_motion, 0);
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 0, 10, 0);
        }
        break;
    }
}

/* The back swing: a wind-up motion (0x46A), then motion 0x46E with the reversed attack 5. */
void pl_weapon2_act_back_swing(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 0, 1, 0);
        Pl_chr_set_attr_default(self, 0x46A, 0, 0);
        self->field_0x18 = 1;
        pl_act_clear_flag5bb(self);
        pl_act_set_motion_gate(self, 60);
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            Pl_chr_set_attr_default(self, 0x46E, 0, 8);
            pl_weapon2_attack_set(self, -5, 0);
            Pl_act_set_step_table(self, (u32)pl_weapon2_steps_back_swing, 0);
        }
        break;
    case 2:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 0, 6, 0);
        } else {
            pl_weapon2_hit_react(self, -1.0f);
        }
        break;
    }
}

/* The charge act: kinds 0 and 2-6 play their wind-up motion and clear the charge gauge, kind 1 goes straight to the
 * hold; the hold steps the gauge each frame and releases it through `pl_weapon2_charge_release`. */
void pl_weapon2_act_charge(_PLW* self, s32 kind)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05 = 1;
        self->field_0x18 = 1;
        pl_act_clear_flag5bb(self);
        Pl_act_set_motion(self, 0, 1, 0);
        self->field_0x28 = 0;
        pl_act_arm_flags(self, 1);
        switch (kind) {
        case 0:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
            self->act_step_0x05 = 2;
            switch (kind) {
            case 6:
                pl_atk_act_flag_set(self, 1);
                Pl_chr_set_attr_default(self, 0x46C, 0, 0);
                break;
            case 0:
                Pl_chr_set_attr_default(self, 0x46C, 4, 0);
                break;
            case 2:
                Pl_chr_set_attr_default(self, 0x456, 4, 0);
                break;
            case 3:
                Pl_chr_set_attr_default(self, 0x46C, 6, 12);
                break;
            case 4:
                Pl_chr_set_attr_default(self, 0x474, 4, 0);
                break;
            case 5:
                Pl_chr_set_attr_default(self, 0x478, 4, 0);
                break;
            }
            self->field_0x310 = 0;
            eft029_set_half(self, 14);
            pl_act_set_motion_gate(self, 60);
            break;
        case 1:
            self->act_step_0x05 = 3;
            Pl_chr_set_attr_default(self, 0x46D, 8, 0);
            Pl_act_set_step_table(self, (u32)pl_weapon2_steps_charge, 0);
            break;
        }
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            Pl_chr_set_attr_default(self, 0x46C, 0, 14);
            self->field_0x310 = 0;
            eft029_set_half(self, 14);
            pl_act_set_motion_gate(self, 60);
            pl_act_arm_flags(self, 1);
        }
        break;
    case 2:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            Pl_chr_set_attr_default(self, 0x46D, 0, 0);
            pl_act_set_motion_gate(self, 1);
            Pl_act_set_step_table(self, (u32)pl_weapon2_steps_charge, 0);
        }
        break;
    case 3:
        pl_weapon2_charge_gauge_step(self);
        if (Pl_master_ck(self) == 1) {
            pl_act_gauge_gate(self, -1);
        }
        pl_weapon2_charge_release(self, 0, 0);
        break;
    }
}

/* The lunge: the kind's swing and attack; kinds 0, 2 and 3 push the actor forward along its heading by a cosine
 * ramp of the motion frame from frame 30 on. */
void pl_weapon2_act_lunge(_PLW* self, s32 kind)
{
    nw4r::math::VEC3 step;

    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        switch (kind) {
        case 0:
            Pl_chr_set_attr_default(self, 0x46F, 4, 0);
            Pl_act_set_step_table(self, (u32)pl_weapon2_steps_lunge_long, 0);
            pl_weapon2_attack_set(self, 14, 0);
            break;
        case 1:
            Pl_chr_set_attr_default(self, 0x451, 4, 0);
            Pl_act_set_step_table(self, (u32)pl_weapon2_steps_lunge, 0);
            pl_weapon2_attack_set(self, 6, 0);
            break;
        case 2:
            Pl_chr_set_attr_default(self, 0x451, 4, 0);
            Pl_act_set_step_table(self, (u32)pl_weapon2_steps_lunge, 0);
            pl_weapon2_attack_set(self, 6, 0);
            break;
        case 3:
            Pl_chr_set_attr_default(self, 0x46F, 4, 0);
            Pl_act_set_step_table(self, (u32)pl_weapon2_steps_lunge_long, 0);
            pl_weapon2_attack_set(self, 14, 0);
            break;
        case 4:
            Pl_chr_set_attr_default(self, 0x451, 2, 0);
            Pl_act_set_step_table(self, (u32)pl_weapon2_steps_lunge_timed, 0);
            pl_weapon2_attack_set(self, 6, 0);
            pl_act_timer_step(self);
            break;
        }
        Pl_act_set_motion(self, 0, 1, 0);
        pl_act_set_motion_gate(self, 60);
        break;
    case 1:
        if (((kind >= 2 && kind <= 3) || kind == 0) && Pl_frame_check(self, 2, 30.0f, 0.0f) == 1) {
            step.x = 0.0f;
            step.y = 0.0f;
            if (kind == 3) {
                step.z = 27.0f * cosf(6.2831855f * (90.0f * (pl_rig_get_motion_frame(self) / 24.0f)) / 360.0f);
            } else {
                step.z = 18.0f * cosf(6.2831855f * (90.0f * (pl_rig_get_motion_frame(self) / 24.0f)) / 360.0f);
            }
            rotVecY(&step, self->field_0x058);
            self->motion_pos_0x3C += step.x;
            self->motion_pos_0x44 += step.z;
        }
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 0, 4, 0);
        } else {
            pl_weapon2_hit_react(self, -1.0f);
        }
        break;
    }
}

#pragma push
#pragma opt_common_subs off
/* The shell shot: motion 0x452 with attack 8; at frame 74 the shell job fires its kind-0 shell. */
void pl_weapon2_act_shell_fire(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_chr_set_attr_default(self, 0x452, 2, 0);
        Pl_act_set_motion(self, 0, 1, 0);
        pl_weapon2_attack_set(self, 8, 0);
        pl_act_set_motion_gate(self, 60);
        Pl_act_set_step_table(self, (u32)pl_weapon2_steps_shell_fire, 0);
        break;
    case 1:
        if (Pl_frame_check(self, 0, 74.0f, 0.0f) == 1) {
            shell_set_func_ptr->method_0x4C(self, 0, shell_set_func_ptr);
        }
        pl_weapon2_hit_react(self, 80.0f);
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 0, 6, 0);
        }
        break;
    }
}
#pragma pop

/* The charge hold: motion 0x46B, then the gauge steps each frame; a master actor whose input tier is up turns to
 * the camera and releases the charge, otherwise it enters act 8. */
void pl_weapon2_act_charge_hold(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_chr_set_attr_default(self, 0x46B, 8, 0);
        Pl_act_set_motion(self, 0, 1, 0);
        pl_act_set_flag(self, 0xC0);
        Pl_act_set_step_table(self, (u32)pl_weapon2_steps_charge, 0);
        pl_act_arm_flags(self, 1);
    case 1:
        pl_weapon2_charge_gauge_step(self);
        if (Pl_master_ck(self) == 1) {
            pl_act_gauge_gate(self, -1);
            if (pl_act_param_tier_ck(self, 0) >= 1) {
                pl_act_set_cam_ang(self);
                pl_weapon2_charge_release(self, 1, 0);
            } else {
                pl_act_enter(self, 4, 8, 0x104);
            }
        }
        break;
    }
}

/* The rapid strikes: 2 + the charge level hits (at most 5), each with attacks 11/12, steered by the stick; the
 * last one finishes with motion 0x450 and attack 13. */
void pl_weapon2_act_rapid(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_chr_set_attr_default(self, 0x44F, 6, 0);
        self->field_0x006 = self->charge_level_0x312 + 2;
        if (self->field_0x006 >= 5) {
            self->field_0x006 = 5;
        }
        self->field_0x007 = 0;
        self->field_0x28 = 0;
        self->field_0x0A8 = (u16)self->field_0x058;
        pl_weapon2_attack_set(self, 10, 0);
        Pl_act_set_motion(self, 0, 1, 0);
        pl_act_set_motion_gate(self, 60);
        Pl_act_set_step_table(self, (u32)pl_weapon2_steps_rapid, 0);
        break;
    case 1:
        pl_act_set_motion_gate(self, 2);
        if (Pl_master_ck(self) == 1) {
            if (pl_stick_dir_ck(self, 0x800) == 1) {
                self->field_0x0A8 += 0xC0;
            } else if (pl_stick_dir_ck(self, 0x400) == 1) {
                self->field_0x0A8 -= 0xC0;
            }
        }
        if (Pl_frame_check(self, 0, 26.0f, 0.0f) == 1) {
            pl_weapon2_attack_set(self, 11, 0);
        }
        if (Pl_frame_check(self, 0, 52.0f, 0.0f) == 1) {
            pl_weapon2_attack_set(self, 12, 0);
        }
        if (Pl_frame_check(self, 0, 44.0f, 0.0f) == 1) {
            self->field_0x28++;
            if (--self->field_0x006 == 0) {
                self->act_step_0x05++;
                Pl_chr_set_attr_default(self, 0x450, 0, 0);
                self->field_0x0B6 += (u16)3;
                pl_weapon2_attack_set(self, 13, 0);
                Pl_act_set_step_table(self, 0, 0);
            } else if (self->field_0x28 >= 2) {
                Pl_act_set_step_table(self, (u32)pl_weapon2_steps_rapid_loop, 0);
            }
        }
        break;
    case 2:
        pl_act_set_motion_gate(self, 2);
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 0, 6, 0);
        } else {
            pl_weapon2_hit_react(self, 38.0f);
        }
        break;
    }
}

/* A single swing (motion 0x470, attack 15) checked against frame 30; back to the idle slot when it ends. */
void pl_weapon2_act_swing_f(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_chr_set_attr_default(self, 0x470, 4, 0);
        Pl_act_set_motion(self, 0, 1, 0);
        pl_weapon2_attack_set(self, 15, 0);
        pl_act_set_motion_gate(self, 60);
        Pl_act_set_step_table(self, (u32)pl_weapon2_steps_swing_f, 0);
        break;
    case 1:
        pl_weapon2_hit_react(self, 30.0f);
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 0, 6, 0);
        }
        break;
    }
}

/* A single swing (motion 0x46E, attack 16); back to the idle slot when it ends. */
void pl_weapon2_act_swing_g(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_chr_set_attr_default(self, 0x46E, 4, 0);
        Pl_act_set_motion(self, 0, 1, 0);
        pl_weapon2_attack_set(self, 16, 0);
        pl_act_set_motion_gate(self, 60);
        Pl_act_set_step_table(self, (u32)pl_weapon2_steps_swing_g, 0);
        break;
    case 1:
        pl_weapon2_hit_react(self, -1.0f);
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 0, 6, 0);
        }
        break;
    }
}

/* The alternate-form row act on `pl_weapon2_alt_rows_a` (motion set 3). */
void pl_weapon2_alt_act_row_a(_PLW* self, s32 kind)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 3, 1, 0);
        pl_weapon2_row_apply(self, 0, &pl_weapon2_alt_rows_a[kind], (u32)pl_weapon2_alt_steps_row_a);
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            pl_weapon2_row_apply(self, 1, &pl_weapon2_alt_rows_a[kind], (u32)pl_weapon2_alt_steps_row_a);
        }
        break;
    case 2:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 3, 6, 0);
        } else {
            pl_weapon2_hit_react(self, -1.0f);
        }
        break;
    }
}

/* The alternate-form row act on `pl_weapon2_alt_rows_b`: kind 1 drives the second step table. */
void pl_weapon2_alt_act_row_b(_PLW* self, s32 kind)
{
    switch (self->act_step_0x05) {
    case 0:
        Pl_act_set_motion(self, 3, 1, 0);
        self->field_0x28 = 0;
        self->act_step_0x05++;
        if (kind == 1) {
            pl_weapon2_row_apply(self, 0, &pl_weapon2_alt_rows_b[kind], (u32)pl_weapon2_alt_steps_row_b1);
        } else {
            pl_weapon2_row_apply(self, 0, &pl_weapon2_alt_rows_b[kind], (u32)pl_weapon2_alt_steps_row_b);
        }
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            if (kind == 1) {
                pl_weapon2_row_apply(self, 1, &pl_weapon2_alt_rows_b[kind], (u32)pl_weapon2_alt_steps_row_b1);
            } else {
                pl_weapon2_row_apply(self, 1, &pl_weapon2_alt_rows_b[kind], (u32)pl_weapon2_alt_steps_row_b);
            }
        }
        break;
    case 2:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 3, 6, 0);
        } else {
            pl_weapon2_hit_react(self, -1.0f);
        }
        break;
    }
}

/* The alternate-form lead-in swing: a wind-up motion (0x489), then motion 0x480 with attack 19. */
void pl_weapon2_alt_act_lead_swing(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 3, 1, 0);
        Pl_chr_set_attr_default(self, 0x489, 2, 0);
        pl_act_set_motion_gate(self, 27);
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            Pl_chr_set_attr_default(self, 0x480, 0, 38);
            pl_weapon2_attack_set(self, 19, 0);
            Pl_act_set_step_table(self, (u32)pl_weapon2_alt_steps_lead_swing, 0);
        }
        break;
    case 2:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 3, 6, 0);
        } else {
            pl_weapon2_hit_react(self, -1.0f);
        }
        break;
    }
}

/* The alternate-form row act on `pl_weapon2_alt_rows_c`: kind 0 drives the first step table. */
void pl_weapon2_alt_act_row_c(_PLW* self, s32 kind)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 3, 1, 0);
        if (kind == 0) {
            pl_weapon2_row_apply(self, 0, &pl_weapon2_alt_rows_c[kind], (u32)pl_weapon2_alt_steps_row_c);
        } else {
            pl_weapon2_row_apply(self, 0, &pl_weapon2_alt_rows_c[kind], (u32)pl_weapon2_alt_steps_row_c1);
        }
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            if (kind == 0) {
                pl_weapon2_row_apply(self, 1, &pl_weapon2_alt_rows_c[kind], (u32)pl_weapon2_alt_steps_row_c);
            } else {
                pl_weapon2_row_apply(self, 1, &pl_weapon2_alt_rows_c[kind], (u32)pl_weapon2_alt_steps_row_c1);
            }
        }
        break;
    case 2:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 3, 6, 0);
        } else {
            pl_weapon2_hit_react(self, -1.0f);
        }
        break;
    }
}

/* The alternate-form single motion (0x4F7) with its step table; back to the slot-4 motion when it ends. */
void pl_weapon2_alt_act_step_motion(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 3, 0, 0);
        Pl_chr_set_attr_default(self, 0x4F7, 0, 0);
        Pl_act_set_step_table(self, (u32)pl_weapon2_alt_steps_step_motion, 0);
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 3, 4, 0);
        }
        break;
    }
}

/* The alternate-form back swing: a wind-up motion (0x49A), then motion 0x488 with the reversed attack 29. */
void pl_weapon2_alt_act_back_swing(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 3, 1, 0);
        self->field_0x18 = 1;
        Pl_chr_set_attr_default(self, 0x49A, 2, 0);
        pl_act_set_motion_gate(self, 60);
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            Pl_chr_set_attr_default(self, 0x488, 0, 14);
            pl_weapon2_attack_set(self, -29, 0);
            Pl_act_set_step_table(self, (u32)pl_weapon2_alt_steps_back_swing, 0);
        }
        break;
    case 2:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 3, 6, 0);
        } else {
            pl_weapon2_hit_react(self, -1.0f);
        }
        break;
    }
}

/* The alternate-form charge act: kinds 0 and 2-5 play their wind-up motion, kind 1 goes straight to the hold; the
 * hold steps the gauge and releases it through the alternate stage list. */
void pl_weapon2_alt_act_charge(_PLW* self, s32 kind)
{
    do {
        switch (self->act_step_0x05) {
        case 0:
            self->act_step_0x05 = 1;
            self->field_0x18 = 1;
            pl_act_clear_flag5bb(self);
            Pl_act_set_motion(self, 3, 1, 0);
            self->field_0x28 = 0;
            pl_act_arm_flags(self, 1);
            switch (kind) {
            case 0:
            case 2:
            case 3:
            case 4:
            case 5:
                self->act_step_0x05 = 2;
                switch (kind) {
                case 2:
                    Pl_chr_set_attr_default(self, 0x495, 4, 0);
                    break;
                case 3:
                    Pl_chr_set_attr_default(self, 0x493, 4, 0);
                    break;
                case 4:
                    Pl_chr_set_attr_default(self, 0x499, 4, 0);
                    break;
                case 5:
                    pl_atk_act_flag_set(self, 1);
                default:
                    Pl_chr_set_attr_default(self, 0x482, 4, 0);
                    break;
                }
                self->field_0x310 = 0;
                eft029_set_half(self, 14);
                pl_act_set_motion_gate(self, 60);
                continue;
            case 1:
                self->act_step_0x05 = 3;
                Pl_chr_set_attr_default(self, 0x483, 4, 0);
                Pl_act_set_step_table(self, (u32)pl_weapon2_alt_steps_charge, 0);
                break;
            default:
                continue;
            }
            break;
        case 1:
            if (Pl_motion_end_ck(self) == 1) {
                self->act_step_0x05++;
                Pl_chr_set_attr_default(self, 0x482, 0, 14);
                self->field_0x310 = 0;
                eft029_set_half(self, 14);
                pl_act_set_motion_gate(self, 60);
                pl_act_arm_flags(self, 1);
            }
            continue;
        case 2:
            if (Pl_motion_end_ck(self) == 1) {
                self->act_step_0x05++;
                Pl_chr_set_attr_default(self, 0x483, 0, 0);
                pl_act_set_motion_gate(self, 1);
                Pl_act_set_step_table(self, (u32)pl_weapon2_alt_steps_charge, 0);
            }
            continue;
        case 3:
            break;
        default:
            continue;
        }
        pl_weapon2_charge_gauge_step(self);
        if (Pl_master_ck(self) == 1) {
            pl_act_gauge_gate(self, -1);
        }
        pl_weapon2_charge_release(self, 0, 1);
    } while (0);
}

/* The alternate-form charge hold: motion 0x484, then the gauge steps each frame; a master actor whose input tier is
 * up turns to the camera, adjusts the guard gauge and releases the charge, otherwise it enters act 40. */
void pl_weapon2_alt_act_charge_hold(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_chr_set_attr_default(self, 0x484, 8, 0);
        Pl_act_set_motion(self, 3, 1, 0);
        pl_act_set_flag(self, 0xC0);
        Pl_act_set_step_table(self, (u32)pl_weapon2_alt_steps_charge, 0);
        pl_act_arm_flags(self, 1);
    case 1:
        pl_weapon2_charge_gauge_step(self);
        if (Pl_master_ck(self) == 1) {
            pl_act_gauge_gate(self, -1);
            if (pl_act_param_tier_ck(self, 0) >= 1) {
                pl_camera_heading_update(self);
                pl_act_guard_gauge_adjust(self, 0xC16D, 0x3E94, 0x2B, 0x2C);
                pl_weapon2_charge_release(self, 1, 1);
            } else {
                pl_act_enter(self, 4, 40, 0x184);
            }
        }
        break;
    }
}

/* The alternate-form lunge on `pl_weapon2_alt_rows_lunge`: kind 2 drives the timed step table; kind 1 pushes the
 * actor forward by the cosine ramp from frame 30 on. */
void pl_weapon2_alt_act_lunge(_PLW* self, s32 kind)
{
    nw4r::math::VEC3 step;

    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 3, 1, 0);
        if (kind == 2) {
            pl_weapon2_row_apply(self, 0, &pl_weapon2_alt_rows_lunge[kind], (u32)pl_weapon2_alt_steps_lunge_timed);
            pl_act_timer_step(self);
        } else {
            pl_weapon2_row_apply(self, 0, &pl_weapon2_alt_rows_lunge[kind], (u32)pl_weapon2_alt_steps_lunge);
        }
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            if (kind != 2) {
                pl_weapon2_row_apply(self, 1, &pl_weapon2_alt_rows_lunge[kind], (u32)pl_weapon2_alt_steps_lunge);
            } else {
                pl_weapon2_row_apply(self, 1, &pl_weapon2_alt_rows_lunge[kind],
                                     (u32)pl_weapon2_alt_steps_lunge_timed);
            }
        }
        break;
    case 2:
        if (kind == 1 && Pl_frame_check(self, 2, 30.0f, 0.0f) == 1) {
            step.x = 0.0f;
            step.y = 0.0f;
            step.z = 18.0f * cosf(6.2831855f * (90.0f * (pl_rig_get_motion_frame(self) / 24.0f)) / 360.0f);
            rotVecY(&step, self->field_0x058);
            self->motion_pos_0x3C += step.x;
            self->motion_pos_0x44 += step.z;
        }
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 3, 6, 0);
        } else {
            pl_weapon2_hit_react(self, -1.0f);
        }
        break;
    }
}

/* The alternate-form lunge with attack 23: kind 1 pushes the actor forward by the cosine ramp from frame 30 on. */
void pl_weapon2_alt_act_lunge_b(_PLW* self, s32 kind)
{
    nw4r::math::VEC3 step;

    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 3, 1, 0);
        Pl_chr_set_attr_default(self, 0x486, 2, 0);
        Pl_act_set_step_table(self, (u32)pl_weapon2_alt_steps_lunge_b, 0);
        pl_act_set_motion_gate(self, 60);
        pl_weapon2_attack_set(self, 23, 0);
        break;
    case 1:
        if (kind == 1 && Pl_frame_check(self, 2, 30.0f, 0.0f) == 1) {
            step.x = 0.0f;
            step.y = 0.0f;
            step.z = 18.0f * cosf(6.2831855f * (90.0f * (pl_rig_get_motion_frame(self) / 24.0f)) / 360.0f);
            rotVecY(&step, self->field_0x058);
            self->motion_pos_0x3C += step.x;
            self->motion_pos_0x44 += step.z;
        }
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 3, 6, 0);
        } else {
            pl_weapon2_hit_react(self, -1.0f);
        }
        break;
    }
}

#pragma push
#pragma opt_common_subs off
/* The alternate-form shell shot (attack 24): kind 1 lunges like `pl_weapon2_alt_act_lunge_b`, and at frame 74 the
 * shell job fires its kind-1 shell. */
void pl_weapon2_alt_act_shell_fire(_PLW* self, s32 kind)
{
    nw4r::math::VEC3 step;

    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 3, 1, 0);
        Pl_chr_set_attr_default(self, 0x487, 2, 0);
        Pl_act_set_step_table(self, (u32)pl_weapon2_alt_steps_shell_fire, 0);
        pl_act_set_motion_gate(self, 60);
        pl_weapon2_attack_set(self, 24, 0);
        break;
    case 1:
        if (kind == 1 && Pl_frame_check(self, 2, 30.0f, 0.0f) == 1) {
            step.x = 0.0f;
            step.y = 0.0f;
            step.z = 18.0f * cosf(6.2831855f * (90.0f * (pl_rig_get_motion_frame(self) / 24.0f)) / 360.0f);
            rotVecY(&step, self->field_0x058);
            self->motion_pos_0x3C += step.x;
            self->motion_pos_0x44 += step.z;
        }
        if (Pl_frame_check(self, 0, 74.0f, 0.0f) == 1) {
            shell_set_func_ptr->method_0x4C(self, 1, shell_set_func_ptr);
        }
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 3, 6, 0);
        } else {
            pl_weapon2_hit_react(self, -1.0f);
        }
        break;
    }
}
#pragma pop

/* The alternate-form rapid strikes (`pl_weapon2_act_rapid` with motions 0x48A/0x48B and attacks 31-34). */
void pl_weapon2_alt_act_rapid(_PLW* self)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_chr_set_attr_default(self, 0x48A, 6, 0);
        self->field_0x006 = self->charge_level_0x312 + 2;
        if (self->field_0x006 >= 5) {
            self->field_0x006 = 5;
        }
        self->field_0x007 = 0;
        self->field_0x28 = 0;
        self->field_0x0A8 = (u16)self->field_0x058;
        pl_weapon2_attack_set(self, 34, 0);
        Pl_act_set_motion(self, 3, 1, 0);
        pl_act_set_motion_gate(self, 60);
        Pl_act_set_step_table(self, (u32)pl_weapon2_alt_steps_rapid, 0);
        break;
    case 1:
        pl_act_set_motion_gate(self, 2);
        if (Pl_master_ck(self) == 1) {
            if (pl_stick_dir_ck(self, 0x800) == 1) {
                self->field_0x0A8 += 0xC0;
            } else if (pl_stick_dir_ck(self, 0x400) == 1) {
                self->field_0x0A8 -= 0xC0;
            }
        }
        if (Pl_frame_check(self, 0, 26.0f, 0.0f) == 1) {
            pl_weapon2_attack_set(self, 31, 0);
        }
        if (Pl_frame_check(self, 0, 52.0f, 0.0f) == 1) {
            pl_weapon2_attack_set(self, 32, 0);
        }
        if (Pl_frame_check(self, 0, 44.0f, 0.0f) == 1) {
            self->field_0x28++;
            if (--self->field_0x006 == 0) {
                self->act_step_0x05++;
                Pl_chr_set_attr_default(self, 0x48B, 0, 0);
                self->field_0x0B6 += (u16)3;
                pl_weapon2_attack_set(self, 33, 0);
                Pl_act_set_step_table(self, 0, 0);
            } else if (self->field_0x28 >= 2) {
                Pl_act_set_step_table(self, (u32)pl_weapon2_alt_steps_rapid_loop, 0);
            }
        }
        break;
    case 2:
        pl_act_set_motion_gate(self, 2);
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 3, 6, 0);
        } else {
            pl_weapon2_hit_react(self, -1.0f);
        }
        break;
    }
}

/* The alternate-form row act on `pl_weapon2_alt_rows_d`. */
void pl_weapon2_alt_act_row_d(_PLW* self, s32 kind)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 3, 1, 0);
        pl_weapon2_row_apply(self, 0, &pl_weapon2_alt_rows_d[kind], (u32)pl_weapon2_alt_steps_row_d);
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            pl_weapon2_row_apply(self, 1, &pl_weapon2_alt_rows_d[kind], (u32)pl_weapon2_alt_steps_row_d);
        }
        break;
    case 2:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 3, 6, 0);
        } else {
            pl_weapon2_hit_react(self, -1.0f);
        }
        break;
    }
}

/* The alternate-form row act on `pl_weapon2_alt_rows_e`. */
void pl_weapon2_alt_act_row_e(_PLW* self, s32 kind)
{
    switch (self->act_step_0x05) {
    case 0:
        self->act_step_0x05++;
        Pl_act_set_motion(self, 3, 1, 0);
        pl_weapon2_row_apply(self, 0, &pl_weapon2_alt_rows_e[kind], (u32)pl_weapon2_alt_steps_row_e);
        break;
    case 1:
        if (Pl_motion_end_ck(self) == 1) {
            self->act_step_0x05++;
            pl_weapon2_row_apply(self, 1, &pl_weapon2_alt_rows_e[kind], (u32)pl_weapon2_alt_steps_row_e);
        }
        break;
    case 2:
        if (Pl_motion_end_ck(self) == 1) {
            Pl_act_set_motion_slot(self, 3, 6, 0);
        } else {
            pl_weapon2_hit_react(self, -1.0f);
        }
        break;
    }
}

/* The row tables and rapid-fire step tables, defined after their acts and before the dispatcher (its jump table
 * follows them in `.data`). */
ShellAtkRow pl_weapon2_rows_a[4] = {
    {0xFFFF, 0, 0, 0x0, 60, 0x44D, 4, 0, 1},
    {0x475, 4, 0, 0x0, 60, 0x44D, 0, 14, 1},
    {0x476, 4, 0, 0x0, 60, 0x44D, 0, 18, 1},
    {0x477, 4, 10, 0x0, 60, 0x44D, 0, 18, 1},
};

ShellAtkRow pl_weapon2_rows_b[3] = {
    {0xFFFF, 0, 0, 0x0, 27, 0x44E, 4, 0, 2},
    {0x455, 8, 4, 0x0, 0, 0x44E, 0, 16, 26},
    {0xFFFF, 0, 0, 0x0, 27, 0x44E, 6, 18, 2},
};

ShellAtkRow pl_weapon2_rows_c[2] = {{0x459, 0, 0, 0x0, 28, 0x457, 0, 32, 4}, {0xFFFF, 0, 0, 0x0, 28, 0x457, 0, 0, 27}};

u32 pl_weapon2_steps_rapid[11] = {
    0x04000014, 0x10000019, 0x00020000, 0x00000000, 0x002C002C, 0x03E7FF00,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_steps_rapid_loop[12] = {
    0x04000013, 0x10000019, 0x00020000, 0x00000000, 0x002C002C, 0x03E7FF00,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

ShellAtkRow pl_weapon2_alt_rows_a[4] = {
    {0xFFFF, 0, 0, 0x0, 60, 0x47F, 2, 0, 17},
    {0x496, 4, 0, 0x0, 60, 0x47F, 0, 14, 17},
    {0x497, 4, 0, 0x0, 60, 0x47F, 0, 18, 17},
    {0x498, 4, 0, 0x0, 60, 0x47F, 0, 14, 17},
};

ShellAtkRow pl_weapon2_alt_rows_b[3] = {
    {0xFFFF, 0, 0, 0x0, 27, 0x480, 2, 0, 18},
    {0x494, 4, 0, 0x0, 27, 0x480, 0, 38, 18},
    {0xFFFF, 0, 0, 0x0, 27, 0x480, 10, 20, 18},
};

ShellAtkRow pl_weapon2_alt_rows_c[2] = {{0x492, 4, 0, 0x0, 28, 0x481, 0, 24, 21}, {0xFFFF, 0, 0, 0x0, 28, 0x481, 4, 0, 30}};

ShellAtkRow pl_weapon2_alt_rows_lunge[3] = {
    {0xFFFF, 0, 0, 0x0, 60, 0x485, 2, 0, 22},
    {0xFFFF, 0, 0, 0x0, 60, 0x485, 2, 0, 22},
    {0x49B, 4, 0, 0x0, 60, 0x485, 0, 16, 22},
};

u32 pl_weapon2_alt_steps_rapid[11] = {
    0x04000033, 0x10800019, 0x00020000, 0x00000000, 0x002C002C, 0x03E7FF00,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_rapid_loop[11] = {
    0x04000034, 0x10800019, 0x00020000, 0x00000000, 0x002C002C, 0x03E7FF00,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

ShellAtkRow pl_weapon2_alt_rows_d[2] = {{0xFFFF, 0, 0, 0x0, 60, 0x488, 4, 0, 25}, {0xFFFF, 0, 0, 0x0, 60, 0x488, 4, 0, 25}};

ShellAtkRow pl_weapon2_alt_rows_e[1] = {{0xFFFF, 0, 0, 0x0, 60, 0x48C, 4, 0, 28}};

/* The weapon-2 act dispatcher: the actor's act number picks its handler (an unknown act returns to the idle slot);
 * afterwards a charged shell motion plays the charge-level shell sounds. */
void pl_weapon2_act_dispatch(_PLW* self)
{
    nw4r::math::VEC3 pos;
    s32 motion;
    s32 stage;

    switch (self->act_no) {
    case 0:
        pl_weapon2_act_row_a(self, 0);
        break;
    case 1:
        pl_weapon2_act_row_b(self, 0);
        break;
    case 2:
        pl_weapon2_act_row_b(self, 1);
        break;
    case 3:
        pl_weapon2_act_lead_swing(self);
        break;
    case 4:
        pl_weapon2_act_row_c(self, 0);
        break;
    case 5:
        pl_weapon2_act_step_motion(self);
        break;
    case 6:
        pl_weapon2_act_back_swing(self);
        break;
    case 7:
        pl_weapon2_act_charge(self, 0);
        break;
    case 8:
        pl_weapon2_act_charge(self, 1);
        break;
    case 9:
        pl_weapon2_act_charge(self, 2);
        break;
    case 10:
        pl_weapon2_act_charge(self, 3);
        break;
    case 11:
        pl_weapon2_act_lunge(self, 0);
        break;
    case 12:
        pl_weapon2_act_lunge(self, 1);
        break;
    case 13:
        pl_weapon2_act_lunge(self, 3);
        break;
    case 14:
        pl_weapon2_act_lunge(self, 2);
        break;
    case 15:
        pl_weapon2_act_lunge(self, 4);
        break;
    case 16:
        pl_weapon2_act_shell_fire(self);
        break;
    case 17:
        pl_weapon2_act_charge_hold(self);
        break;
    case 18:
        pl_weapon2_act_rapid(self);
        break;
    case 19:
        pl_weapon2_act_row_c(self, 1);
        break;
    case 20:
        pl_weapon2_act_swing_f(self);
        break;
    case 21:
        pl_weapon2_act_swing_g(self);
        break;
    case 22:
        pl_weapon2_alt_act_row_a(self, 0);
        break;
    case 23:
        pl_weapon2_alt_act_row_b(self, 0);
        break;
    case 24:
        pl_weapon2_alt_act_row_b(self, 1);
        break;
    case 25:
        pl_weapon2_alt_act_lead_swing(self);
        break;
    case 26:
        pl_weapon2_alt_act_row_c(self, 0);
        break;
    case 27:
        pl_weapon2_alt_act_step_motion(self);
        break;
    case 28:
        pl_weapon2_alt_act_back_swing(self);
        break;
    case 29:
        pl_weapon2_alt_act_charge(self, 0);
        break;
    case 30:
        pl_weapon2_alt_act_charge_hold(self);
        break;
    case 31:
        pl_weapon2_alt_act_lunge(self, 0);
        break;
    case 32:
        pl_weapon2_alt_act_lunge(self, 1);
        break;
    case 33:
        pl_weapon2_alt_act_lunge_b(self, 0);
        break;
    case 34:
        pl_weapon2_alt_act_lunge_b(self, 1);
        break;
    case 35:
        pl_weapon2_alt_act_shell_fire(self, 0);
        break;
    case 36:
        pl_weapon2_alt_act_rapid(self);
        break;
    case 37:
        pl_weapon2_alt_act_row_d(self, 0);
        break;
    case 38:
        pl_weapon2_act_charge(self, 4);
        break;
    case 39:
        pl_weapon2_act_charge(self, 5);
        break;
    case 40:
        pl_weapon2_alt_act_charge(self, 1);
        break;
    case 41:
        pl_weapon2_alt_act_charge(self, 2);
        break;
    case 42:
        pl_weapon2_alt_act_charge(self, 3);
        break;
    case 43:
        pl_weapon2_alt_act_charge(self, 4);
        break;
    case 44:
        pl_weapon2_act_row_a(self, 1);
        break;
    case 45:
        pl_weapon2_act_row_a(self, 2);
        break;
    case 46:
        pl_weapon2_act_row_a(self, 3);
        break;
    case 47:
        pl_weapon2_alt_act_row_a(self, 1);
        break;
    case 48:
        pl_weapon2_alt_act_row_a(self, 2);
        break;
    case 49:
        pl_weapon2_alt_act_row_a(self, 3);
        break;
    case 50:
        pl_weapon2_alt_act_lunge(self, 2);
        break;
    case 52:
        pl_weapon2_alt_act_row_c(self, 1);
        break;
    case 51:
        pl_weapon2_alt_act_row_e(self, 0);
        break;
    case 53:
        pl_weapon2_act_row_b(self, 2);
        break;
    case 54:
        pl_weapon2_alt_act_row_b(self, 2);
        break;
    case 55:
        pl_weapon2_act_charge(self, 6);
        break;
    case 56:
        pl_weapon2_alt_act_charge(self, 5);
        break;
    default:
        Pl_act_set_motion_slot(self, 0, 4, 0);
        break;
    }
    motion = Get_motion_no(self);
    if ((motion >= 0x483 && motion <= 0x484) || motion == 0x46B || motion == 0x46D) {
        stage = pl_charge_stage2_get(self);
        if (stage != 0) {
            if (stage == 1) {
                pl_impact_pos_get(self, &pos);
                shell_se_req(self->field_0xAFC, &pos, 13, self->chunk_ofs);
            } else {
                pl_impact_pos_get(self, &pos);
                shell_se_req(self->field_0xAFC, &pos, 14, self->chunk_ofs);
            }
        }
    }
}

/* The step tables `Pl_act_set_step_table` is handed (byte-coded records, written as words), with the kind-2 tables
 * `Pl/pl_act_step.cpp` reads. */
u32 pl_weapon2_steps_row_a[33] = {
    0x04000009, 0x00000016, 0x001C0000, 0x00000000, 0x00360000, 0x00000400,
    0x00021000, 0x00190002, 0x00000000, 0x0000002C, 0x004A0000, 0x0000000F,
    0x00008016, 0x003E0000, 0x00000001, 0x00320000, 0x00000000, 0x00100000,
    0x8016003F, 0x00000000, 0x00010032, 0x00000000, 0x00000008, 0x00008016,
    0x00190000, 0x00000001, 0x00320000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000,
};

/* Written as halfwords, its trailing zero halfword dropped: retail's object starts 4-aligned after a predecessor that
 * ends off an 8-byte boundary, and MWCC 8-aligns every initialised object whose size is a multiple of 8, so the
 * object is not the full 0x70-byte run the map row covers (playbook 146; the alignment fill supplies the tail). */
u16 pl_weapon2_steps_row_b[55] = {
    0x0400, 0x0003, 0x0000, 0x0019, 0x0002, 0x0000, 0x0000, 0x0000, 0x003C, 0x0058, 0x0000, 0x0000,
    0x000F, 0x0000, 0x8016, 0x003E, 0x0000, 0x0000, 0x0001, 0x0050, 0x0000, 0x0000, 0x0000, 0x0010,
    0x0000, 0x8016, 0x003F, 0x0000, 0x0000, 0x0001, 0x0050, 0x0000, 0x0000, 0x0000, 0x0008, 0x0000,
    0x8016, 0x0019, 0x0000, 0x0000, 0x0001, 0x0050, 0x0000, 0x0000, 0xFF00, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
};

u32 pl_weapon2_steps_row_b1[33] = {
    0x04000026, 0x00000016, 0x001C0000, 0x00000000, 0x003C0058, 0x00000400,
    0x00040000, 0x00190002, 0x00000000, 0x0000003C, 0x00580000, 0x0000000F,
    0x00008016, 0x003E0000, 0x00000001, 0x00500000, 0x00000000, 0x00100000,
    0x8016003F, 0x00000000, 0x00010050, 0x00000000, 0x00000008, 0x00008016,
    0x00190000, 0x00000001, 0x00500000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000,
};

u32 pl_weapon2_steps_lead[11] = {
    0x04000004, 0x10000019, 0x00020000, 0x00000000, 0x003A0000, 0x0000FF00,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_steps_lead_swing[33] = {
    0x04000026, 0x00000016, 0x001C0000, 0x00000000, 0x00000058, 0x00000400,
    0x00041000, 0x00190002, 0x00000000, 0x00000000, 0x00580000, 0x0000000F,
    0x00008016, 0x003E0000, 0x00000001, 0x00500000, 0x00000000, 0x00100000,
    0x8016003F, 0x00000000, 0x00010050, 0x00000000, 0x00000008, 0x00008016,
    0x00190000, 0x00000001, 0x00500000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_steps_row_c[28] = {
    0x04000027, 0x00000016, 0x001C0000, 0x00000000, 0x0046005A, 0x00000000,
    0x000F0000, 0x8016003E, 0x00000000, 0x00010066, 0x00000000, 0x00000010,
    0x00008016, 0x003F0000, 0x00000001, 0x00660000, 0x00000000, 0x00080000,
    0x80160019, 0x00000000, 0x00010066, 0x00000000, 0xFF000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_steps_row_c1[22] = {
    0x0000000F, 0x00008016, 0x003E0000, 0x00000001, 0x00660000, 0x00000000,
    0x00100000, 0x8016003F, 0x00000000, 0x00010066, 0x00000000, 0x00000008,
    0x00008016, 0x00190000, 0x00000001, 0x00660000, 0x0000FF00, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_steps_back_swing[33] = {
    0x0400002D, 0x00000019, 0x00030000, 0x00000000, 0x00280038, 0x00000400,
    0x00351000, 0x00190002, 0x00000000, 0x00000028, 0x00380000, 0x0000000F,
    0x00008016, 0x003E0000, 0x00000001, 0x00280000, 0x00000000, 0x00100000,
    0x8016003F, 0x00000000, 0x00010028, 0x00000000, 0x00000008, 0x00008016,
    0x00190000, 0x00000001, 0x00280000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_steps_swing_g[33] = {
    0x0400002D, 0x00000019, 0x00030000, 0x00000000, 0x00280038, 0x00000400,
    0x00351000, 0x00190002, 0x00000000, 0x00000028, 0x00380000, 0x0000000F,
    0x00008016, 0x003E0000, 0x00000001, 0x00280000, 0x00000000, 0x00100000,
    0x8016003F, 0x00000000, 0x00010028, 0x00000000, 0x00000008, 0x00008016,
    0x00190000, 0x00000001, 0x00280000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_steps_charge[22] = {
    0x0000001E, 0x00008000, 0x00030000, 0x00000024, 0x00000000, 0x00000000,
    0x00080000, 0x80160019, 0x00000000, 0x00010000, 0x00000000, 0x04000011,
    0x01008008, 0x00000000, 0x00000002, 0x00000000, 0x0000FF00, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_steps_lunge[33] = {
    0x0400002C, 0x00000019, 0x00030000, 0x00000000, 0x00260038, 0x00000400,
    0x00150000, 0x00190002, 0x00000000, 0x00000026, 0x00380000, 0x0000000F,
    0x00008016, 0x003E0000, 0x00000001, 0x002A0000, 0x00000000, 0x00100000,
    0x8016003F, 0x00000000, 0x0001002A, 0x00000000, 0x00000008, 0x00008016,
    0x00190000, 0x00000001, 0x002A0000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_steps_lunge_timed[33] = {
    0x0400002C, 0x00000019, 0x00030000, 0x00000000, 0x00260038, 0x00000400,
    0x00150000, 0x00190002, 0x00000000, 0x00000026, 0x00380000, 0x0000000F,
    0x00008016, 0x003E0000, 0x00000001, 0x002A0000, 0x00000000, 0x00100000,
    0x8016003F, 0x00000000, 0x0001002A, 0x00000000, 0x00000008, 0x00008016,
    0x00190000, 0x00000001, 0x002A0000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_steps_lunge_long[34] = {
    0x0400002E, 0x10000019, 0x00030000, 0x00000000, 0x0036004A, 0x00000400,
    0x002E1000, 0x00190002, 0x00000000, 0x00000036, 0x004A0000, 0x0000000F,
    0x00008016, 0x003E0000, 0x00000001, 0x00360000, 0x00000000, 0x00100000,
    0x8016003F, 0x00000000, 0x00010036, 0x00000000, 0x00000008, 0x00008016,
    0x00190000, 0x00000001, 0x00360000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_steps_shell_fire[22] = {
    0x0000000F, 0x00008016, 0x003E0000, 0x00000001, 0x00620000, 0x00000000,
    0x00100000, 0x8016003F, 0x00000000, 0x00010062, 0x00000000, 0x00000008,
    0x00008016, 0x00190000, 0x00000001, 0x00620000, 0x0000FF00, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_steps_swing_f[22] = {
    0x0000000F, 0x00008016, 0x003E0000, 0x00000001, 0x005A0000, 0x00000000,
    0x00100000, 0x8016003F, 0x00000000, 0x0001005A, 0x00000000, 0x00000008,
    0x00008016, 0x00190000, 0x00000001, 0x005A0000, 0x0000FF00, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_steps_step_motion[12] = {
    0x0400000F, 0x40000019, 0x00060000, 0x00000000, 0x00200000, 0x001EFF00,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_row_a[44] = {
    0x04000029, 0x00000016, 0x001C0000, 0x00000000, 0x00320050, 0x00000400,
    0x00181080, 0x00190002, 0x00000000, 0x00000032, 0x00500000, 0x00000064,
    0x00808016, 0x00400000, 0x00000017, 0x00320000, 0x00000000, 0x00650080,
    0x80160041, 0x00000000, 0x00010032, 0x00000000, 0x00000019, 0x00808016,
    0x00440000, 0x00000001, 0x00320000, 0x00000000, 0x001A0080, 0x80160045,
    0x00000000, 0x00010032, 0x00000000, 0x0000001B, 0x00808016, 0x00190000,
    0x00000001, 0x00320000, 0x0000FF00, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_row_b[40] = {
    0x04000019, 0x00800019, 0x00020000, 0x00000000, 0x003C0058, 0x00000000,
    0x00640080, 0x80160040, 0x00000000, 0x00170050, 0x00000000, 0x00000065,
    0x00808016, 0x00410000, 0x00000001, 0x00500000, 0x00000000, 0x00190080,
    0x80160044, 0x00000000, 0x00010050, 0x00000000, 0x0000001A, 0x00808016,
    0x00450000, 0x00000001, 0x00500000, 0x00000000, 0x001B0080, 0x80160019,
    0x00000000, 0x00010050, 0x00000000, 0xFF000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_row_b1[44] = {
    0x0400002A, 0x00800016, 0x001C0000, 0x00000000, 0x003C0058, 0x00000400,
    0x001A0080, 0x00190002, 0x00000000, 0x0000003C, 0x00580000, 0x00000064,
    0x00808016, 0x00400000, 0x00000017, 0x00500000, 0x00000000, 0x00650080,
    0x80160041, 0x00000000, 0x00010050, 0x00000000, 0x00000019, 0x00808016,
    0x00440000, 0x00000001, 0x00500000, 0x00000000, 0x001A0080, 0x80160045,
    0x00000000, 0x00010050, 0x00000000, 0x0000001B, 0x00808016, 0x00190000,
    0x00000001, 0x00500000, 0x0000FF00, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_lead_swing[44] = {
    0x0400002A, 0x00800016, 0x001C0000, 0x00000000, 0x003C0058, 0x00000400,
    0x001A1080, 0x00190002, 0x00000000, 0x0000003C, 0x00580000, 0x00000064,
    0x00808016, 0x00400000, 0x00000017, 0x00500000, 0x00000000, 0x00650080,
    0x80160041, 0x00000000, 0x00010050, 0x00000000, 0x00000019, 0x00808016,
    0x00440000, 0x00000001, 0x00500000, 0x00000000, 0x001A0080, 0x80160045,
    0x00000000, 0x00010050, 0x00000000, 0x0000001B, 0x00808016, 0x00190000,
    0x00000001, 0x00500000, 0x0000FF00, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_row_c[39] = {
    0x0400002B, 0x00800016, 0x001C0000, 0x00000000, 0x0046005A, 0x00000000,
    0x00640080, 0x80160040, 0x00000000, 0x00170066, 0x00000000, 0x00000065,
    0x00808016, 0x00410000, 0x00000001, 0x00660000, 0x00000000, 0x00190080,
    0x80160044, 0x00000000, 0x00010066, 0x00000000, 0x0000001A, 0x00808016,
    0x00450000, 0x00000001, 0x00660000, 0x00000000, 0x001B0080, 0x80160019,
    0x00000000, 0x00010066, 0x00000000, 0xFF000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_row_c1[33] = {
    0x00000064, 0x00808016, 0x00400000, 0x00000017, 0x00660000, 0x00000000,
    0x00650080, 0x80160041, 0x00000000, 0x00010066, 0x00000000, 0x00000019,
    0x00808016, 0x00440000, 0x00000001, 0x00660000, 0x00000000, 0x001A0080,
    0x80160045, 0x00000000, 0x00010066, 0x00000000, 0x0000001B, 0x00808016,
    0x00190000, 0x00000001, 0x00660000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_step_motion[12] = {
    0x04000032, 0x40800019, 0x00060000, 0x00000000, 0x00200000, 0x001EFF00,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_back_swing[44] = {
    0x04000030, 0x00800019, 0x00030000, 0x00000000, 0x00320046, 0x00000400,
    0x00361080, 0x00190002, 0x00000000, 0x00000032, 0x00460000, 0x00000064,
    0x00808016, 0x00400000, 0x00000017, 0x00320000, 0x00000000, 0x00650080,
    0x80160041, 0x00000000, 0x00010032, 0x00000000, 0x00000019, 0x00808016,
    0x00440000, 0x00000001, 0x00320000, 0x00000000, 0x001A0080, 0x80160045,
    0x00000000, 0x00010032, 0x00000000, 0x0000001B, 0x00808016, 0x00190000,
    0x00000001, 0x00320000, 0x0000FF00, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_row_d[44] = {
    0x04000030, 0x00800019, 0x00030000, 0x00000000, 0x00320046, 0x00000400,
    0x00361080, 0x00190002, 0x00000000, 0x00000032, 0x00460000, 0x00000064,
    0x00808016, 0x00400000, 0x00000017, 0x00320000, 0x00000000, 0x00650080,
    0x80160041, 0x00000000, 0x00010032, 0x00000000, 0x00000019, 0x00808016,
    0x00440000, 0x00000001, 0x00320000, 0x00000000, 0x001A0080, 0x80160045,
    0x00000000, 0x00010032, 0x00000000, 0x0000001B, 0x00808016, 0x00190000,
    0x00000001, 0x00320000, 0x0000FF00, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_charge[18] = {
    0x0000001B, 0x00808016, 0x00190000, 0x00000001, 0x00000000, 0x00000400,
    0x001E0180, 0x80080000, 0x00000000, 0x00020000, 0x00000000, 0xFF000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_lunge[44] = {
    0x0400002F, 0x00800019, 0x00030000, 0x00000000, 0x00260038, 0x00000400,
    0x00250080, 0x00190002, 0x00000000, 0x00000026, 0x00380000, 0x00000064,
    0x00808016, 0x00400000, 0x00000017, 0x002A0000, 0x00000000, 0x00650080,
    0x80160041, 0x00000000, 0x0001002A, 0x00000000, 0x00000019, 0x00808016,
    0x00440000, 0x00000001, 0x002A0000, 0x00000000, 0x001A0080, 0x80160045,
    0x00000000, 0x0001002A, 0x00000000, 0x0000001B, 0x00808016, 0x00190000,
    0x00000001, 0x002A0000, 0x0000FF00, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_lunge_timed[44] = {
    0x0400002F, 0x00800019, 0x00030000, 0x00000000, 0x00260038, 0x00000400,
    0x00250080, 0x00190002, 0x00000000, 0x00000026, 0x00380000, 0x00000064,
    0x00808016, 0x00400000, 0x00000017, 0x002A0000, 0x00000000, 0x00650080,
    0x80160041, 0x00000000, 0x0001002A, 0x00000000, 0x00000019, 0x00808016,
    0x00440000, 0x00000001, 0x002A0000, 0x00000000, 0x001A0080, 0x80160045,
    0x00000000, 0x0001002A, 0x00000000, 0x0000001B, 0x00808016, 0x00190000,
    0x00000001, 0x002A0000, 0x0000FF00, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_lunge_b[44] = {
    0x04000031, 0x10800019, 0x00030000, 0x00000000, 0x003C0050, 0x00000400,
    0x00311080, 0x00190002, 0x00000000, 0x0000003C, 0x00500000, 0x00000064,
    0x00808016, 0x00400000, 0x00000017, 0x00400000, 0x00000000, 0x00650080,
    0x80160041, 0x00000000, 0x00010040, 0x00000000, 0x00000019, 0x00808016,
    0x00440000, 0x00000001, 0x00400000, 0x00000000, 0x001A0080, 0x80160045,
    0x00000000, 0x00010040, 0x00000000, 0x0000001B, 0x00808016, 0x00190000,
    0x00000001, 0x00400000, 0x0000FF00, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_shell_fire[33] = {
    0x00000064, 0x00808016, 0x00400000, 0x00000017, 0x00620000, 0x00000000,
    0x00650080, 0x80160041, 0x00000000, 0x00010062, 0x00000000, 0x00000019,
    0x00808016, 0x00440000, 0x00000001, 0x00620000, 0x00000000, 0x001A0080,
    0x80160045, 0x00000000, 0x00010062, 0x00000000, 0x0000001B, 0x00808016,
    0x00190000, 0x00000001, 0x00620000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000
};

u32 pl_weapon2_alt_steps_row_e[33] = {
    0x00000064, 0x00808016, 0x00400000, 0x00000017, 0x00320000, 0x00000000,
    0x00650080, 0x80160041, 0x00000000, 0x00010032, 0x00000000, 0x00000019,
    0x00808016, 0x00440000, 0x00000001, 0x00320000, 0x00000000, 0x001A0080,
    0x80160045, 0x00000000, 0x00010032, 0x00000000, 0x0000001B, 0x00808016,
    0x00190000, 0x00000001, 0x00320000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000
};

u32 pl_flinch_steps_kind2[11] = {
    0x04000007, 0x00000016, 0x001C0000, 0x00000000, 0x00280000, 0x0000FF00,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_evade_steps_kind2[11] = {
    0x0400001D, 0x00800016, 0x001C0000, 0x00000000, 0x00440000, 0x0000FF00,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

u32 pl_steps_kind2[99] = {
    0x890000F8, 0x00008000, 0x00000000, 0x0000002F, 0x00000000, 0x00000600,
    0x001B0000, 0x80000000, 0x00000000, 0x00120000, 0x00000000, 0x0600002B,
    0x00008000, 0x00000000, 0x0000002A, 0x00000000, 0x00000600, 0x003F0000,
    0x80000000, 0x00000000, 0x002B0000, 0x00000000, 0x00000014, 0x00108000,
    0x00000000, 0x00000027, 0x00000000, 0x00000000, 0x001E0000, 0x80000003,
    0x00000000, 0x00240000, 0x00000000, 0x000000A6, 0x00008016, 0x00340000,
    0x00000031, 0x00000000, 0x00000000, 0x00B10000, 0x80160034, 0x00000000,
    0x00320000, 0x00000000, 0x00000004, 0x00000017, 0x000E0000, 0x00000000,
    0x00000000, 0x00000000, 0x00030000, 0x0016000D, 0x00000000, 0x00000000,
    0x00000000, 0x84000002, 0x00008016, 0x001C0000, 0x00000000, 0x00000000,
    0x00000400, 0x00010000, 0x00190000, 0x00000000, 0x00000000, 0x00000000,
    0x04000000, 0x00000019, 0x00010000, 0x00000000, 0x00000000, 0x00000000,
    0x00080000, 0x80160004, 0x00000000, 0x00010000, 0x00000000, 0x8B0000FA,
    0x00008000, 0x00000000, 0x0000002E, 0x00000000, 0x00000100, 0x000A0000,
    0xC0090000, 0x00000000, 0x40240000, 0x00000000, 0x01000000, 0x0000C009,
    0x00000000, 0x00004002, 0x00000000, 0x0000FF00, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000
};

u32 pl_steps_kind2_slot3[77] = {
    0x890000F7, 0x00008000, 0x00000000, 0x0000002F, 0x00000000, 0x00000600,
    0x00230000, 0x80000000, 0x00000000, 0x00120000, 0x00000000, 0x0000009E,
    0x00108000, 0x00000000, 0x00000027, 0x00000000, 0x00000000, 0x00530000,
    0x0017000E, 0x00000000, 0x00000000, 0x00000000, 0x0000002E, 0x00000016,
    0x000D0000, 0x00000000, 0x00000000, 0x00008400, 0x00040000, 0x8016001C,
    0x00000000, 0x00000000, 0x00000000, 0x04000017, 0x00800019, 0x00000000,
    0x00000000, 0x00000000, 0x00000400, 0x00160080, 0x00190001, 0x00000000,
    0x00000000, 0x00000000, 0x00000017, 0x0000801C, 0x00200000, 0x00000016,
    0x00000000, 0x00000000, 0x00180000, 0x001C0021, 0x00000000, 0x00000000,
    0x00000000, 0x0000001B, 0x00808016, 0x00190000, 0x00000001, 0x00000000,
    0x00008B00, 0x00F90000, 0x80000000, 0x00000000, 0x002E0000, 0x00000000,
    0x01000006, 0x0080C009, 0x00000000, 0x0000401C, 0x00000000, 0x0000FF00,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
};

} /* extern "C" */
