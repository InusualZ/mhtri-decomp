/*
 * quest/arenatask.cpp - the arena task band: the arena mode's own `.brres` texture load, its runtime
 * acdata -> `_arena_eq_data` conversion, the task `ArenaSelExec` (0x80041A34) installs, and the
 * per-player arena setup the task drives.
 *
 * `.text` 0x804459DC..0x80448404 (20 functions, 10792 B), extab 0x8001DE9C..0x8001DF24, extabindex 0x8003EB20..0x8003EBEC.
 * Definitions follow `.text` address order (the object is a permutation of the target once the unit flips).
 * Module `quest` and file
 * name `arenatask.cpp` are class-1 evidence: `.data` 0x80607390 is the bare `__FILE__` string
 * "arenatask.cpp", and its only referrer is `arena_resource_load` (0x804459E4).
 *
 * SEAM - registered edges 0x804459E4 / 0x80448404; the internal extent is NOT proven:
 *   - left: 0x804459E4 starts the band's own `.data` (0x80607210) and `.sdata` (0x80793B28) runs; the
 *     accessor `arena_lsp_data_get` before it reads `arena_lsp_data_adrs`, so it is a candidate first function.
 *   - right: 0x80448404 begins the save-file module; the unit's `__sinit` (0x80448358) builds
 *     this band's two `.bss` vector arrays, so the cut is exactly there.
 *   - unproven internal cut 0x80446990: the band's `.data` (0x806073B8, 0x806073E0) and `.bss` (0x806E4078,
 *     0x806E4090) tail runs tile a second object under that cut; `tudiscover.py` has no strong cut there.
 *
 * DATA (claimed in `splits.txt`, rule 12; `datagap.py --unit quest/arenatask --mode both`):
 *   - `.data` 9920 B, byte-identical to the target.  `arena_stage_config` (0x24E0) is a verbatim
 *     transcription: ten `ArenaStageRecord`s (four `_arena_eq_data` each), internals not decoded.  The
 *     emission order is load-bearing: stage config, then the table, then the functions' literals, then
 *     the two small runs at the end of the file.
 *   - `.sdata` 95 of 96 B (the target keeps one pad byte after `icon01` that MWCC does not emit).
 *   - `.bss` 0x806E3E10..0x806E40C0 (688 B): emitted as five sized definitions at the foot of the file
 *     (`arena_user_data_buf`, `arena_work`, `arena_draw_func`, `arena_camera_vec`, `arena_light_vec`).  The
 *     definitions must follow every body: above them MWCC addresses the objects through one `...bss.0` base
 *     (`arena_task` 83.50 -> 80.73 %), which the target does not do.
 *   - `.sbss` 8 of 20 B (`que_info` and `arena_lsp_data_adrs`, defined at the foot; the other 12 claimed bytes
 *     have no reference in the DOL), `.sdata2` 0 of 56 B (naming the pool needs float literals, which makes
 *     the 100 % camera/vec functions' relocations anonymous) are not emitted; `.ctors` is the
 *     compiler's `__sinit` word (the two vector arrays are defined with `VEC3(x, y, z)` initialisers).
 *   - the orphan census lists `stage_w` (0x806B87C0, shared by four units, so not claimable here) and
 *     `multi_arena_clr_time` (shared with `quest/quest_entry`); `dataclaim.py --fixpoint` has nothing to claim.
 *   - The object emits 10916 B of text: `arena_result_next` is 12 B under, and
 *     four emitted inline helpers add 136 B. Extab and extabindex are 152 B and 228 B, against 136 B and 204 B in retail.
 *
 * FLAGS. arena_equip_color_set takes a scoped `#pragma dont_inline on`: retail calls the implicit
 *   `_GXColor::operator=` (`__as__8_GXColorFRC8_GXColor`, 0x8004C4F0) for each `GXColor` assignment, which inlines
 *   without it.
 * FLAGS. `#pragma opt_lifetimes off` scoped to `arena_result_next` (same size, raises its row).
 * NAMES: real names from the map/dump where they exist; the rest are GUESSES from the bodies -
 *   `arena_camera_vec`, `arena_light_vec`, `arena_user_data_buf` (0x100-byte records selected by
 *   `chunk_ofs << 8`), `arena_player_offset_table`, `arena_stage_config`, `arena_texture_names`,
 *   `arena_resource_info`, `_PLW`'s `user_profile_*`, `ArenaEqSlot::stage_col_0x04`/`stage_row_0x05`, and
 *   the `SystemWork`/`ArenaWork`/`ArenaEqSlot` fields marked GUESS at their declarations (the state/phase/step
 *   bytes, the cursor/limit pairs, the ready and grid flags, the blink and sync counters).  The 37 callee names
 *   an earlier pass gave the map are in the map; the four
 *   other `arena_game_task` callees are `snd_bank_layout` (0x800EF7D8, lays the six sound bank tables
 *   out) and `scene_se_bank_load` (0x800EF9C0, loads a scene's SE bank) from `sound/fn_800EF7D8.cpp`'s bodies,
 *   `isSessionStartDone` (0x804344A0, tests `net_ctrl_wk` +0xC153, which the start request's completion
 *   callback sets) and `net_session_abort_start` (0x80434800, clears +0x98 and raises pending action 8) from
 *   their callers, all four GUESSES.  `PadButtons` (the 0x74-byte button block at `PlayerPad` +0x2C0) is new.
 *   `lb_sub1d_send`'s flag is declared `u8` in `lobby/lb_sub0a_send.h` (the owner's `s8` adds an `extsb`).
 *
 * LOAD-BEARING SOURCE SHAPES (measured; do not re-derive):
 *   - `arena_eqdata_apply`: `switch (slot->kind_0x08)`, not `switch (kind)` (99.48 -> 100 %).
 *   - `arena_equip_color_set`: `piece` declared before `i`, `piece++, i++` in that order, the RGB565 pack
 *     written `((r << 8) | (g * 8)) | (b >> 3)`, `(u8)` around the class call, `rgb` before `rgba`.
 *   - `arena_quest_info_build`: `ArenaQuestInfo::time_0x10`/`clear_limit_0x14` are 32-bit fields (the
 *     target stores both with `stw`, `lha`/`lhzx` widen to 32 bits), `column` computed inside the loop body, every row store spelt
 *     `que_info->row_0x00[index]` so `que_info` is reloaded after each byte store.
 *   - `arena_player_init`: `0xF778` is a `u16` local; `(u32)Get_motion_no(plw) < 700`; `i++, plw++`.
 *   - `arena_eqdata_from_userdata`: `chunk_ofs % 4`, the else branch re-assigns `buf`, `work` is a local
 *     for `&arena_work`; both packed words are byte-wise on the `vsuser` side.
 *   - `arena_result_next`: index the first slot loop and advance the slot pointer in the ready-mask loop.
 *     Retail's remainder of the unrolled ready-mask loop re-forms `&work->slot_0x14[i]` from `work`; indexing that loop
 *     (`slots[i]` 98.93 at retail's size, `work->slot_0x14[i]` 97.11, -4 B) measures below the pointer walk.
 *     A separate counter in the network loop gives it retail's r24.
 *   - `arena_task`: `task->wait_0x0C--` (not `wait - 1`), `(other == 0) & 0xFF` for the second slot index.
 *     Signed step tests and two one-shot loops share the Vs entry. Online re-entry breaks
 *     out of setup, while a game result other than 1 breaks past the Vs entry. Retail
 *     sign-extends the occupied slot count (0..4) in r3 and passes it to player_count_set
 *     without masking. An s8 local and parameter recover extsb, cmpwi and bgt.
 *   - `arena_resource_load`: `#pragma pool_data off` around it (retail materialises each data address with its
 *     own `lis`/`addi`; pooled, MWCC shares one `...data.0` base, 91.30 -> 96.31 %), `name` declared first and
 *     `for (i = 0, name = ...)` (99.37 -> 100 %).
 *   - `arena_game_task`: the player count is an `s32` narrowed by `(s16)` at each use (retail keeps the raw
 *     value in a register and re-extends it per loop; an `s16` local scores 95.50 -> 96.90 % lower), the
 *     early exits are `break` (a `return 0` adds a branch), `buttons` is a `u32` (a `u16` narrows on the
 *     assignment), the stage index uses a named row offset (`row * cols`, then `+ col`), the copy
 *     loop of phase 0's case 1 takes a per-iteration `slot_i = &work->slot_0x14[i]` (indexing folds the
 *     +0x14 into the displacements), the equip picker loop of state 0's phase 2 counts with its own
 *     `player` (with `i` the counter is a frontend temporary that colours first and `work` loses r31),
 *     `moved_col` is declared before `moved_row`, and `lb_sub1d_send` takes a `u8` flag.
 *   - `arena_light_init`: the first colour is read as `*(colors = arena_light_colors)`; a separate assignment and
 *     `colors[0]` folds the table symbol into that load (99.88 -> 100 %).
 *   - the stage table is indexed through `((const ArenaStageRecord*)arena_stage_config)[stage]` at the
 *     point of use; hoisting it to a local of `arena_vs_mode_enter` moves `arena_task` to 79.89 %.
 *
 * FLAGS: `cflags_menu` (`-O3 -inline noauto -opt nopeephole -Cpp_exceptions on`, Wii/1.3), the lib of
 * the link neighbours `quest/quest_entry.cpp` and `quest/quest_entry.cpp`.  17 of the 19 functions carry
 * an extab record (all but the two leaf setters); C++ because `dl_acdata_to_ar_eqdata` is a mangled name.
 *
 * RESIDUALS:
 *   - `arena_game_task` (4000 B, 99.803 %, up from 99.80 %): the player-count ternary and
 *     declaration order put the count in r23 and recover retail's network picker allocation.
 *     Keeping the mode read on the second arm of the button test allows its reuse in the
 *     following branch. The first register difference is the equipment slot base at +0x184
 *     (r22 here, r20 in retail). The equipment picker loop and stage index also differ in
 *     register allocation.
 *   - `arena_result_next` (1220 of 1232 B, 98.98 %, up from 97.85 % with the same object comparison):
 *     `optimization_level 4` hoists the item loop's CTR count and saves r23 as in retail. The slot setup
 *     and unrolled ready-mask loop now match. At the ready-mask tail, retail derives a fresh slot
 *     pointer in r5 from the index and work pointer. The candidate continues with r29 and omits
 *     the three address instructions. All 30 relocation types, destinations and addends agree.
 *   - `get_move_work_max` comes from its owner's `u32` declaration (owner ruling 2026-12-30); `arena_player_init`
 *     holds the count in a `u16` local and stays at 100 %, no residual.
 *   - `lb_sub1d_send`: `lobby/lb_sub0a_send.h` declares `u8 flag` (no `extsb`), the owner defines `s8 flag`; making the
 *     owner `u8` drops it 100 -> 95.4 %, so the rule 2 split stays.
 *   - `StageMapView` (`unsplit/stage.h`) duplicates `StageRuntime`'s +0xBC5/+0xBC6 bytes: `stage/fn_802B2AA0.h`
 *     cannot be included beside `pl.h` (both redefine `_GXChannelID` and `MHchar`, verified by compiling both).
 * NAMES. GUESS (from each body and its callers): arena_lsp_data_get
 * RESIDUALS. `arena_result_next`: indexing the ready-mask loop (`slots[i]`) gives retail's 1232 B but scores
 *   98.93, because the unrolled body copies `slots` into r3 and the remainder recomputes from `slots`. Retail
 *   steps r29 in place and recomputes from `work`. `work->slot_0x14[i]` drops the `slots` copy that retail
 *   keeps (97.11). The scoped `opt_*` variants on either form measure lower.
 * RESIDUALS. `arena_result_next`: re-pointing `slots` at `work->slot_0x14` before the ready-mask loop, or a fresh
 *   `slot` pointer for it, measures 95.58.  A second scoped-pragma sweep (`peephole off`/`on`, `scheduling off`, `opt_strength_reduction off`, `opt_dead_code off`) leaves the open rows unchanged.
 */

