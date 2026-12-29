/* Pl/pl_act_class456.h - the declarations `Pl/pl_act_class456.cpp` owns that other units use (docs/plan.md 6.5 rule 2). */
#ifndef MHTRI_PL_PL_ACT_CLASS456_H
#define MHTRI_PL_PL_ACT_CLASS456_H

#include "types.h"

struct _PLW;

#ifdef __cplusplus
extern "C" {
#endif

/* The weapon-4/5/6 attack entry's hit table and `.sdata` id list (a *sized* id list is what makes MWCC address it
 * through r13, the target's `@sda21` form). */
extern u32 pl_weapon456_hit_table[];
extern u32* pl_weapon456_hit_ids[1];

/* One fire-motion row of the weapon-4/5/6 fire act: the fire motion and its aim pair. size: 0x6 */
typedef struct PlGunFireMotion {
    /* +0x0 */ u16 motion;
    /* +0x2 */ u16 up_motion;
    /* +0x4 */ u16 down_motion;
} PlGunFireMotion;

/* The weapon-4/5/6 tables: the melee step tables per weapon class, the two forms' fire-motion rows and fire step
 * tables, the crouch fire's frame counts per ammo and its two follow-up act lists. */
extern u32 pl_weapon456_steps_melee_4[];
extern u32 pl_weapon456_steps_melee_5[];
extern u32 pl_weapon456_steps_melee_6[];
extern u32 pl_weapon456_alt_steps_melee_4[];
extern u32 pl_weapon456_alt_steps_melee_56[];
extern PlGunFireMotion pl_weapon456_fire_motions[];
extern PlGunFireMotion pl_weapon456_alt_fire_motions[];
extern u32 pl_weapon456_fire_steps_5[];
extern u32 pl_weapon456_fire_steps_6[];
extern u32 pl_weapon456_alt_fire_steps[];
extern s32 pl_weapon456_crouch_frames[];
extern u16 pl_weapon456_crouch_acts[3];
extern u16 pl_weapon456_alt_crouch_acts[3];

/* 0x802872E4 (0x48): latches +0x276 while a magazine is loaded and the scan rows hold the id-252 row. */
void pl_gun_guard_row_latch(struct _PLW* self);
/* 0x8028732C (0x60): 1 when the actor's scan rows (+0x318) hold a kind-4 row with id 252. */
u32 pl_scan_rows_id252_ck(struct _PLW* self);
/* 0x80288848: the class-4-6 weapon act dispatcher */
void pl_weapon456_act_dispatch(struct _PLW* self);
/* 0x805CB894 / 0x805CBA64: the two scan-row tables (`_PLW`+0x318) during which weapon kinds 4-6 guard any hit (the
 * first written as halfwords: see its definition) */
extern u16 pl_scan_rows_guard_a[];
extern u32 pl_scan_rows_guard_b[];

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_PL_PL_ACT_CLASS456_H */
