/*
 * 0x8004C9A0..0x8004CAD8 (312 B) - the user-data equipment-slot selector.
 *
 * One function. It is handed the game's user-data block, an equipment-pool index and a one-byte out
 * flag, and writes that index into the per-category "selected equipment" slot the record's kind
 * belongs to.  The sibling 0x8004CAD8 (`set_slot_none`) is the exact inverse (it clears the same slots
 * to 0xFFFF); `userdata_equip_box_add_new` allocates the pool record whose index this function stores, and
 * `Gunner_opt_ok_ck` (Pl band, 0x8027F0C4) gates the kind-0xB (bowgun) case.
 *
 * NAMES. The file name `equip_record_wear` comes from the code (the one function it holds).  No `__FILE__` string (the
 *   range's `.data` run is the switch jump table `jumptable_80581544` only; the function calls no OSPanic/Panic) and
 *   the runtime dump answers `zz_004c9a0_` (a placeholder).  Registered in the game-root `main` lib at `src/`.
 *
 * FLAGS. `#pragma peephole off` (retail keeps the element address `addi r7,r6,0xE00; lbz r0,0(r7)` unfused, where the
 *   pass makes it `lbzu`; playbook 39).  The pool index is a `u16` parameter: the narrowing (`clrlwi r0,r4,16`) goes to
 *   the pool lookup only and the stores keep the raw register.
 */
#include "pl.h"

/* The game's user-data block, `get_userdata()` (0x8004D120, unregistered band) returns
 * `system_w.field_0x95C` as this.  Only the fields this unit touches are modelled.  The equipment pool
 * at +0xE00 holds `userdata_box_pages_get() * 100` records (4/6/8 item boxes x 100); `sound/fn_800D7F54.cpp`'s
 * `_UserData` view reaches +0x3E03, so the block continues past the pool.  The two views should be
 * merged into one header (rule 1 follow-up; see the outbox).
 * size: 0x3380 (at least; the sound view extends it to 0x3E04) */
typedef struct UserData {
    /* +0x000 */ u8 pad_0x000[0x8C];
    /* +0x08C */ u16 equip_sel[9]; /* per-category selected pool index; 0xFFFF = nothing selected */
    /* +0x09E */ u8 pad_0x09E[0xE00 - 0x09E];
    /* +0xE00 */ _EQUIP equip[0x320]; /* the equipment pool `userdata_equip_box_add_new` allocates from */
} UserData;

/* `Gunner_opt_ok_ck` (Pl band, 0x8027F0C4): true when the record is a kind-0xB (bowgun) whose +0x2
 * id is 0x11 or 0x13.  Rule 9: declared through its real signature, never the mangled spelling. */
int Gunner_opt_ok_ck(_EQUIP* equip);

/* Selects `index` into the slot the record's kind belongs to.  Returns 0 when the kind selects
 * nothing (0 or > 15), 1 otherwise; `*out` reports the transition the caller reacts to (1 = a kind-0xB
 * record left the gunner slot, 2 = a kind-0xB record entered it). */
#pragma peephole off
extern "C" int equip_record_wear(UserData* self, u16 index, u8* out) {
    *out = 0;
    _EQUIP* equip = &self->equip[index];

    switch (equip->kind) {
    case 0:
        return 0;
    case 1:
        self->equip_sel[3] = index;
        break;
    case 2:
        self->equip_sel[4] = index;
        break;
    case 3:
        self->equip_sel[5] = index;
        break;
    case 4:
        self->equip_sel[6] = index;
        break;
    case 5:
        self->equip_sel[7] = index;
        break;
    case 6:
        self->equip_sel[8] = index;
        break;
    case 7:
    case 8:
    case 9:
    case 10:
    case 14:
    case 15:
        if (self->equip[self->equip_sel[0]].kind == 0xb) {
            *out = 1;
        }
        self->equip_sel[0] = index;
        self->equip_sel[1] = 0xffff;
        self->equip_sel[2] = 0xffff;
        break;
    case 11:
        if (self->equip[self->equip_sel[0]].kind != 0xb) {
            *out = 2;
        }
        self->equip_sel[0] = index;
        if (!Gunner_opt_ok_ck(equip)) {
            self->equip_sel[1] = 0xffff;
            self->equip_sel[2] = 0xffff;
        }
        break;
    case 12:
        self->equip_sel[1] = index;
        break;
    case 13:
        self->equip_sel[2] = index;
        break;
    default:
        return 0;
    }
    return 1;
}