#include "types.h"
#include "nw4r/math.h"
#include "pl.h"                 /* the `_PLW` move-work record the arena task drives */
#include "quest/arenatask.h"    /* the owner's own header: this band's data + records (rule 2) */
#include "ef/fn_800CDB2C.h"     /* `my_player_no` + the move-work accessors (the owner's header) */
#include "face_tex.h"        /* `arena_userdata_apply`, `subTransSetPrio` (the owner's header, rule 2) */
#include "userdata_util.h"        /* `get_vsUser_work` and the `ResTex`/`ResPltt` handle helpers (the owner's header, rule 2) */
#include "Pl/fn_802693C4.h"     /* `Get_motion_no` / `Pl_chr_setX` (the owner's header, rule 2) */
#include "nw4r/math.h" /* nw4r::math::VEC3 (rule 1) */
#include "Runtime.PPCEABI.H/memcpy.h" /* `memcpy` (the owner's header, rule 2) */
#include "Runtime.PPCEABI.H/memset.h" /* `memset` (the owner's header, rule 2) */
#include "menu/get_pop_dat_ptr.h"  /* `get_arena_cfg` (the owner header, rule 2) */
#include "light/light.h"        /* `set_amblight`/`make_dir_light2` (the owner header, rule 2) */
#include "Pl/fn_8027D684.h"     /* the equip colour accessors (the owner's header, rule 2) */
#include "g3d/g3d_camera_types.h" /* `nw4r::g3d::Camera` (the owner's header, rule 2) */
#include "g3d/g3d_scnroot.h"    /* `nw4r::g3d::ScnRoot` (the owner's header, rule 2) */
#include "g3d/g3d_anmscn.h"    /* `nw4r::g3d::Camera::PostureInfo` (the owner's header, rule 2) */
#include "camera/fn_802B5C58.h" /* `camera_position_set` (the owner's header, rule 2) */
#include "mh3_pad.h"            /* `word_copy_return_dst`, `TaskSlot` (the owner's header, rule 2) */
#include "unsplit/g3d.h"        /* `pRoot`, the g3d scene root (unowned: band header) */
#include "menu/menu_infomation.h" /* `equip_list_page_count` (the owner's header, rule 2) */
#include "nw_resource.h"      /* the resource loader entry points (the owner's header, rule 2) */
#include "draw_shape.h"       /* `set_arena_idx`, the `ResFile` handle setters (the owner's header, rule 2) */
#include "g3d/g3d_resfile.h" /* `nw4r::g3d::ResFile` (the owner's header, rule 2) */
#include "g3d/g3d_resshp.h"     /* `nw4r::g3d::ResTex` (the owner's header, rule 2) */
#include "quest/quest_entry.h"   /* `get_move_work_adrs`, `get_userdata`, `quest_init` (the owner's header, rule 2) */
#include "Network/network_pat_control.h" /* the net control accessors (the owner's header, rule 2) */
#include "unsplit/lobby.h"     /* `lb_param_w`, `Psw` (unowned: band header) */
#include "sound/fn_800EF7D8.h"  /* `title_bgm_load`, `title_se_load` (the owner's header, rule 2) */
#include "sound/fn_800E3CBC.h"  /* `prim_init_all` (the owner's header, rule 2) */
#include "sound/fn_800F2A94.h"  /* `bgm_stop_all` (the owner's header, rule 2) */
#include "sound/fn_800D7F54.h"  /* `sysSE_req`, `sound_frame_entry` (the owner's header, rule 2) */
#include "screen_filter.h"        /* `fade_set` (the owner's header, rule 2) */
#include "Pl/fn_80262940.h"     /* `set_max_player` (the owner's header, rule 2) */
#include "ai/fn_802D44F4.h"     /* `ai_npc_reaction_forward` (the owner's header, rule 2) */
#include "unsplit/Network.h"    /* the session close entry points (unowned: band header) */
#include "unsplit/unknown.h"   /* `system_w` (unowned: band header) */
#include "menu/menu_message.h"  /* the `menu_cursor_step*` family (the owner's header, rule 2) */
#include "sound/fn_800E46E8.h"  /* `PlayStream` (the owner's header, rule 2) */
#include "lobby/lb_sub0a_send.h" /* the lobby link senders and entry checks (the owner's leaf header, rule 2) */
#include "Pl/pl_yure.h"         /* `yure_move` (the owner's header, rule 2) */
#include "Pl/fn_80288CEC.h"     /* `pl_motion_set` (the owner's header, rule 2) */
#include "unsplit/stage.h"      /* `stage_w` (unowned: band header) */
#include "stage/stg_w.h"
#include "mh3_pad/Psw.h"        /* `Psw` (the owner's header, rule 2) */
#include "mh3_pad/Screen_w.h"   /* `Screen_w` (the owner's header, rule 2) */



/* 0x800CFAD0 - the move-work record count of slot `index` (`u16`); declared here until the divergent
 * views of it in other headers are swept (see the unit header). */
#include "ef/get_move_work_max.h" /* get_move_work_max (rule 2) */

/* The arena stage configuration table (`arena_stage_config`, `.data` 0x80604D30, 0x24E0 B):
 * ten 0x3B0-byte records, one per arena stage, indexed by `arena_work.stage_0x0C`.
 *
 * TRANSCRIPTION, not a reconstruction: the record internals are not settled (the field names,
 * their widths and every table inside them are still unknown - only its two indexes are measured,
 * `stage_0x0C * 0x3B0` and the two `(u16 id, u16 value)` runs the records end with), so the bytes
 * are copied verbatim out of the DOL rather than guessed at.  It is emitted because this unit
 * claimed the run (rule 12) and a claim means the object carries the bytes; a later pass that
 * settles the structure replaces this array with it and must keep the byte total (0x24E0). */
