/* Pl/pl_act_class2.h - the declarations `Pl/pl_act_class2.cpp` owns that other units use (docs/plan.md 6.5 rule 2). */
#ifndef MHTRI_PL_PL_ACT_CLASS2_H
#define MHTRI_PL_PL_ACT_CLASS2_H

#include "types.h"

struct _PLW;

#ifdef __cplusplus
extern "C" {
#endif

/* 0x80284474 - the player's charge stage for the second weapon class (`ef/eft029_fx.cpp` reads it). */
u8 pl_charge_stage2_get(struct _PLW* plw);

/* One 18-byte attack row of a weapon-2 row act: `mode` selects which half of the motion/parameter fields
 * applies. size: 0x12 (`mulli ...,<kind>,18` at every call site) */
typedef struct ShellAtkRow {
    /* +0x00 */ u16 mode;       /* the motion when `mode == 0xFFFF` picks the second field set, the
                                 * row's alternate-selector when the caller asks for kind 1 */
    /* +0x02 */ s16 value_0x02; /* second set: the motion's first argument */
    /* +0x04 */ s16 value_0x04; /* second set: the motion's second argument */
    /* +0x06 */ u16 add_0x06;   /* second set: frames added to the actor's own frame counters */
    /* +0x08 */ s16 gate_0x08;  /* > 0 arms the motion gate (`pl_act_set_motion_gate`) with this value */
    /* +0x0A */ u16 motion_0x0A;  /* first set: the motion `Pl_chr_set_attr_default` sets */
    /* +0x0C */ s16 param_0x0C;   /* first set: the motion's first argument */
    /* +0x0E */ s16 param_0x0E;   /* first set: the motion's second argument */
    /* +0x10 */ s16 attack_0x10;  /* first set: the attack value `pl_weapon2_attack_set` is run with */
} ShellAtkRow;

/* The unit's `.data` tables (0x805C9568-0x805CB060) and `.sdata` id list: the hit table its attack entries walk and its `.sdata` id list, the two charge-stage act lists, the
 * `ShellAtkRow` tables its row acts index by kind, and the step tables `Pl_act_set_step_table` is handed. */
extern u32 pl_weapon2_hit_table[];
extern u32* pl_weapon2_hit_ids[2];
extern u16 pl_weapon2_charge_acts_a[6];
extern u16 pl_weapon2_charge_acts_b[6];
extern ShellAtkRow pl_weapon2_rows_a[];
extern ShellAtkRow pl_weapon2_rows_b[];
extern ShellAtkRow pl_weapon2_rows_c[];
extern ShellAtkRow pl_weapon2_alt_rows_a[];
extern ShellAtkRow pl_weapon2_alt_rows_b[];
extern ShellAtkRow pl_weapon2_alt_rows_c[];
extern ShellAtkRow pl_weapon2_alt_rows_lunge[];
extern ShellAtkRow pl_weapon2_alt_rows_d[];
extern ShellAtkRow pl_weapon2_alt_rows_e[];
extern u32 pl_weapon2_steps_rapid[];
extern u32 pl_weapon2_steps_rapid_loop[];
extern u32 pl_weapon2_alt_steps_rapid[];
extern u32 pl_weapon2_alt_steps_rapid_loop[];
extern u32 pl_weapon2_steps_row_a[];
/* halfwords: see the definition */
extern u16 pl_weapon2_steps_row_b[];
extern u32 pl_weapon2_steps_row_b1[];
extern u32 pl_weapon2_steps_lead[];
extern u32 pl_weapon2_steps_lead_swing[];
extern u32 pl_weapon2_steps_row_c[];
extern u32 pl_weapon2_steps_row_c1[];
extern u32 pl_weapon2_steps_back_swing[];
extern u32 pl_weapon2_steps_swing_g[];
extern u32 pl_weapon2_steps_charge[];
extern u32 pl_weapon2_steps_lunge[];
extern u32 pl_weapon2_steps_lunge_timed[];
extern u32 pl_weapon2_steps_lunge_long[];
extern u32 pl_weapon2_steps_shell_fire[];
extern u32 pl_weapon2_steps_swing_f[];
extern u32 pl_weapon2_steps_step_motion[];
extern u32 pl_weapon2_alt_steps_row_a[];
extern u32 pl_weapon2_alt_steps_row_b[];
extern u32 pl_weapon2_alt_steps_row_b1[];
extern u32 pl_weapon2_alt_steps_lead_swing[];
extern u32 pl_weapon2_alt_steps_row_c[];
extern u32 pl_weapon2_alt_steps_row_c1[];
extern u32 pl_weapon2_alt_steps_step_motion[];
extern u32 pl_weapon2_alt_steps_back_swing[];
extern u32 pl_weapon2_alt_steps_row_d[];
extern u32 pl_weapon2_alt_steps_charge[];
extern u32 pl_weapon2_alt_steps_lunge[];
extern u32 pl_weapon2_alt_steps_lunge_timed[];
extern u32 pl_weapon2_alt_steps_lunge_b[];
extern u32 pl_weapon2_alt_steps_shell_fire[];
extern u32 pl_weapon2_alt_steps_row_e[];

/* 0x805CAD48 / 0x805CAD74: the step tables the guard-break and evade acts hand Pl_act_set_step_table for weapon kind 2 */
extern u32 pl_flinch_steps_kind2[];
extern u32 pl_evade_steps_kind2[];
/* 0x80286DF8: the class-2 weapon act dispatcher */
void pl_weapon2_act_dispatch(struct _PLW* self);
/* 0x805CADA0 / 0x805CAF2C: the attack-range step tables for weapon kind 2 (default, and kind_0x09 == 3) */
extern u32 pl_steps_kind2[];
extern u32 pl_steps_kind2_slot3[];

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_PL_PL_ACT_CLASS2_H */