u32 arena_stage_config[2360] = {
    0x08000020, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x05000003, 0x00000000, 0x00000000, 0x01000002, 0x00000000, 0x00000000, 0x03000015,
    0x00000000, 0x00000000, 0x0200001E, 0x00000000, 0x00000000, 0x04000003, 0x00000000, 0x00000000,
    0x06000000, 0x00000000, 0x00000000, 0x00620014, 0x000D000A, 0x002D000A, 0x001F0001, 0x000B0005,
    0x00020002, 0x00010002, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x09000028, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x05000000, 0x00000000, 0x00000000, 0x0100000E,
    0x00000000, 0x00000000, 0x0300000F, 0x00000000, 0x00000000, 0x0200000B, 0x00000000, 0x00000000,
    0x04000009, 0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x00620014, 0x000D000A,
    0x001A000A, 0x00320001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0A00002A, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x05000079,
    0x00000000, 0x00000000, 0x01000006, 0x00000000, 0x00000000, 0x03000007, 0x00000000, 0x00000000,
    0x02000005, 0x00000000, 0x00000000, 0x04000007, 0x00000000, 0x00000000, 0x06000000, 0x00000000,
    0x00000000, 0x00620014, 0x000D000A, 0x002D000A, 0x00860002, 0x00030001, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x0B000002, 0x00000000, 0x00000000, 0x0C000002, 0x00000000, 0x00000000, 0x0D000002,
    0x00000000, 0x00000000, 0x05000004, 0x00000000, 0x00000000, 0x01000003, 0x00000000, 0x00000000,
    0x03000004, 0x00000000, 0x00000000, 0x02000000, 0x00000000, 0x00000000, 0x04000004, 0x00000000,
    0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x000D000A, 0x002D000A, 0x00320001, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00360063, 0x0038003C, 0x003C0032, 0x0059000A,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x08000011, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x05000018, 0x00000000, 0x00000000,
    0x0100001B, 0x00000000, 0x00000000, 0x0300001C, 0x00000000, 0x00000000, 0x02000018, 0x00000000,
    0x00000000, 0x0400001B, 0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x00620014,
    0x000D000A, 0x002D000A, 0x00860005, 0x01870002, 0x00030001, 0x00070002, 0x02460001, 0x00010002,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x07000004,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x05000008, 0x00000000, 0x00000000, 0x01000014, 0x00000000, 0x00000000, 0x03000015, 0x00000000,
    0x00000000, 0x02000007, 0x00000000, 0x00000000, 0x04000015, 0x00000000, 0x00000000, 0x06000000,
    0x00000000, 0x00000000, 0x00620014, 0x000D000A, 0x002D000A, 0x00040001, 0x00320001, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x09000004, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x0500000A, 0x00000000, 0x00000000, 0x01000004, 0x00000000,
    0x00000000, 0x03000018, 0x00000000, 0x00000000, 0x0200007B, 0x00000000, 0x00000000, 0x04000007,
    0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x00620014, 0x000D000A, 0x002D000A,
    0x000F0001, 0x00320001, 0x02460001, 0x00010001, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0B000001, 0x00000000, 0x00000000,
    0x0C000005, 0x00000000, 0x00000000, 0x0D000005, 0x00000000, 0x00000000, 0x05000015, 0x00000000,
    0x00000000, 0x01000018, 0x00000000, 0x00000000, 0x03000006, 0x00000000, 0x00000000, 0x02000000,
    0x00000000, 0x00000000, 0x0400000A, 0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000,
    0x000D000A, 0x002D000A, 0x00320001, 0x00020002, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00360063, 0x00370063, 0x00410005, 0x003B0032, 0x00550003, 0x004D000C, 0x00000000, 0x00000000,
    0x0F000004, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x0500000C, 0x00000000, 0x00000000, 0x0100000E, 0x00000000, 0x00000000, 0x0300000F,
    0x00000000, 0x00000000, 0x0200000B, 0x00000000, 0x00000000, 0x0400000F, 0x00000000, 0x00000000,
    0x06000000, 0x00000000, 0x00000000, 0x00620014, 0x000E000A, 0x001A000A, 0x000B0005, 0x00030001,
    0x00320001, 0x00020002, 0x00010002, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x0E00000A, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x05000008, 0x00000000, 0x00000000, 0x01000008,
    0x00000000, 0x00000000, 0x03000015, 0x00000000, 0x00000000, 0x02000011, 0x00000000, 0x00000000,
    0x04000029, 0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x00620014, 0x000E000A,
    0x002D000A, 0x01770005, 0x00320001, 0x02460002, 0x00010002, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x07000022, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x05000016,
    0x00000000, 0x00000000, 0x01000002, 0x00000000, 0x00000000, 0x03000022, 0x00000000, 0x00000000,
    0x02000002, 0x00000000, 0x00000000, 0x04000021, 0x00000000, 0x00000000, 0x06000000, 0x00000000,
    0x00000000, 0x00620014, 0x000E000A, 0x002D000A, 0x01770005, 0x01680002, 0x000A0005, 0x00320001,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x0B00000B, 0x00000000, 0x00000000, 0x0C000005, 0x00000000, 0x00000000, 0x0D00000C,
    0x00000000, 0x00000000, 0x05000000, 0x00000000, 0x00000000, 0x01000032, 0x00000000, 0x00000000,
    0x0300000E, 0x00000000, 0x00000000, 0x02000000, 0x00000000, 0x00000000, 0x0400000E, 0x00000000,
    0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x000E000A, 0x002D000A, 0x01770005, 0x01680002,
    0x00040001, 0x00020002, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00360063, 0x0038003C, 0x005C000A, 0x00410005,
    0x004F000C, 0x0044001E, 0x0045001E, 0x00000000, 0x0800000D, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0500000E, 0x00000000, 0x00000000,
    0x01000010, 0x00000000, 0x00000000, 0x03000015, 0x00000000, 0x00000000, 0x0200007B, 0x00000000,
    0x00000000, 0x04000025, 0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x00620014,
    0x000D000A, 0x002D000A, 0x0006000A, 0x01680002, 0x00020003, 0x0001000A, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0700000D,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x05000083, 0x00000000, 0x00000000, 0x01000014, 0x00000000, 0x00000000, 0x0300001A, 0x00000000,
    0x00000000, 0x02000016, 0x00000000, 0x00000000, 0x04000005, 0x00000000, 0x00000000, 0x06000000,
    0x00000000, 0x00000000, 0x00620014, 0x000D000A, 0x002D000A, 0x0006000A, 0x00140002, 0x00040001,
    0x00320001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x09000035, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x05000014, 0x00000000, 0x00000000, 0x01000017, 0x00000000,
    0x00000000, 0x03000018, 0x00000000, 0x00000000, 0x02000007, 0x00000000, 0x00000000, 0x04000017,
    0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x00620014, 0x000D000A, 0x002D000A,
    0x0006000A, 0x000B0005, 0x00320001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0B000004, 0x00000000, 0x00000000,
    0x0C000006, 0x00000000, 0x00000000, 0x0D000001, 0x00000000, 0x00000000, 0x05000009, 0x00000000,
    0x00000000, 0x01000009, 0x00000000, 0x00000000, 0x0300000A, 0x00000000, 0x00000000, 0x02000025,
    0x00000000, 0x00000000, 0x04000002, 0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000,
    0x000D000A, 0x002D000A, 0x0006000A, 0x01680002, 0x00040001, 0x00340002, 0x00020002, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00360063, 0x0038003C, 0x00390032, 0x00410005, 0x004B000C, 0x004D000C, 0x00000000, 0x00000000,
    0x0F00002E, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x05000084, 0x00000000, 0x00000000, 0x01000006, 0x00000000, 0x00000000, 0x0300002C,
    0x00000000, 0x00000000, 0x02000028, 0x00000000, 0x00000000, 0x0400002B, 0x00000000, 0x00000000,
    0x06000000, 0x00000000, 0x00000000, 0x00620014, 0x000E000A, 0x002D000A, 0x01680002, 0x00110002,
    0x015B0001, 0x00320002, 0x02460001, 0x00010002, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x0E000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x05000086, 0x00000000, 0x00000000, 0x01000021,
    0x00000000, 0x00000000, 0x03000026, 0x00000000, 0x00000000, 0x0200001E, 0x00000000, 0x00000000,
    0x04000011, 0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x00620014, 0x000E000A,
    0x002D000A, 0x01680002, 0x00110002, 0x015B0001, 0x00310001, 0x00320001, 0x00020002, 0x00010002,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0A00002C, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x05000020,
    0x00000000, 0x00000000, 0x01000023, 0x00000000, 0x00000000, 0x0300000D, 0x00000000, 0x00000000,
    0x0200002E, 0x00000000, 0x00000000, 0x0400000D, 0x00000000, 0x00000000, 0x06000000, 0x00000000,
    0x00000000, 0x00620014, 0x000E000A, 0x002D000A, 0x00110002, 0x01680002, 0x015B0001, 0x01870002,
    0x00320001, 0x00020001, 0x00010002, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x0B000003, 0x00000000, 0x00000000, 0x0C000006, 0x00000000, 0x00000000, 0x0D000003,
    0x00000000, 0x00000000, 0x05000007, 0x00000000, 0x00000000, 0x01000026, 0x00000000, 0x00000000,
    0x03000008, 0x00000000, 0x00000000, 0x02000023, 0x00000000, 0x00000000, 0x0400000A, 0x00000000,
    0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x000E000A, 0x002D000A, 0x00110002, 0x01680002,
    0x015B0001, 0x00020001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00360063, 0x0038003C, 0x00410005, 0x005C0009,
    0x004D000C, 0x004F000C, 0x0059000A, 0x00000000, 0x0F000007, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x05000084, 0x00000000, 0x00000000,
    0x01000027, 0x00000000, 0x00000000, 0x03000028, 0x00000000, 0x00000000, 0x0200007A, 0x00000000,
    0x00000000, 0x04000027, 0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x00620014,
    0x000E000A, 0x002D000A, 0x002E000A, 0x018A0002, 0x01680002, 0x00090005, 0x00320002, 0x00020003,
    0x00010002, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0E000013,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x05000028, 0x00000000, 0x00000000, 0x0100002B, 0x00000000, 0x00000000, 0x03000003, 0x00000000,
    0x00000000, 0x02000028, 0x00000000, 0x00000000, 0x04000003, 0x00000000, 0x00000000, 0x06000000,
    0x00000000, 0x00000000, 0x00620014, 0x000E000A, 0x002D000A, 0x002E000A, 0x01680002, 0x000A0005,
    0x00040001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x0A000049, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x05000088, 0x00000000, 0x00000000, 0x01000017, 0x00000000,
    0x00000000, 0x0300002A, 0x00000000, 0x00000000, 0x02000026, 0x00000000, 0x00000000, 0x04000029,
    0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x00620014, 0x000E000A, 0x002D000A,
    0x002E000A, 0x01680002, 0x00860003, 0x00040001, 0x00320001, 0x02460002, 0x00010002, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0B00000B, 0x00000000, 0x00000000,
    0x0C00000D, 0x00000000, 0x00000000, 0x0D00000C, 0x00000000, 0x00000000, 0x05000085, 0x00000000,
    0x00000000, 0x01000013, 0x00000000, 0x00000000, 0x03000025, 0x00000000, 0x00000000, 0x02000010,
    0x00000000, 0x00000000, 0x04000014, 0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000,
    0x000E000A, 0x002D000A, 0x002E000A, 0x01680002, 0x02460002, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00360063, 0x00370063, 0x003E0009, 0x0049000C, 0x004B000C, 0x004D000C, 0x0044003C, 0x00000000,
    0x08000006, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x0500001E, 0x00000000, 0x00000000, 0x0100000C, 0x00000000, 0x00000000, 0x0300000D,
    0x00000000, 0x00000000, 0x02000020, 0x00000000, 0x00000000, 0x0400000D, 0x00000000, 0x00000000,
    0x06000000, 0x00000000, 0x00000000, 0x00620014, 0x000E000A, 0x000D000A, 0x002D000A, 0x01870002,
    0x01680002, 0x00040001, 0x00320002, 0x00020003, 0x00010002, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x0E00000A, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x05000081, 0x00000000, 0x00000000, 0x01000031,
    0x00000000, 0x00000000, 0x0300002A, 0x00000000, 0x00000000, 0x02000078, 0x00000000, 0x00000000,
    0x0400002F, 0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x00620014, 0x000E000A,
    0x000D000A, 0x002D000A, 0x01680002, 0x000B0005, 0x00030001, 0x00320001, 0x02460002, 0x00010002,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x09000030, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0500002A,
    0x00000000, 0x00000000, 0x0100002D, 0x00000000, 0x00000000, 0x03000005, 0x00000000, 0x00000000,
    0x0200007C, 0x00000000, 0x00000000, 0x0400002D, 0x00000000, 0x00000000, 0x06000000, 0x00000000,
    0x00000000, 0x00620014, 0x000E000A, 0x000D000A, 0x002D000A, 0x000F0001, 0x00320001, 0x02460001,
    0x00010001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x0B000005, 0x00000000, 0x00000000, 0x0C000005, 0x00000000, 0x00000000, 0x0D000006,
    0x00000000, 0x00000000, 0x05000082, 0x00000000, 0x00000000, 0x01000022, 0x00000000, 0x00000000,
    0x03000023, 0x00000000, 0x00000000, 0x0200001F, 0x00000000, 0x00000000, 0x04000022, 0x00000000,
    0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x000E000A, 0x000D000A, 0x002D000A, 0x01680002,
    0x00020002, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00360063, 0x0038003C, 0x00390032, 0x003F0009,
    0x0045001E, 0x00000000, 0x00000000, 0x00000000, 0x0700003A, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x05000004, 0x00000000, 0x00000000,
    0x01000014, 0x00000000, 0x00000000, 0x03000030, 0x00000000, 0x00000000, 0x02000011, 0x00000000,
    0x00000000, 0x0400002F, 0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x00620014,
    0x000E000A, 0x002D000A, 0x00110002, 0x01680002, 0x015B0001, 0x000B0005, 0x00030001, 0x00320002,
    0x02460002, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0F000017,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x05000022, 0x00000000, 0x00000000, 0x01000025, 0x00000000, 0x00000000, 0x03000026, 0x00000000,
    0x00000000, 0x02000022, 0x00000000, 0x00000000, 0x0400000F, 0x00000000, 0x00000000, 0x06000000,
    0x00000000, 0x00000000, 0x00620014, 0x000E000A, 0x002D000A, 0x00110002, 0x01680002, 0x015B0001,
    0x00040001, 0x00320002, 0x00010002, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x09000033, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x05000084, 0x00000000, 0x00000000, 0x01000021, 0x00000000,
    0x00000000, 0x0300002E, 0x00000000, 0x00000000, 0x0200001E, 0x00000000, 0x00000000, 0x04000011,
    0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x00620014, 0x000E000A, 0x002D000A,
    0x000F0002, 0x00110002, 0x01870003, 0x01680002, 0x015B0001, 0x000A0005, 0x00030001, 0x00040001,
    0x00320002, 0x00020003, 0x00010002, 0x00330001, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0B00000D, 0x00000000, 0x00000000,
    0x0C00000B, 0x00000000, 0x00000000, 0x0D000006, 0x00000000, 0x00000000, 0x05000082, 0x00000000,
    0x00000000, 0x0100002A, 0x00000000, 0x00000000, 0x0300002B, 0x00000000, 0x00000000, 0x02000027,
    0x00000000, 0x00000000, 0x0400002A, 0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000,
    0x000E000A, 0x002D000A, 0x00110002, 0x01870002, 0x015B0001, 0x01680002, 0x00030001, 0x00320001,
    0x02460002, 0x00330001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00360063, 0x00390032, 0x00420005, 0x00430005, 0x0045003C, 0x0046003C, 0x00000000, 0x00000000,
    0x0800000F, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x05000026, 0x00000000, 0x00000000, 0x01000029, 0x00000000, 0x00000000, 0x03000015,
    0x00000000, 0x00000000, 0x0200007A, 0x00000000, 0x00000000, 0x04000029, 0x00000000, 0x00000000,
    0x06000000, 0x00000000, 0x00000000, 0x00620014, 0x000E000A, 0x000D000A, 0x002D000A, 0x002E000A,
    0x018A0002, 0x01680003, 0x00090005, 0x00040001, 0x00310001, 0x02460002, 0x00010002, 0x00330001,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x0A000033, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x05000079, 0x00000000, 0x00000000, 0x01000027,
    0x00000000, 0x00000000, 0x03000024, 0x00000000, 0x00000000, 0x02000024, 0x00000000, 0x00000000,
    0x04000009, 0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x00620014, 0x000E000A,
    0x000D000A, 0x002D000A, 0x002E000A, 0x01680002, 0x000A0005, 0x00040001, 0x00320002, 0x00020003,
    0x00010002, 0x00330001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0900002F, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x05000086,
    0x00000000, 0x00000000, 0x0100002B, 0x00000000, 0x00000000, 0x03000026, 0x00000000, 0x00000000,
    0x02000028, 0x00000000, 0x00000000, 0x0400002B, 0x00000000, 0x00000000, 0x06000000, 0x00000000,
    0x00000000, 0x00620014, 0x000E000A, 0x000D000A, 0x002D000A, 0x002E000A, 0x01680002, 0x000F0002,
    0x00040001, 0x00320003, 0x02460001, 0x00330002, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x0B000009, 0x00000000, 0x00000000, 0x0C000006, 0x00000000, 0x00000000, 0x0D00000E,
    0x00000000, 0x00000000, 0x05000021, 0x00000000, 0x00000000, 0x01000024, 0x00000000, 0x00000000,
    0x03000025, 0x00000000, 0x00000000, 0x02000021, 0x00000000, 0x00000000, 0x04000024, 0x00000000,
    0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x000E000A, 0x000D000A, 0x002D000A, 0x002E000A,
    0x01680003, 0x00040001, 0x00320003, 0x02460001, 0x00020002, 0x00330002, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00360063, 0x0038003C, 0x00410005, 0x004C0008,
    0x004D000C, 0x004F000C, 0x0044003C, 0x00000000, 0x0F000013, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x05000086, 0x00000000, 0x00000000,
    0x01000029, 0x00000000, 0x00000000, 0x0300002A, 0x00000000, 0x00000000, 0x02000026, 0x00000000,
    0x00000000, 0x04000029, 0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x00620014,
    0x000E000A, 0x000D000A, 0x002D000A, 0x01770005, 0x00110002, 0x01680003, 0x015B0001, 0x00030001,
    0x00040001, 0x00320002, 0x02460002, 0x00010002, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x07000030,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x0500002C, 0x00000000, 0x00000000, 0x0100002F, 0x00000000, 0x00000000, 0x0300002E, 0x00000000,
    0x00000000, 0x0200002C, 0x00000000, 0x00000000, 0x0400002D, 0x00000000, 0x00000000, 0x06000000,
    0x00000000, 0x00000000, 0x00620014, 0x000E000A, 0x000D000A, 0x002D000A, 0x01770005, 0x00110002,
    0x01680003, 0x015B0001, 0x000B0005, 0x00040001, 0x00320002, 0x02460002, 0x00010002, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x0A000026, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x0500002E, 0x00000000, 0x00000000, 0x01000031, 0x00000000,
    0x00000000, 0x03000030, 0x00000000, 0x00000000, 0x02000026, 0x00000000, 0x00000000, 0x0400002F,
    0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000, 0x00620014, 0x000E000A, 0x000D000A,
    0x002D000A, 0x01770005, 0x00110002, 0x01680003, 0x015B0001, 0x00040001, 0x00310001, 0x00320001,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x0B00000D, 0x00000000, 0x00000000,
    0x0C000007, 0x00000000, 0x00000000, 0x0D000008, 0x00000000, 0x00000000, 0x0500008A, 0x00000000,
    0x00000000, 0x0100002C, 0x00000000, 0x00000000, 0x0300002D, 0x00000000, 0x00000000, 0x02000029,
    0x00000000, 0x00000000, 0x0400002C, 0x00000000, 0x00000000, 0x06000000, 0x00000000, 0x00000000,
    0x000E000A, 0x000D000A, 0x002D000A, 0x01770005, 0x00110002, 0x01680003, 0x015B0001, 0x00030001,
    0x02460002, 0x00320002, 0x0044003C, 0x0046003C, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00360063, 0x00390032, 0x003B003C, 0x003C003C, 0x00420005, 0x00430005, 0x005D000A, 0x004D000C,
};

/* The arena texture pack's resource record: the archive's size and its name.  `.sdata` (8 B). */
ArenaResourceInfo arena_resource_info = {0x54E800, "04/arena.brres"};

/* The 31 texture names `arena_resource_load` looks up in the pack (slot 31 stays NULL).  Slots 17..24
 * and 28..30 are the short ones: MWCC pools a literal of eight bytes or fewer in `.sdata`, the rest in
 * `.data`. */
const char* arena_texture_names[32] = {
    "a_hou_back1", "a_hou_back", "a_hunter00", "a_menu00", "a_menu01", "a_menu02", "a_reward02",
    "a_v_c8_00", "a_v_comp00", "a_v_iro00", "a_v_yoko00", "a_waku00", "a_waku01", "a_waku02",
    "arena_bg_a", "arena_bg_b", "vt_arena", "icon", "menu00", "menu01", "menu02", "waku00", "waku01",
    "waku02", "waku03", "v_moji00", "v_yoko00", "v_comp00", "icon_m", "a_arena", "icon01", NULL,
};

/* The arena's loaded LSP data block. */
extern "C" u8* arena_lsp_data_get(void) {
    return arena_lsp_data_adrs;
}

/* Loads the arena's `.brres` texture pack into a resource-memory slot and binds its textures (with their
 * palettes) to draw-shape texture slots; on failure it raises the assert and clears slots 7..12. */
#pragma pool_data off
extern "C" void arena_resource_load(void) {
    const char** name;
    ArenaResourceInfo* info = &arena_resource_info;
    char path[128];
    s32 handle;
    void* mem;
    ResEntry* entry;
    u16 i;

    cnvt_eur_fname(path, (char*)info->name_0x04);
    handle = pull_res_mem((char*)info->name_0x04, info->size_0x00, 1);
    if (handle >= 0) {
        mem = getResMemAdrs(handle);
        set_arena_idx(1);
        if (mem != NULL) {
            if (load_file(path, (u32)mem, info->size_0x00) != 0) {
                nw4r::g3d::ResFile file;
                u32 tex;
                u32 pltt;

                res_tex_ctor(&tex, 0);
                res_pltt_ctor(&pltt, 0);
                nwAddResource((char*)info->name_0x04, mem);
                entry = ckResourceName((char*)info->name_0x04);
                if (entry != NULL) {
                    res_file_assign(&file, nw4r::g3d::ResFile(entry->data));
                    for (i = 0, name = arena_texture_names; i < 31; i++) {
                        res_tex_assign(&tex, file.GetResTex(*name));
                        if (reinterpret_cast<nw4r::g3d::ResTex*>(&tex)->IsCIFmt()) {
                            res_pltt_assign(&pltt, file.GetResPltt(*name));
                        }
                        draw_shape_tex_slot_set(&tex, &pltt, i, 1);
                        name++;
                    }
                    return;
                }
            }
            push_res_mem(handle);
        }
    }
    nw4r::db::Panic("arenatask.cpp", 260, "NW4R:Failed assertion 0");
    draw_shape_tex_slots_clear(7, 12);
}
#pragma pool_data reset

/* Fills the arena quest-info rows (one per arena quest id 0x2328 + i) from the quest records the game
 * loaded, and picks each row's clear-time limit from the column the Vs mode selects. */
extern "C" void arena_quest_info_build(u8 mode) {
    u8 column = (mode - 1) == 0;
    s32 index;

    for (index = 0; index < 10; index++) {
        QuestRecord* rec = quest_record_find((u16)(index + 0x2328));

        if (rec != NULL) {
            que_info->row_0x00[index].kind_0x00 = rec->category_0x08A - 1;
            que_info->row_0x00[index].rank_0x01 = rec->field_0x08B;
            que_info->row_0x00[index].flag_0x02 = rec->slot_bytes_0x314[0].value;
            que_info->row_0x00[index].record_0x04 = (const u8*)rec;
            que_info->row_0x00[index].sub_0x08 = (const u8*)rec->field_0x02E;
            que_info->row_0x00[index].time_0x10 = rec->field_0x13A;
            que_info->row_0x00[index].clear_limit_0x14[0] = multi_arena_clr_time[index * 2 + column];
        }
    }
}

/* Packs the colour each of the player's six equip pieces allows into the piece's RGB565 word (+0x04). */
#pragma dont_inline on
extern "C" void arena_equip_color_set(_PLW* plw) {
    _EQUIP* piece;
    s32 i;

    for (i = 0, piece = plw->equipA; i < 6; piece++, i++) {
        if ((u8)equip_kind_table_class(piece->kind) == 0 && EnableChangeColor(piece) == 1) {
            GXColor rgb;
            GXColorWord rgba;

            rgba.word = equip_color_rgba_get(equip_color_index_get(piece));
            rgb = rgba.color;
            piece->deco_level = (((rgb.r & 0xF8) << 8) | ((rgb.g & 0xFC) * 8)) | ((rgb.b & 0xF8) >> 3);
        }
    }
}
#pragma dont_inline reset

/* Copies the id byte and the u16 that follows it out of one source record into a head. */
extern "C" void arena_eqdata_head_set(ArenaEqDataHead* dst, const u16* src) {
    dst->id_0x00 = (u8)src[0];
    dst->value_0x02 = src[1];
}

/* Records the equip index a remote player picked and marks it dirty; the local player's own choice never
 * comes through here. */
extern "C" void arena_other_player_eq_set(u8 player, u8 equip) {
    ArenaWork* work = &arena_work;
    if (player != (s8)my_player_no()) {
        work->slot_0x14[1].ready_0x0B = 1;
        work->slot_0x14[1].player_0x00 = equip;
    }
}

/* Converts one player's acdata equip record (0xA0 bytes each, in the quest record's acdata block) into
 * the arena's own `_arena_eq_data` view: eight head records, the slot count and the two trailing blobs. */
void dl_acdata_to_ar_eqdata(_arena_eq_data* data, u8 index) {
    QuestRecord* rec = quest_record_get();
    const u16* src = (const u16*)((const u8*)rec + rec->acdata_ofs_0x4B4);

    src += (index * 0xA0) / 2;

    memset(data, 0, sizeof(_arena_eq_data));
    arena_eqdata_head_set(&data->head_0x00[0], src);
    arena_eqdata_head_set(&data->head_0x00[1], src + 2);
    arena_eqdata_head_set(&data->head_0x00[2], src + 4);
    arena_eqdata_head_set(&data->head_0x00[3], src + 6);
    arena_eqdata_head_set(&data->head_0x00[4], src + 8);
    arena_eqdata_head_set(&data->head_0x00[5], src + 10);
    arena_eqdata_head_set(&data->head_0x00[6], src + 12);
    arena_eqdata_head_set(&data->head_0x00[7], src + 14);
    data->count_0x60 = 6;
    memcpy(data->body_0x6C, src + 16, 0x60);
    memcpy(data->tail_0xCC, src + 64, 0x20);
}

/* Builds the arena user-data record from the local player's user block (or the vs user block) and the
 * stage's equip record, then applies it to the player's move work. */
extern "C" void arena_eqdata_from_userdata(_PLW* plw) {
    ArenaWork* work = &arena_work;
    _arena_eq_data eq;
    u8* buf = arena_user_data_buf;
    u8* src;
    s32 i;

    if (work->mode_0x04 == 2) {
        src = (u8*)get_userdata();
        buf[0] = src[0];
        buf[1] = src[1];
        buf[2] = src[159];
        buf[3] = src[2];
        *(u32*)&buf[4] = *(u32*)&src[20];
        buf[8] = src[158];
        buf[9] = src[14752];
        buf[10] = src[14753];
        buf[11] = src[14778];
        *(u32*)&buf[16] = *(u32*)&src[14780];
        buf[12] = src[15846];
        buf[13] = src[15847];

        dl_acdata_to_ar_eqdata(&eq, (u8)(plw->chunk_ofs % 4));
        memcpy(buf + 20, &eq, 236);
        arena_userdata_apply(buf, (u8*)plw);
        arena_equip_color_set(plw);

        /* A byte-wise copy of the seventeen profile bytes the user block carries; it names no field
         * of either record (`_PLW` has no labelled run there), so the offsets are written raw. */
        for (i = 0; i < 17; i++) {
            plw->user_profile_0x5CA[i] = src[3 + i];
        }
    } else {
        if (plw->chunk_ofs <= 3) {
            src = (u8*)get_vsUser_work(0);
        } else {
            src = (u8*)get_vsUser_work(1);
        }

        if (src == NULL) {
            return;
        }

        buf[0] = src[0];
        buf[1] = src[1];
        buf[2] = src[33];
        buf[3] = src[2];
        *(u32*)&buf[4] = *(u32*)&src[20];
        buf[8] = src[32];
        buf[9] = src[34];
        buf[10] = src[35];
        buf[11] = src[36];
        *(u32*)&buf[16] = *(u32*)&src[40];
        buf[12] = src[37];
        buf[13] = src[38];

        buf = arena_user_data_buf;
        memcpy(buf + 20, &work->eq_data_0x10->eq_0x000[plw->chunk_ofs % 4], 236);
        arena_userdata_apply(buf, (u8*)plw);
        arena_equip_color_set(plw);

        for (i = 0; i < 17; i++) {
            plw->user_profile_0x5CA[i] = src[3 + i];
        }
    }
}

/* Builds the same record from the local player's own move work: its profile bytes are mirrored into the
 * buffer and its item slots cleared before the record is applied back. */
extern "C" void arena_eqdata_from_vsuser(_PLW* plw) {
    u8* buf = arena_user_data_buf + ((u32)plw->chunk_ofs << 8);
    s32 i;

    buf[0] = plw->se_name_set;          /* _PLW +0x14  */
    buf[1] = plw->field_0x25C[5];       /* _PLW +0x261 */
    buf[2] = plw->se_name_idx;          /* _PLW +0x1D  */
    buf[3] = plw->field_0x25C[4];       /* _PLW +0x260 */
    *(u32*)&buf[4] = ((u32)plw->field_0x258[0] << 24) | ((u32)plw->field_0x258[1] << 16) |
                     ((u32)plw->field_0x258[2] << 8) | plw->field_0x258[3];   /* _PLW +0x258..0x25B */
    buf[8] = plw->user_profile_0x1C;    /* _PLW +0x1C  */
    buf[9] = plw->user_profile_0xB1C[0];   /* _PLW +0xB1C */
    buf[10] = plw->user_profile_0xB1C[1];  /* _PLW +0xB1D */
    buf[11] = plw->field_0x25C[6];      /* _PLW +0x262 */
    *(u32*)&buf[16] = ((u32)plw->field_0x25C[0] << 24) | ((u32)plw->field_0x25C[1] << 16) |
                      ((u32)plw->field_0x25C[2] << 8) | plw->field_0x25C[3];  /* _PLW +0x25C..0x25F */
    buf[12] = plw->user_profile_0xB1C[2];  /* _PLW +0xB1E */
    buf[13] = plw->user_profile_0xB1C[3];  /* _PLW +0xB1F */

    /* The item slots the record's consumer resets: the 24 live entries of `slot_id` (the target
     * stops before entries 24/25, which only the union's item-scan view reaches) and all eight of
     * `spare_slot_id`.  MWCC unrolls both loops into one `sth` per u16. */
    for (i = 0; i < 24; i++) {
        plw->slot_id[i].item_id = 0;
        plw->slot_id[i].value = 0;
    }
    for (i = 0; i < 8; i++) {
        plw->spare_slot_id[i].item_id = 0;
        plw->spare_slot_id[i].value = 0;
    }

    arena_userdata_apply(buf, (u8*)plw);
    arena_equip_color_set(plw);
}

/* Stores the sub-mode the task compares against 3 before it hands over to `GameModeExec`. */
extern "C" void arena_sub_mode_set(u8 mode) {
    arena_work.sub_mode_0x4E = mode;
}

/* Copies the fourteen record bytes the arena user-data buffer keeps from a player's Vs user block. */
static inline void arena_user_data_fill(u8* buf, const u8* src) {
    buf[0] = src[0];
    buf[1] = src[1];
    buf[2] = src[33];
    buf[3] = src[2];
    *(u32*)&buf[4] = *(u32*)&src[20];
    buf[8] = src[32];
    buf[9] = src[34];
    buf[10] = src[35];
    buf[12] = src[37];
    buf[13] = src[38];
}

/* Enters the arena's Vs mode: publishes the stage as the quest id, copies both players' equip records out
 * of the stage config and their user blocks into the user-data buffer, and starts the Vs game mode. */
static inline void arena_vs_mode_enter(ArenaWork* work) {
    u8* buf;
    s32 i;

    arena_sub_mode_set(0);
    lb_param_w.field_0x00 = work->stage_0x0C + 0x2328;
    buf = arena_user_data_buf;
    memcpy(buf + 0x14, &((const ArenaStageRecord*)arena_stage_config)[work->stage_0x0C].eq_0x000[work->slot_0x14[0].player_0x00], 0xEC);
    memcpy(buf + 0x114, &((const ArenaStageRecord*)arena_stage_config)[work->stage_0x0C].eq_0x000[work->slot_0x14[1].player_0x00], 0xEC);
    for (i = 0; i < 2; buf += 0x100, i++) {
        const u8* src = (const u8*)get_vsUser_work(i);

        if (src != NULL) {
            arena_user_data_fill(buf, src);
        }
    }
    PlayMode_set(2);
    VsGameModeExec();
}

/* The arena task body: step 0 loads the arena and sets its mode up, step 1 runs the match and reacts to
 * its result (a Vs start, a leave to the lobby, a network drop), steps 2-5 unwind to the title. */
extern "C" void arena_task(TaskSlot* task) {
    ArenaWork* work = &arena_work;
    const u32 step = task->step_0x08;
    s32 result;

    if ((s32)step == 0 || (s32)step == 1) {
        do {
            if ((s32)step == 0) {
                do {
                    if (file_loading_ck(NULL, NULL) == 1) {
                        return;
                    }
                    if (system_w.net_session_0x90f == 0) {
                        system_w.vs_mode_0x8b0 = 1;
                        if (system_w.online_0x8ae == 1 && work->sub_mode_0x4E == 3) {
                            arena_cfg_apply(0);
                            break;
                        }
                    } else {
                        s8 server = (s8)NetCtrlWk::getSelectedServer();
                        s8 count;

                        if (server < 0) {
                            my_player_no_set(0);
                        } else {
                            my_player_no_set(server);
                        }
                        count = countOccupiedServerSlots();
                        if (count <= 0) {
                            player_count_set(1);
                        } else {
                            player_count_set(count);
                        }
                        net_session_close_start();
                    }
                    arena_result_next(work);
                    arena_resource_load();
                    if (system_w.online_0x8ae == 1) {
                        title_bgm_load();
                    }
                    task->step_0x08++;
                    task->flag_0x14 = 0;
                    fade_set(0, 6);
                    if (work->mode_0x04 != 2) {
                        arena_quest_info_build(work->mode_0x04);
                    }
                    GameMode_set(3);
                    create_move_work(5);
                    if (work->mode_0x04 == 1) {
                        set_move_work_max(2, 8);
                        set_max_player(8);
                    } else {
                        set_move_work_max(2, 4);
                        set_max_player(4);
                    }
                    set_com_motion_type(3);
                    title_se_load();
                    return;
                } while (0);
            } else {
                nwMoveStart();
                prim_init_all();
                ai_npc_reaction_forward();
                result = arena_game_task(work);
                if (arena_draw_func[0] != 0) {
                    subTransSetPrio(3, arena_draw_func[0], 0, 0);
                }
                if (arena_draw_func[1] != 0) {
                    subTransSetPrio(6, arena_draw_func[1], 0, 0);
                }
                nwMoveEnd();
                if (result != 1) {
                    break;
                }
                system_w.field_0x7ce = 0;
                system_w.field_0x866 = 0;
                all_reset();
                setSoftresetFlag(1);
                clear_FqResult_work();
                clear_qResult_work();
                if (work->mode_0x04 == 2) {
                    s32 other = (s8)my_player_no() != 0;
                    _arena_eq_data eq;

                    dl_acdata_to_ar_eqdata(&eq, work->slot_0x14[other != 0].player_0x00);
                    memcpy(arena_user_data_buf + 0x14, &eq, 0xEC);
                    dl_acdata_to_ar_eqdata(&eq, work->slot_0x14[(other == 0) & 0xFF].player_0x00);
                    memcpy(arena_user_data_buf + 0x114, &eq, 0xEC);
                    PlayMode_set(6);
                    GameMode_set(1);
                    GameModeExec();
                    return;
                }
            }
            arena_vs_mode_enter(work);
            return;
        } while (0);
        if (result == -1) {
            task->step_0x08 = 3;
            bgm_stop_all();
        } else if (result == 2) {
            task->step_0x08 = 2;
        }
        return;
    } else if ((s32)step == 2) {
        prim_init_all();
        system_w.field_0x7ce = 1;
        system_w.online_0x8ae = 0;
        game_reset_to_title();
    } else if ((s32)step == 3) {
        if (net_session_close_state_get() != 0) {
            loading_disp_set(0, 0);
            task->step_0x08++;
            task->wait_0x0C = 60;
        }
    } else if ((s32)step == 4) {
        if (system_w.net_result_wait_0x8c1 != 1 || NetCtrlWk::getLobbyReadyByte() == 2) {
            if (arena_draw_func[3] != 0) {
                if (get_network_sub_error_msg() == 0) {
                    task->wait_0x0C = 0;
                    task->step_0x08++;
                    return;
                }
                subTransSetPrio(9, arena_draw_func[3], 0, 0);
            }
            if (task->wait_0x0C > 0) {
                task->wait_0x0C--;
                return;
            }
            if ((Psw[0].button_0x2C0.pressed_0x04 & 0x10) != 0) {
                sysSE_req(0);
                task->wait_0x0C = 20;
                task->step_0x08++;
            }
        }
    } else if ((s32)step == 5) {
        prim_init_all();
        if (arena_draw_func[3] != 0 && get_network_sub_error_msg() != 0) {
            subTransSetPrio(9, arena_draw_func[3], 0, 0);
        }
        if (task->wait_0x0C > 0) {
            task->wait_0x0C--;
            return;
        }
        NetCtrlWk::clearSubError();
        system_w.field_0x7d5 = 1;
        system_w.leave_flag_0x7d6 = 1;
        system_w.leave_state_0x7d8 = 0;
        system_w.net_session_0x90f = 0;
        system_w.field_0x866 = 0;
        system_w.field_0x7ce = 0;
        sound_frame_entry();
        bgm_stop_all();
        all_reset();
        setSoftresetFlag(1);
        clear_FqResult_work();
        clear_qResult_work();
        GameMode_set(2);
        PlayMode_set(4);
        GameModeExec();
    }
}

/* Places every player's move work at its arena spawn offset, gives it the motion its equip slot's
 * kind selects, and marks the slot whose own player byte agrees with the index. */
extern "C" void arena_player_init(ArenaWork* params) {
    _PLW* plw = (_PLW*)get_move_work_adrs(2);
    s32 i;
    u16 count = get_move_work_max(2);

    for (i = 0; i < count; i++, plw++) {
        ArenaEqSlot* slot;
        u16 motion;
        s32 kind;

        if (i < 4) {
            slot = &params->slot_0x14[0];
            if (params->mode_0x04 == 1) {
                kind = 1;
                motion = 2185;
            } else {
                kind = 0;
                motion = 0;
            }
        } else {
            slot = &params->slot_0x14[1];
            kind = 2;
            motion = 0xF778;
        }

        plw->motion_pos_0x3C = arena_player_offset_table[kind * 3];
        plw->motion_pos_0x40 = arena_player_offset_table[kind * 3 + 1];
        plw->motion_pos_0x44 = arena_player_offset_table[kind * 3 + 2];
        plw->field_0x058 = (params->round_0x03 << 8) + motion;

        if ((u32)Get_motion_no(plw) < 700) {
            if (plw->se_name_set != 0) {
                Pl_chr_setX(plw, 700, 0, 0);
            } else {
                Pl_chr_setX(plw, 720, 0, 0);
            }
        }

        if (slot->player_0x00 == (i & 3)) {
            plw->field_0x001 = 1;
        } else {
            plw->field_0x001 = 0;
        }
    }

    params->round_0x03++;
}

/* Points the scene's first camera at the arena: position from `arena_camera_vec[0]`, target from
 * `[1]`, a perspective of the arena's own fov and clip range. */
extern "C" void arena_camera_init(ArenaWork* work) {
    nw4r::g3d::Camera camera;
    s32 handle;

    handle = ((nw4r::g3d::ScnRoot*)pRoot)->GetCamera(0);
    word_copy_return_dst(&camera, &handle);
    nw4r::g3d::Camera::PostureInfo posture;
    posture.mType = 2;
    posture.mTarget = arena_camera_vec[1];
    posture.mUnk28 = arena_zero_f;
    camera_position_set(&camera, &arena_camera_vec[0]);
    camera.SetPosture(posture);
    camera.SetPerspective(arena_50f, Screen_w.aspect, arena_camera_near_z, arena_camera_far_z);
}

/* Installs the arena scene's ambient colour and one direct light per entry of its four-colour table (the
 * first light twice), each at its `arena_light_vec` position. */
extern "C" void arena_light_init(void) {
    u32* colors;
    u32 color;
    s32 i;

    color = arena_ambient_color;
    set_amblight(0, *(_GXColor*)&color);

    color = *(colors = arena_light_colors);
    make_dir_light2(0, &arena_light_vec[0], *(_GXColor*)&color, 0);
    for (i = 0; i < 4; i++) {
        color = colors[i];
        make_dir_light2(i + 5, &arena_light_vec[i], *(_GXColor*)&color, 0);
    }
}

/* Fills one equip slot's `kind` and its initial `state` for the given kind: kind 1 adds the player's
 * equip page count, kind 2 looks at the id of the acdata record the slot's player owns. */
extern "C" void arena_eqdata_apply(ArenaWork* params, ArenaEqSlot* slot, u8 kind, u8 index) {
    slot->kind_0x08 = kind;
    slot->page_0x02 = 0;
    switch (slot->kind_0x08) {
    case 1: {
        _PLW* base;

        slot->page_limit_0x03 = 5;
        base = (_PLW*)get_move_work_adrs(2);
        if (base != NULL) {
            u8 player = slot->player_0x00;

            slot->page_limit_0x03 += equip_list_page_count((EquipListWork*)&base[player + index * 4]);
        }
        break;
    }
    case 2: {
        _arena_eq_data eq;
        const _arena_eq_data* record;

        if (params->mode_0x04 == 2) {
            dl_acdata_to_ar_eqdata(&eq, slot->player_0x00);
            record = &eq;
        } else {
            record = &params->eq_data_0x10->eq_0x000[slot->player_0x00];
        }
        if (record->head_0x00[0].id_0x00 == 0xB) {
            slot->page_limit_0x03 = 4;
        } else {
            slot->page_limit_0x03 = 3;
        }
        break;
    }
    case 3:
        slot->page_limit_0x03 = 4;
        break;
    default:
        slot->page_limit_0x03 = 0;
        break;
    }
}

/* Clears one equip slot and refills its kind and state from the work block's mode. */
extern "C" void arena_eqdata_reset(ArenaWork* params, ArenaEqSlot* slot, u8 index) {
    slot->player_0x00 = 0;
    slot->player_limit_0x01 = 0;
    slot->page_0x02 = 0;
    slot->page_limit_0x03 = 0;
    slot->stage_col_0x04 = 0;
    slot->stage_row_0x05 = 0;
    slot->stage_cols_0x06 = 0;
    slot->stage_rows_0x07 = 0;
    slot->moved_0x12 = 0;
    slot->ready_0x0B = 0;
    if (params->mode_0x04 == 2) {
        slot->kind_limit_0x09 = 3;
    } else {
        slot->kind_limit_0x09 = 4;
    }
    arena_eqdata_apply(params, slot, 0, index);
    slot->kind_open_0x0A = 0;
    slot->arrow_l_timer_0x0E = 0;
    slot->arrow_r_timer_0x10 = 0;
    slot->grid_mode_0x0C = 0;
}

/* Loads one of the arena's three parameter presets: the mode selects how many equip slots exist and
 * which of the two Vs configurations each of them takes. */
extern "C" void arena_eqdata_setup(ArenaWork* params, u8 mode) {
    params->state_0x00 = mode;
    params->phase_0x01 = 0;
    params->step_0x02 = 0;
    params->round_0x03 = 0;
    switch (mode) {
    case 0:
        arena_eqdata_reset(params, &params->slot_0x14[0], 0);
        params->slot_0x14[0].player_limit_0x01 = 3;
        params->slot_0x14[0].mirror_0x0D = get_arena_cfg(0, 7);
        params->slot_0x14[1].mirror_0x0D = get_arena_cfg(1, 7);
        params->blink_0x44 = 0;
        params->blink_0x46 = 0;
        break;
    case 1:
        arena_eqdata_reset(params, &params->slot_0x14[0], 0);
        params->slot_0x14[0].stage_cols_0x06 = 5;
        params->slot_0x14[0].stage_rows_0x07 = 2;
        params->blink_0x44 = 0;
        params->blink_0x46 = 0;
        break;
    case 2:
        arena_eqdata_reset(params, &params->slot_0x14[0], 0);
        params->slot_0x14[0].player_limit_0x01 = 4;
        arena_eqdata_reset(params, &params->slot_0x14[1], 1);
        params->slot_0x14[1].player_limit_0x01 = 4;
        params->blink_0x44 = 0;
        params->blink_0x46 = 0;
        params->select_countdown_0x48 = 0x1518;
        break;
    default:
        break;
    }
}

#pragma optimization_level 4
/* Resets the arena work for the next round and builds its local (one- or two-player) or network setup,
 * then picks the stage's equip data. */
#pragma push
#pragma opt_lifetimes off
extern "C" void arena_result_next(ArenaWork* work) {
    ArenaEqSlot* slots;
    s32 i;
    s32 count;

    work->state_0x00 = 0;
    work->phase_0x01 = 0;
    work->step_0x02 = 0;
    work->round_0x03 = 0;
    lb_param_w.flag_0x0C[0] = 0;
    lb_param_w.value_0x10[0] = 0;
    lb_param_w.flag_0x0C[1] = 0;
    lb_param_w.value_0x10[1] = 0;
    lb_param_w.flag_0x0C[2] = 0;
    lb_param_w.value_0x10[2] = 0;
    lb_param_w.value_0x16 = 0;
    lb_param_w.value_0x18 = 0;
    lb_param_w.value_0x1A = 0;
    lb_param_w.value_0x1C = 0;
    if (system_w.online_0x8ae == 0) {
        arena_sub_mode_set(0);
        work->solo_0x50 = 1;
    } else {
        work->solo_0x50 = 0;
    }
    if (system_w.net_session_0x90f == 0) {
        if (system_w.field_0x8af == 0) {
            work->mode_0x04 = 0;
            count = 1;
        } else {
            work->mode_0x04 = 1;
            count = 2;
        }
        work->ready_mask_0x08 = 7;
        work->item_mask_0x0A = 0;
        i = 0;
        slots = work->slot_0x14;
        for (; i < count; i++) {
            ArenaEqSlot* slot = &slots[i];
            s32 k;
            const u32* items;
            s32 bit;

            arena_eqdata_reset(work, slot, i);
            slot->user_0x14 = get_vsUser_work(i);
            slot->mirror_0x0D = get_arena_cfg(i, 7);
            work->ready_mask_0x08 |= slot->user_0x14->ready_mask_0xBC;
            if (work->mode_0x04 == 0) {
                items = slot->user_0x14->slot_a_0x6C;
            } else {
                items = slot->user_0x14->slot_b_0x94;
            }
            bit = 0;
            for (k = 0; k < 10; k++) {
                if (items[k] != 0) {
                    work->item_mask_0x0A |= (u16)(1 << bit);
                }
                bit++;
            }
            if (system_w.vs_player_done_0x89c[i] == 0) {
                system_w.vs_player_pending_0x850[slot->user_0x14->player_0xCF] = 1;
            }
        }
        for (s32 player = 0; player < count; player++, slots++) {
            slots->user_0x14->ready_mask_0xBC |= work->ready_mask_0x08;
        }
        switch (work->sub_mode_0x4E) {
        case 1:
            arena_eqdata_setup(work, 1);
            work->slot_0x14[0].stage_col_0x04 = work->stage_0x0C % work->slot_0x14[0].stage_cols_0x06;
            work->slot_0x14[0].stage_row_0x05 = work->stage_0x0C / work->slot_0x14[0].stage_cols_0x06;
            break;
        case 2:
            arena_eqdata_setup(work, 1);
            work->eq_data_0x10 = (const ArenaStageRecord*)arena_stage_config + work->stage_0x0C;
            work->phase_0x01 = 0xC8;
            break;
        default:
            arena_eqdata_setup(work, 0);
            break;
        }
        arena_cfg_apply(0);
    } else {
        NetCtrlWk::copyStaging((u8*)quest_init(0)->record_0x03C);
        work->mode_0x04 = 2;
        work->player_count_0x05 = countOccupiedServerSlots();
        for (s32 player = 0; player < work->player_count_0x05; player++) {
            arena_eqdata_reset(work, &work->slot_0x14[player], player);
        }
        arena_eqdata_setup(work, 1);
        work->phase_0x01 = 0xC8;
    }
    if (work->sub_mode_0x4E != 2) {
        work->stage_0x0C = -1;
    }
    memset(arena_user_data_buf, 0, 0x100);
    memset(arena_user_data_buf + 0x100, 0, 0x100);
}
#pragma pop
#pragma optimization_level reset

/* Steps the arena's state machine one frame (equip picker, stage picker and start-up, network picker and
 * match); returns 1 when the round ends, 2 to leave and -1 after a network drop. */
extern "C" s32 arena_game_task(ArenaWork* work) {
    const PadButtons* pads[2];
    u16 moved_col;
    u16 moved_row;
    _arena_eq_data eq;
    s32 n;
    s32 ready;
    s32 i;
    s32 player;
    ArenaEqSlot* slot;

    if (isServerSelectState() == 1) {
        NetCtrlWk::flushSession();
    }
    n = work->mode_0x04 == 1 ? 2 : 1;
    for (i = 0; i < (s16)n; i++) {
        pads[i] = &Psw[i].button_0x2C0;
    }
    ready = 0;
    switch (work->state_0x00) {
    case 0:
        if (work->solo_0x50 == 0) {
            if ((u32)srt_ready_ck(1) != 1) {
                break;
            }
            PlayStream(1, 58);
            work->solo_0x50 = 1;
        }
        slot = work->slot_0x14;
        switch (work->phase_0x01) {
        case 0:
            switch (work->step_0x02) {
            case 0:
                if ((pads[0]->pressed_0x04 & 0x10) != 0) {
                    switch (slot->player_0x00) {
                    case 0:
                        arena_eqdata_setup(work, 1);
                        titleSE_req(9);
                        break;
                    case 1:
                        work->phase_0x01 = 2;
                        for (i = 0; i < (s16)n; i++) {
                            ArenaEqSlot* slot_i = &work->slot_0x14[i];

                            slot_i->page_0x02 = slot_i->mirror_0x0D;
                            slot_i->page_limit_0x03 = 3;
                            slot_i->ready_0x0B = 0;
                        }
                        sysSE_req(5);
                        break;
                    case 2:
                        sysSE_req(0);
                        work->step_0x02++;
                        work->wait_0x06 = 0;
                        PlayStream(1, 1);
                        break;
                    }
                } else {
                    slot->player_0x00 = menu_cursor_step(slot->player_0x00, slot->player_limit_0x01,
                                                         pads[0]->pressed_0x04 | pads[0]->held_0x14, 1, 2);
                }
                break;
            case 1:
                if ((u32)file_loading_ck(NULL, NULL) != 1) {
                    if (++work->wait_0x06 > 16) {
                        return 2;
                    }
                }
                break;
            }
            break;
        case 1:
            if ((pads[0]->pressed_0x04 & 0x10) == 0) {
                if ((pads[0]->pressed_0x04 & 0x20) != 0) {
                    work->phase_0x01 = 0;
                } else {
                    slot->page_0x02 = menu_cursor_step(slot->page_0x02, slot->page_limit_0x03,
                                                       pads[0]->pressed_0x04 | pads[0]->held_0x14, 1, 2);
                }
            }
            break;
        case 2:
            for (player = 0, slot = work->slot_0x14; player < (s16)n; player++) {
                ArenaEqSlot* slot_i = &work->slot_0x14[player];
                const PadButtons* pad;

                slot_i->moved_0x12 = 0;
                pad = pads[player];
                if (slot_i->ready_0x0B == 0) {
                    u16 buttons = pad->pressed_0x04;

                    if ((buttons & 0x10) != 0) {
                        slot_i->ready_0x0B = 1;
                        slot_i->mirror_0x0D = slot_i->page_0x02;
                        sysSE_req(0);
                        arena_cfg_set(player, 7, slot_i->mirror_0x0D);
                    } else if ((buttons & 0x20) != 0) {
                        slot_i->ready_0x0B = 1;
                        sysSE_req(1);
                    } else {
                        slot_i->page_0x02 = menu_cursor_step_forward(slot_i->page_0x02, slot_i->page_limit_0x03,
                                                                      buttons | pad->held_0x14, 4, 8, 6,
                                                                      &slot_i->moved_0x12);
                    }
                }
            }
            for (i = 0; i < (s16)n; i++, slot++) {
                if (slot->ready_0x0B != 0) {
                    ready++;
                }
            }
            if (ready >= (s16)n) {
                work->phase_0x01 = 0;
            }
            break;
        }
        break;
    case 1:
        if (++work->blink_0x44 > 20) {
            work->blink_0x44 = 0;
        }
        switch (work->phase_0x01) {
        case 0:
            if (work->solo_0x50 == 0) {
                if ((u32)srt_ready_ck(1) != 1) {
                    break;
                }
                PlayStream(1, 58);
                work->solo_0x50 = 1;
            }
            switch (work->step_0x02) {
            case 0:
                if ((pads[0]->pressed_0x04 & 0x10) != 0) {
                    s32 rowOffset = work->slot_0x14[0].stage_row_0x05 * work->slot_0x14[0].stage_cols_0x06;
                    s32 stage = rowOffset + work->slot_0x14[0].stage_col_0x04;

                    if ((work->ready_mask_0x08 & (1 << stage)) != 0) {
                        work->step_0x02++;
                        work->stage_0x0C = stage;
                        work->eq_data_0x10 = (const ArenaStageRecord*)arena_stage_config + stage;
                        work->wait_0x06 = 0;
                        titleSE_req(11);
                        PlayStream(1, 1);
                    } else {
                        sysSE_req(2);
                    }
                } else if ((pads[0]->pressed_0x04 & 0x20) != 0) {
                    arena_eqdata_setup(work, 0);
                    sysSE_req(1);
                } else {
                    work->slot_0x14[0].stage_col_0x04 = menu_cursor_step_fixed_tail(
                        work->slot_0x14[0].stage_col_0x04, work->slot_0x14[0].stage_cols_0x06,
                        pads[0]->pressed_0x04 | pads[0]->held_0x14, 4, 8, &moved_col);
                    work->slot_0x14[0].stage_row_0x05 = menu_cursor_step_fixed_tail(
                        work->slot_0x14[0].stage_row_0x05, work->slot_0x14[0].stage_rows_0x07,
                        pads[0]->pressed_0x04 | pads[0]->held_0x14, 1, 2, &moved_row);
                    if (moved_col != 0 || moved_row != 0) {
                        titleSE_req(10);
                    }
                }
                break;
            case 1:
                if (++work->wait_0x06 > 16) {
                    work->step_0x02++;
                    if (system_w.field_0x8af == 0) {
                        loading_disp_set(1, 0);
                    } else {
                        loading_disp_set(1, 5);
                    }
                    snd_bank_layout(0);
                    scene_se_bank_load(0, 0);
                    title_bgm_load();
                }
                break;
            case 2:
                if (srt_ready_ck(1) != 0) {
                    work->phase_0x01++;
                    init_player_work();
                    player_init_data_load();
                    player_control_move();
                }
                break;
            }
            break;
        case 1:
            if ((u32)file_loading_ck(NULL, NULL) != 1) {
                work->phase_0x01++;
                arena_camera_init(work);
                pl_motion_set();
                ((StageMapView*)stage_w)->mapno = 0xFF;
                ((StageMapView*)stage_w)->areano = 0;
                filter_reset();
                light_init();
                arena_light_init();
                player_control_move();
            }
            break;
        case 2:
            if (player_move_start_ck() == 1) {
                title_se_load();
                player_move_start(-1);
                if (work->mode_0x04 == 2) {
                    work->phase_0x01++;
                    work->sync_sent_0x4A = 0;
                    work->sync_tick_0x4C = 0;
                } else {
                    loading_disp_set(0, 0);
                    PlayStream(1, 55);
                    arena_eqdata_setup(work, 2);
                }
            }
            player_control_move();
            break;
        case 3:
            if (getLinkStatus() == 1 || system_w.net_result_wait_0x8c1 == 1) {
                net_session_abort_start();
                return -1;
            }
            if (isSessionStartDone() != 0) {
                if (isReadyCountOne() == 1 && work->sync_sent_0x4A == 0 && (u32)lb_seen_pad_ck(4) == 1) {
                    work->sync_sent_0x4A = 1;
                    lb_sub0b_send(NetCtrlWk::getSelectedServer(), 4);
                }
                if ((++work->sync_tick_0x4C & 0x1F) == 0) {
                    lb_sub0a_send(NetCtrlWk::getSelectedServer(), 4);
                }
                if (lb_handled_ck(4) != 0) {
                    loading_disp_set(0, 0);
                    PlayStream(1, 55);
                    arena_eqdata_setup(work, 2);
                }
            }
            break;
        case 200:
            work->phase_0x01++;
            if (work->mode_0x04 == 2 || system_w.field_0x8af == 0) {
                loading_disp_set(1, 0);
            } else {
                loading_disp_set(1, 5);
            }
            snd_bank_layout(0);
            scene_se_bank_load(0, 0);
            title_bgm_load();
            break;
        case 201:
            if (srt_ready_ck(1) != 0) {
                work->phase_0x01 = 1;
                init_player_work();
                player_init_data_load();
                player_control_move();
            }
            break;
        }
        break;
    case 2:
        if (work->mode_0x04 == 2 && getLinkStatus() == 1) {
            net_session_abort_start();
            return -1;
        }
        if (++work->blink_0x44 > 35) {
            work->blink_0x44 = 0;
        }
        if (++work->blink_0x46 > 40) {
            work->blink_0x46 = 0;
        }
        if (work->select_countdown_0x48 > 0) {
            work->select_countdown_0x48--;
        }
        switch (work->phase_0x01) {
        case 0:
            for (i = 0; i < (s16)n; i++) {
                ArenaEqSlot* slot_i = &work->slot_0x14[i];
                const PadButtons* pad;

                slot_i->moved_0x12 = 0;
                pad = pads[i];
                if (slot_i->arrow_l_timer_0x0E != 0) {
                    if (++slot_i->arrow_l_timer_0x0E > 10) {
                        slot_i->arrow_l_timer_0x0E = 0;
                    }
                }
                if (slot_i->arrow_r_timer_0x10 != 0) {
                    if (++slot_i->arrow_r_timer_0x10 > 10) {
                        slot_i->arrow_r_timer_0x10 = 0;
                    }
                }
                if (slot_i->ready_0x0B == 0) {
                    if (slot_i->kind_open_0x0A == 0) {
                        if ((pad->hold_0x00 & 0x80) != 0 && slot_i->grid_mode_0x0C == 0 &&
                            (work->mode_0x04 != 2 || work->select_countdown_0x48 != 0)) {
                            slot_i->kind_open_0x0A = 1;
                            sysSE_req(5);
                        } else {
                            u32 buttons = pad->pressed_0x04;

                            u32 mode;

                            if ((buttons & 0x10) != 0 ||
                                ((mode = work->mode_0x04) == 2 && work->select_countdown_0x48 == 0)) {
                                if (slot_i->grid_mode_0x0C == 0) {
                                    slot_i->ready_0x0B = 1;
                                    sysSE_req(0);
                                    if (work->mode_0x04 == 2) {
                                        work->phase_0x01 = 100;
                                        lb_sub1d_send(my_player_no(), slot_i->player_0x00);
                                    }
                                }
                            } else if (mode != 2 && (buttons & 0x2000) != 0) {
                                slot_i->grid_mode_0x0C ^= 1;
                                slot_i->stage_col_0x04 = 0;
                                slot_i->stage_row_0x05 = 0;
                                slot_i->stage_cols_0x06 = 4;
                                slot_i->stage_rows_0x07 = 4;
                                sysSE_req(5);
                            } else if (slot_i->grid_mode_0x0C == 0) {
                                if ((u32)(slot_i->kind_0x08 - 1) > 2) {
                                    if (slot_i->kind_0x08 == 0) {
                                        slot_i->player_0x00 = menu_cursor_step_forward(
                                            slot_i->player_0x00, slot_i->player_limit_0x01, buttons | pad->held_0x14,
                                            4, 8, 6, &slot_i->moved_0x12);
                                        if ((slot_i->moved_0x12 & 4) != 0) {
                                            slot_i->arrow_l_timer_0x0E = 1;
                                        } else if ((slot_i->moved_0x12 & 8) != 0) {
                                            slot_i->arrow_r_timer_0x10 = 1;
                                        }
                                    }
                                } else {
                                    buttons |= pad->held_0x14;
                                    if ((buttons & 0xC) != 0) {
                                        slot_i->player_0x00 = menu_cursor_step(
                                            slot_i->player_0x00, slot_i->player_limit_0x01, buttons, 4, 8);
                                        switch (slot_i->kind_0x08) {
                                        case 2: {
                                            const _arena_eq_data* record;

                                            if (work->mode_0x04 == 2) {
                                                dl_acdata_to_ar_eqdata(&eq, slot_i->player_0x00);
                                                record = &eq;
                                            } else {
                                                record = &work->eq_data_0x10->eq_0x000[slot_i->player_0x00];
                                            }
                                            if (record->head_0x00[0].id_0x00 == 0xB) {
                                                slot_i->page_limit_0x03 = 4;
                                            } else {
                                                slot_i->page_limit_0x03 = 3;
                                            }
                                            break;
                                        }
                                        case 1: {
                                            _PLW* base;

                                            slot_i->page_limit_0x03 = 5;
                                            base = (_PLW*)get_move_work_adrs(2);
                                            if (base != NULL) {
                                                slot_i->page_limit_0x03 += equip_list_page_count(
                                                    (EquipListWork*)&base[slot_i->player_0x00 + i * 4]);
                                            }
                                            break;
                                        }
                                        }
                                        if (slot_i->page_0x02 >= slot_i->page_limit_0x03) {
                                            slot_i->page_0x02 = 0;
                                        }
                                    } else {
                                        slot_i->page_0x02 = menu_cursor_step_fixed_tail(
                                            slot_i->page_0x02, slot_i->page_limit_0x03, pad->trigger_0x0C, 0x800,
                                            0x400, &slot_i->moved_0x12);
                                    }
                                }
                            } else {
                                slot_i->stage_col_0x04 = menu_cursor_step(
                                    slot_i->stage_col_0x04, slot_i->stage_cols_0x06, buttons | pad->held_0x14, 4, 8);
                                slot_i->stage_row_0x05 = menu_cursor_step(
                                    slot_i->stage_row_0x05, slot_i->stage_rows_0x07,
                                    pad->pressed_0x04 | pad->held_0x14, 1, 2);
                            }
                        }
                    } else if ((pad->hold_0x00 & 0x80) != 0 &&
                               (work->mode_0x04 != 2 || work->select_countdown_0x48 != 0)) {
                        slot_i->kind_open_0x0A = 1;
                        slot_i->kind_0x08 = menu_cursor_step_fixed_tail(
                            slot_i->kind_0x08, slot_i->kind_limit_0x09, pad->pressed_0x04 | pad->held_0x14, 1, 2,
                            &slot_i->moved_0x12);
                        if ((slot_i->moved_0x12 & 3) != 0) {
                            arena_eqdata_apply(work, slot_i, slot_i->kind_0x08, i);
                        }
                    } else {
                        slot_i->kind_open_0x0A = 0;
                    }
                } else if (slot_i->ready_0x0B == 1) {
                    ready++;
                    if (system_w.field_0x8af == 0) {
                        work->phase_0x01++;
                        work->wait_0x06 = 0;
                        sysSE_stop(31);
                        PlayStream(1, 1);
                    } else if (ready == 2) {
                        work->phase_0x01++;
                        work->wait_0x06 = 0;
                        sysSE_stop(31);
                        PlayStream(1, 1);
                    } else if ((pad->pressed_0x04 & 0x20) != 0) {
                        slot_i->ready_0x0B = 0;
                        ready--;
                    }
                }
            }
            break;
        case 1:
            if (++work->wait_0x06 > 16) {
                return 1;
            }
            break;
        case 100:
            if (countOccupiedServerSlots() <= 1 || work->slot_0x14[1].ready_0x0B == 1) {
                work->phase_0x01 = 1;
                work->wait_0x06 = 0;
                sysSE_stop(31);
                PlayStream(1, 1);
            }
            break;
        }
        arena_player_init(work);
        player_control_move();
        yure_move();
        light_move();
        ((nw4r::g3d::ScnRoot*)pRoot)->SetCurrentCamera(0);
        break;
    }
    return 0;
}

/* The spawn offsets `arena_player_init` indexes by slot kind: three (x, y, z) rows - kind 0 at the
 * origin, kind 1 to the left and kind 2 to the right - and a zero pad word.  `.data` 0x80607.. (0x28 B). */
f32 arena_player_offset_table[10] = {0.0f, 0.0f, 0.0f, -140.0f, -40.0f, 0.0f, 140.0f, -40.0f, 0.0f, 0.0f};

/* The four direct-light colours `arena_light_init` installs (RGBA words). */
u32 arena_light_colors[4] = {0x5A5A5AFF, 0xFFFFFFFF, 0x405050FF, 0x808080FF};

/* The band's `.bss` (0x806E3E10..0x806E40C0, 0x2B0 B).  The definitions follow every body: defined above them,
 * MWCC addresses the three objects through one `...bss.0` base, which the target does not do. */
u8 arena_user_data_buf[0x200];
ArenaWork arena_work;
u32 arena_draw_func[4];
/* The arena camera's eye and look-at and the four arena light positions, built by the unit's `__sinit`. */
nw4r::math::VEC3 arena_camera_vec[2] = {
    nw4r::math::VEC3(arena_zero_f, arena_85f, arena_440f),
    nw4r::math::VEC3(arena_zero_f, arena_75f, arena_zero_f),
};
nw4r::math::VEC3 arena_light_vec[4] = {
    nw4r::math::VEC3(arena_zero_f, arena_zero_f, arena_50f),
    nw4r::math::VEC3(arena_n50f, arena_70f, arena_20f),
    nw4r::math::VEC3(arena_70f, arena_n30f, arena_n20f),
    nw4r::math::VEC3(arena_zero_f, arena_100f, arena_zero_f),
};
ArenaQuestInfoList* que_info;
u8* arena_lsp_data_adrs;
