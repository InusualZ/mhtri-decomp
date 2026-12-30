/*
 * ef/system_core.cpp - the game-system core: the `system_w` interface and its mode/loading accessors, the file
 *   loader, the work heap, the texture loader, the loading display, the HOME-button control and the hbm/PMIC block.
 * RANGE. .text 0x800CE5A8-0x800D2FEC (127 functions); extab 0x8000A5E4-0x8000A77C, extabindex 0x80023C7C-0x80023EE0,
 *   .ctors 0x8056F2EC-0x8056F2F0, .data 0x80595118-0x80595378, .bss 0x80694C68-0x80695610, .sdata
 *   0x80791358-0x80791370, .sbss 0x80794958-0x80794970, .sdata2 0x80796360-0x807963C0.  Left edge: `ef/ef_sphere.cpp` ends at 0x800CE5A8 and
 *   `fn_800CE5A8` (the `system_w` side-table size 0x84D0) is called only from this unit's `memory_layout_init`.  Right edge:
 *   `__sinit_\system_core_cpp` is the TU's static initialiser (the `.ctors` word) and `__ct__10SysLoadingFv` the loading
 *   display's constructor; every function from 0x800D2FEC reads `.sbss` 0x80794970 (the `nw_resource.cpp` resource manager).
 * FLAGS. system_clear_color_set takes a scoped `#pragma dont_inline on`: retail calls the implicit
 *   `_GXColor::operator=` (`__as__8_GXColorFRC8_GXColor`, 0x8004C4F0) for each `GXColor` assignment, which inlines
 *   without it.
 * FLAGS. `cflags_main` plus a file-wide `#pragma peephole off` (retail keeps every `clrlwi`/`extsh` narrowing and the
 *   unfused compares: 20 rows rose with it, none fell) and `#pragma optimization_level 4` (the sprite step's switch lowering
 *   and timer-clear unroll; two more rows rose, none fell); a closing `#pragma dont_inline on` makes the static initialiser
 *   call the display's constructor out of line, as retail does.
 * SHAPES. player_count_set stores one byte. Its callers in arena_task and pl_motion sign-extend
 *   the count before the call. The s8 parameter keeps the store unchanged and avoids a caller mask.
 * NAMES. The unit name is a GUESS (no `__FILE__` string names the range; it is the game-system core).  The runtime
 *   dump names the loader, mode, work-heap, texture and string-table accessors (`file_loading_ck`, `load_file_req`,
 *   `load_file`, `ran_suu`, `system_w_clr`, `all_reset`, `PlayMode_ck`, `GameMode_set`, `PlayMode_set`,
 *   `work_mem_alloc`, `work_mem_free`, `get_move_work_adrs`, `get_move_work_max`, `set_move_work_max`,
 *   `create_move_work`, `TPLtexLoad`, `loading_disp_set`, `hbm_disable`, `hbm_enable`, `pmic_disp_off`,
 *   `get_str_tbl_ptr`, `get_str_tbl`); `GameMode_ck`, `my_player_no`, `my_player_no_set`, `player_count_get`,
 *   `player_count_set`, `game_ready_ck`, `game_reset_to_title`, `move_work_state_ck`, `ef_move_state_dispatch` and
 *   `setTransferDisplayState` are GUESSes from their bodies and callers (the dump's `SaveLoad::DidGameIDChange` /
 *   `BTM_IsDeviceUp` at four of these addresses contradict the one-byte bodies).
 *   GUESS (from each body and its callers): rand_lcg_step
 *   GUESS (from its body and its kitchen caller): str_tbl_course_get
 *   GUESS (from each body and its menu callers): str_tbl_skill_get (+0x90, read by the skill-status page),
 *   str_tbl_item_kind_get (+0x94, read through Pl's item_kind_name_get)
 *   GUESS (from each body and its callers): system_stream_count_step, system_scene_reset, system_full_reset
 *   GUESS: `monster_size_value_get` (0x800CEE74, from its body and its quest-result caller).
 *   GUESS (from each body): `loading_caption_set` (0x800D0FCC: retail passes it the quest's field text and it copies
 *   the loading caption - `quest/quest_entry.cpp`'s zero-argument call is wrong), `sys_work_stack` (.bss 0x80694CB8, the bottom/top
 *   work stack `work_stack_alloc`..`work_stack_free` run), `sys_loading` (.bss 0x80695320, the loading display),
 *   `sys_loading_sprites`/`sys_loading_pos`/`sys_loading_counts`, `move_work_counts`, `sys_resident_path`.
 *   GUESS (from each body and its callers): `dvd_file_info_copy`, `load_queue_pop`, `load_req_copy`,
 *   `load_file_direct`, `dvd_read_wait`, `dvd_open_wait`, `quest_system_reset`, `memory_layout_init`,
 *   `pack_entry_size`, `enemy_work_release_all`, `move_work_kind_alloc`, `resident_file_load`, `stream_ring_reset`,
 *   `work_stack_alloc`, `work_stack_find`, `work_stack_free_index`, `work_stack_free`, `work_stack_reset`,
 *   `tex_palette_bind`, `tex_palette_bind_point`, `tex_slot_free`, `loading_disp_reset`, `system_nop`,
 *   `tex_coord_gen_set`, `sound_volume_mute_set`, `sys_msg_build`.
 *   GUESS (from each body and its callers): `loading_sprite_step` (the sprite wave of the loading display, run by the draw
 *   while `system_w`+0x05 is clear), `loading_disp_draw` (pad_connect's frame draw calls it), `loading_pad_icon_draw` (the
 *   draw calls it per pad whose `system_w`+0x7DC cell is set), `hbm_control`/`hbm_draw` (a HOME press of either pad,
 *   `system_w`'s +0x8CC/+0x8D0/+0x8D4 hooks), `hbm_sound_fade_out`/`hbm_sound_fade_in`/`hbm_sound_fade_reset`
 *   (the four-frame master-volume ramps around the menu), `hbm_work_reset`, `hbm_work` (.bss 0x80695468),
 *   `pad_disconnect_notice` (Pl's motion code calls it per player; it shows string 47 of table 4 once per disconnect),
 *   `pad_notice_shown` (.sbss 0x80794960), `loading_sprite_uv`/`loading_frame_uv`/`loading_pad_icon_uv` (.data cells),
 *   `loading_frame_color` (.sdata 0x80791368).  GUESS (from each table's contents and readers): `loading_sprite_uv_short`
 *   / `loading_sprite_uv_long` (.data 0x805951B8/0x805951F8, the sprite cells of languages 0-1 and 2-5),
 *   `sys_loading_pos_lang01`..`sys_loading_pos_lang5` (.data 0x80595240..0x805952D0, indexed by `system_w`+0x09),
 *   `stream_reserve_sizes` (.sdata 0x80791358), `load_queue_peak` (.sbss 0x80794958, `fn_800CE9F0`'s high-water
 *   mark), `load_queue_work` (.bss 0x80694C68, the loader queue), `str_tbl_work` (.bss 0x806954AC).  Foreign GUESS
 *   names proposed through the registry: `GetSystemVcnt`
 *   (main.cpp), `snd_se_level_set`, `snd_fade_level_set`, `snd_reverb_advance`, `snd_reverb_apply`
 *   (sound/snd_stream_reloc.cpp), `se_volume_table` (sound/snd_bank_loader.cpp).
 * SHAPES. `memory_layout_init` fills its size table through a walking pointer (`*size++ = ...`): retail stores every
 *   size to the stack and never reads it back; constant indices (`sizes[n]`, an array, a struct, an unused alias or
 *   `#pragma opt_dead_assignments off`) let MWCC drop the dead stores (568 -> 480-496 B), the walked pointer keeps them.
 * RESIDUALS (get_move_work_max). The owner's single `u32` declaration (owner ruling 2026-12-30): every caller here
 *   recovers in full (a `u16` local, a `u32` count narrowed at the compare, or a `(u16)` call cast, chosen per site by
 *   measurement); no residual.
 * RESIDUALS. Every row is written; rows below 100 (`unitscore.py ef/system_core --threshold 100`):
 *  - `memory_layout_init`: retail keeps the zero in r31 and `system_w` in r30, ours the other way round (declaration
 *    orders, the zero stored first and a named zero do not move it);
 *  - `loading_disp_reset`: two loads keep `0x18`/`0x14(r30)` where retail has `0x14`/`0x10` from the array's own address
 *    (`sys_tex_file_table+4`); every spelling of the base (`entries`, `&entries[0]`) folds the member offset.  The
 *    zero word at 0x8058AF74 fits alignment padding before an 8-aligned `ResFileEntry[4]` at 0x8058AF78 (playbook 146),
 *    whose own symbol would be retail's base; that needs the run's strings in a unit whose `.data` starts 8-aligned
 *    (a separate 4-aligned data unit at 0x8058AF44 cannot hold an 8-aligned array), so it waits on the owner of the run;
 *  - `move_work_kind_alloc`: register colouring only (case 6's `count * 0x41` keeps the shifted value in r0 where
 *    retail uses r30; operand forms, inline size helpers and scoped optimizer pragmas measured equal or worse).
 *   SHAPES. `resident_file_load` assigns the address in one chain (`u32 file = system_w.field_0x880 = ...`).
 *   SHAPES. `snd_se_level_set`/`movie_playing_ck` are cast views: retail sign-extends the SE level (an `s16`
 *   parameter; the owner's callers pass `s32`) and compares the movie test's result whole (its owner returns `u8`).
 *   In `loading_disp_draw`, the background and sprite passes reuse tex_w and tex_h. Declaring them before
 *   base_x gives f26, f27 and f28 in that order. The range tests in `loading_disp_draw`
 *   are written `(u32)(u8)(mode + 0xFF) <= 3` (an `if`, not a `switch`: the switch lowers to `subi` with no `clrlwi`, 4 B
 *   short) and `(u8)(mode + 0xFC)` (retail's 8-bit wrap); split declarations and their order are
 *   register-allocation shapes (`enemy_work_release_all`, the work-stack and texture binders, `load_queue_task`,
 *   `loading_pad_icon_draw`'s float order).  The functions are defined in retail address order (extab identical);
 *   the C functions carry `extern "C"` one by one.  `.bss`'s side table and work stack carry a 4-byte tail pad (retail's
 *   objects are 0x50/0x668) and `.sbss` an `unused_sbss_0x04` word (retail's hole before `pad_notice_shown`).
 *   flipcheck: the open rows above remain; `.sdata` is 0x14 to retail's 0x18
 *   (the section's 8-byte tail).
 * SHAPES. `work_stack_alloc` reads the block count once into a `u8 n` for the bottom-side bound test and the live-flag
 *   store (the other block-table stores re-read `count_0x20`, as retail does).
 *   `loading_sprite_step` keeps the sprite count and derives the last index from it. This places the copy of the
 *   starting index after the two address calculations, matching retail's right-to-left loop setup.
 */

#include "types.h"
#include "MTX/mtx.h" /* PSMTXIdentity (first: `ef.h` defers its `Vec` to this header) */
#include "MTX/mtx44.h" /* C_MTXOrtho */
#include "gx.h"
#include "Runtime.PPCEABI.H/memset.h" /* memset is owned by Runtime.PPCEABI.H/memset.c (rule 2) */
#include "unsplit/unknown.h" /* SystemWork / system_w (undecided module, rule 2's unsplit gap) */
#include "ai/ainpc_w.h" /* `ainpc_w`, owned by ai/fn_802D44F4.cpp (rule 2): fn_800CEF60 clears it */
#include "face_tex.h" /* face_buf_size_get (rule 2) */
#include "ef/system_clear_color_set.h"
#include "DVD/dvdfs.h" /* DVDFileInfo, DVDOpen, DVDClose, DVDReadAsyncPrio */
#include "OS/OSCache.h" /* DCFlushRange */
#include "MSL_C/string.h" /* strcpy */
#include "MSL/strlen.h" /* strlen */
#include "ef/sys_quest_move.h" /* SysQuestMove */
#include "menu/movie.h" /* movie_drive_wait */
#include "sound/fn_800E3CBC.h" /* prim_init_all, sound_free_lists_reset */
#include "ef/eft_res.h" /* eft_res_release_all, eft_res_pool_reset */
#include "enemy/ENEMY_WORK.h" /* _ENEMY_WORK */
#include "Pl/pl_coll.h" /* pl_coll_table_clear */
#include "font/flfnt.h" /* font_buffer_size_get */
#include "TPL/tpl.h" /* TPLBind, TPLGet */
#include "userdata_util.h" /* wii_sysmsg_gen */
#include "RVLGX/GXAttr.h" /* GXSetTexCoordGen2 */
#include "sound/fn_800E46E8.h" /* stream_volume_slot_set */
#include "RVLGX/GXTexture.h" /* GXInitTexObj, GXInitTexObjLOD */
#include "ef/effect.h" /* effect_layer_reset */
#include "enemy/em_model.h" /* em_model_pool_reset */
#include "Pl/player_control.h" /* player_control_release */
#include "enemy/em_prog_support.h" /* em_prog_support_reset */
#include "camera/camera_work_init.h" /* camera_work_init */
#include "light/light.h" /* light_init, light_work_reset */
#include "screen_filter.h" /* filter_reset, filter_flag_clear, fade_reset */
#include "nw_resource.h" /* nwWorkInitialize */
#include "userdata_item.h" /* subTransReset */
#include "pad_connect.h" /* pad_connect_reset */
#include "draw_shape.h" /* draw_shape_reset */
#include "sound/snd_bank_loader.h" /* snd_bank_loader_reset */
#include "mh3_pad.h" /* pad_motor_stop_all, task_slot_table_clear, arena_task_start */
#include "sound/fn_800D7F54.h" /* sound_frame_entry */
#include "sound/fn_800F2A94.h" /* bgm_stop_all, snd_quest_result_bgm_set */
#include "stage/stg_w.h" /* stage_area_slot_release */
#include "ef/sys_tex_file_table.h" /* sys_tex_file_table */
#include "enemy/em_pop.h" /* quest_move_sub_state_4_set */
#include "menu/menu_item.h" /* menu_item_close */
#include "stage/get_now_mapno.h" /* get_now_mapno */
#include "lobby/lobby_w.h" /* lobby_w */
#include "nw4r/math.h" /* nw4r::math::VEC3, rotVecZ */
#include "RVLGX/GXBump.h" /* GXSetNumIndStages, GXSetTevDirect */
#include "RVLGX/GXFrameBuf.h" /* GXSetCopyFilter */
#include "RVLGX/GXGeometry.h" /* GXBegin, GXSetCullMode */
#include "RVLGX/GXLight.h" /* GXSetNumChans, GXSetChanCtrl */
#include "RVLGX/GXPixel.h" /* GXSetBlendMode, GXSetColorUpdate, GXSetZMode */
#include "RVLGX/GXTev.h" /* GXSetNumTevStages, GXSetTevOp, GXSetTevOrder */
#include "RVLGX/GXTransform.h" /* GXSetProjection, GXLoadPosMtxImm, GXSetCurrentMtx */
#include "mh3_pad/Screen_w.h" /* Screen_w */
#include "main.h" /* ck_WideMode */
#include "fn_80040598.h" /* kbd_reset_call */
#include "font/dbg_drawgraph.h" /* dbg_drawgraph_init */
#include "hud/get_lsp_data.h" /* get_lsp_data */
#include "g3d/g3d_state.h" /* g3d_state_invalidate */
#include "draw_shape.h" /* drawshape_tex_obj_get */
#include "ef/eft052.h" /* hud_msg_push_two_line */
#include "mh3_pad/Psw.h" /* Psw */
#include "MSL_C/printf.h" /* sprintf */
#include "pad_hold_ck.h" /* pad_hold_ck */
#include "lobby/lb_quest_screen.h" /* quest_clock_reset */
#include "menu/get_pop_dat_ptr.h" /* get_arena_cfg, event_demo_ck */
#include "mh3_pad/option_w.h" /* option_w */
#include "sound/snd_master_volume_set.h" /* snd_master_volume_set, snd_stream_reloc_pause/resume */
#include "sound/snd_track_pause.h" /* snd_track_pause, snd_track_resume */
#include "sound/snd_stream_reloc.h" /* snd_se_level_set, snd_fade_level_set, snd_reverb_advance, snd_reverb_apply */
#include "ef/get_move_work_max.h" /* get_move_work_max (this unit's own leaf header) */
#include "ef/monster_size_value_get.h" /* this unit's own leaf header */
#include "ef/monster_size_table_get.h" /* this unit's own leaf header */
#include "enemy/enemy_work_release.h" /* enemy_work_release (enemy/enemy_control.cpp) */
#include "sound/snd_work.h" /* SndWork */

#pragma peephole off
#pragma optimization_level 4

/* --------------------------------------------------------------------------------------------- */
/* The unit's own claimed data, defined in emission order: `.bss` (the loader queue, the work stack, the loading
 * display, the HOME work, the message tables), `.data` (the tables below; `loading_pad_icon_uv` follows
 * `hbm_control`'s jump table), `.sdata` and `.sbss`. */
/* --------------------------------------------------------------------------------------------- */

/* The system side table at .bss:0x80694C68: a 0x4C-byte record whose +0x48 word is the 0x84D0-byte
 * work buffer.  `load_queue_reset` zeroes it; `fn_800CE680`/`fn_800CEDBC`/`fn_800CE9F0` read the two
 * leading fields and the buffer pointer. */
/* A load request's path, copied as one record.  size: 0x100 */
typedef struct SysPath {
    /* +0x00 */ char text[0x100];
} SysPath;

/* A load request's callback arguments, copied as one record.  size: 0x40 */
typedef struct SysArgs {
    /* +0x00 */ u32 arg[16];
} SysArgs;

/* The completion callback a load request carries: the path, the buffer and the request's arguments. */
/* untyped: byte range - the loaded file image */
typedef void (*SysLoadCallback)(char* path, void* buffer, s32 argc, u32* args);

/* One background load request: the buffer and its size, the path, the callback and its arguments, and the state
 * (1 queued, 2 read).  size: 0x154 */
typedef struct SysEntry {
    /* +0x000 */ u32 size;
    /* +0x004 */ void* buffer;
    /* +0x008 */ SysPath path;
    /* +0x108 */ SysLoadCallback callback;
    /* +0x10C */ s32 argc;
    /* +0x110 */ SysArgs args;
    /* +0x150 */ u32 state;
} SysEntry; /* size: 0x154 */

typedef struct SysBuf {
    /* +0x000 */ SysEntry entries[100]; /* the count limit fn_800CE9F0 tests is 0x63 */
} SysBuf; /* size: 0x84D0 */

typedef struct SysSideTable {
    /* +0x00 */ s32 state;        /* 0 idle, 1 opening, 2 reading, 3 read (`fn_800CE680` writes it) */
    /* +0x04 */ s32 count;        /* fn_800CE9F0's allocation counter */
    /* +0x08 */ s32 frames;       /* the frames the current read has taken */
    /* +0x0C */ DVDFileInfo file; /* the open file of the head request */
    /* +0x48 */ SysBuf* buf;      /* the work buffer the loader allocates */
    /* +0x4C */ u8 pad_0x4C[0x4];  /* past the 0x4C bytes the reset clears; retail's object is 0x50 */
} SysSideTable; /* size: 0x50 */

SysSideTable load_queue_work; /* .bss:0x80694C68, the loader queue's state */

/* The command-table dispatch pair the data layer calls through (.sdata:com_data_func). */
typedef void (*ComDataFunc)(u8, u16, f32*);
typedef void (*ComDataFunc1)(u8, const u16**);

/* The HOME-button work at .bss:0x80695468: the control's state, the sound fade's step and frame, the screen fade's
 * hold, alpha and alpha step, and whether the fade is drawn.  size: 0x44 */
typedef struct SysHbmWork {
    /* +0x00 */ u8 state_0x00;       /* 0 idle, 1-3 the screen fade out/hold/in, 10-13 the menu's sound fade and run */
    /* +0x01 */ u8 fade_step_0x01;   /* the sound fade's step */
    /* +0x02 */ u8 pad_0x02[0x2];
    /* +0x04 */ s16 hold_0x04;       /* the faded screen's hold frames */
    /* +0x06 */ s16 fade_timer_0x06; /* the sound fade's frame */
    /* +0x08 */ u8 pad_0x08[0x18];
    /* +0x20 */ s32 alpha_0x20;      /* the screen fade's alpha, 0..0xFF */
    /* +0x24 */ s32 alpha_step_0x24; /* its step per frame (0x10 after the reset) */
    /* +0x28 */ u8 fade_on_0x28;     /* the fade is drawn */
    /* +0x29 */ u8 pad_0x29[0x1B];
} SysHbmWork; /* size: 0x44 */

/* One work-stack block's name.  size: 0x10 */
typedef struct SysStackName {
    /* +0x00 */ char text[0x10];
} SysStackName;

/* The work stack at .bss:0x80694CB8, spanning the +0x4C region: blocks are taken from the bottom (named, at most 64)
 * or from the top. */
typedef struct SysStack {
    /* +0x000 */ u32 head;            /* the region base */
    /* +0x004 */ u32 size;            /* the region size */
    /* +0x008 */ u32 field_0x08;      /* the bottom the rewind returns to */
    /* +0x00C */ u32 cur_0x0C;        /* the next bottom block */
    /* +0x010 */ u32 used_0x10;       /* the bytes taken from the bottom */
    /* +0x014 */ u32 end_0x14;        /* the region end */
    /* +0x018 */ u32 top_0x18;        /* the top mark */
    /* +0x01C */ u32 used_top_0x1C;   /* the bytes taken from the top */
    /* +0x020 */ u8 count_0x20;       /* the bottom blocks */
    /* +0x021 */ u8 live_0x21[64];
    /* +0x061 */ u8 pad_0x61[0x3];
    /* +0x064 */ u32 addr_0x64[64];
    /* +0x164 */ u32 size_0x164[64];
    /* +0x264 */ SysStackName name_0x264[64];
    /* +0x664 */ u8 pad_0x664[0x4];   /* past the 0x664 bytes `stream_ring_reset` clears; retail's object is 0x668 */
} SysStack; /* size: 0x668 */

/* One entry of an archive's big-endian table: its offset from the archive and its size.  size: 0x8 */
typedef struct SysArchiveEntry {
    /* +0x0 */ u32 offset;
    /* +0x4 */ u32 size;
} SysArchiveEntry;

/* An archive the system core reads entries out of: the big-endian count and the table.  size: 0xC (lower bound,
 * an approximation: one entry) */
typedef struct SysArchive {
    /* +0x0 */ s32 count;
    /* +0x4 */ SysArchiveEntry entries[1];
} SysArchive;


/* The message/resource pointer table `get_str_tbl_ptr` returns (.bss:0x806954AC): three of its
 * pointer slots are indexed by a u16 id. */
typedef struct StrTbl {
    /* +0x000 */ u8 pad_0x00[0x90];
    /* +0x090 */ u32* field_0x90;
    /* +0x094 */ u32* field_0x94;
    /* +0x098 */ u8 pad_0x098[0x64];
    /* +0x0FC */ u32* field_0xfc;
} StrTbl; /* size: 0x100 (lower bound) */

SysStack sys_work_stack;    /* .bss:0x80694CB8 */
/* The loading display at .bss:0x80695320: shown now and last call, the sprite wave's phase and counters, each sprite's
 * angle, timer and position, the sprite quad, its style and caption, and its textures.  The style-6 backdrop reads a
 * third texture slot at +0x148, past the map's extent (the bytes of `hbm_work`).  size: 0x148 */
typedef struct SysLoading {
    /* 0x800D2F94 (0x58): builds the sprite quad's four corners (run by `__sinit_\system_core_cpp`). */
    SysLoading() {
    }


    /* +0x000 */ u8 shown_0x00;
    /* +0x001 */ u8 prev_0x01;
    /* +0x002 */ u8 phase_0x02;   /* the sprite animation phase: 0 rise, 1 hold, 2 fall, 3 hold */
    /* +0x003 */ s8 head_0x03;    /* the last sprite the current phase has started */
    /* +0x004 */ s8 done_0x04;    /* the sprites that finished the current phase */
    /* +0x005 */ u8 pad_0x05;
    /* +0x006 */ s16 frame_0x06;
    /* +0x008 */ u32 angle_0x08[11]; /* each sprite's rotation (rotVecZ units) */
    /* +0x034 */ nw4r::math::VEC3 quad_0x34[4]; /* the sprite quad's corners around its centre */
    /* +0x064 */ s16 timer_0x64[11];
    /* +0x07A */ s16 x_0x7A[11];
    /* +0x090 */ s16 y_0x90[11];
    /* +0x0A6 */ u8 mode_0xA6;
    /* +0x0A7 */ char text_0xA7[0x2B];
    /* +0x0D2 */ u8 pad_0xD2[0x2];
    /* +0x0D4 */ u32 texture_0xD4;  /* the texture file's load address */
    /* +0x0D8 */ SysTask tex_0xD8[2]; /* the display texture and the frame texture */
} SysLoading; /* size: 0x148 */
SysLoading sys_loading;
SysHbmWork hbm_work;    /* .bss:0x80695468 */
u8 str_tbl_work[0x164]; /* .bss:0x806954AC, the message tables get_str_tbl_ptr hands out */

/* One sprite position of the loading display's per-language tables.  size: 0x4 */
typedef struct SysLoadingPos {
    /* +0x0 */ s16 x;
    /* +0x2 */ s16 y;
} SysLoadingPos;


/* One texture coordinate pair of the loading display's tables, in texels.  size: 0x4 */
typedef struct SysLoadingUv {
    /* +0x0 */ s16 u;
    /* +0x2 */ s16 v;
} SysLoadingUv;

/* A screen rectangle the loading display draws: its size, its top-left corner and its depth.  size: 0x14 */
typedef struct SysLoadingRect {
    /* +0x00 */ f32 w;
    /* +0x04 */ f32 h;
    /* +0x08 */ f32 x;
    /* +0x0C */ f32 y;
    /* +0x10 */ f32 z;
} SysLoadingRect;

/* The unit's `.data`, in emission order.  The move-work record counts of each scene kind (9 x 7 halfwords). */
u16 move_work_counts[9][7] = {
    {0x1, 0x12, 0x4, 0x20, 0x80, 0x100, 0x200},
    {0x0, 0x12, 0x4, 0x0, 0x80, 0x100, 0x200},
    {0x0, 0x12, 0x1, 0x0, 0x60, 0x3C, 0x200},
    {0x0, 0x12, 0x4, 0x20, 0x20, 0x3C, 0x200},
    {0x1, 0x12, 0x1, 0x20, 0x80, 0x100, 0x200},
    {0x0, 0x12, 0x8, 0x0, 0x80, 0x100, 0x200},
    {0x0, 0x0, 0x3, 0x0, 0x0, 0x0, 0x0},
    {0x1, 0x12, 0x1, 0x20, 0x80, 0x100, 0x200},
    {0x1, 0x12, 0x2, 0x20, 0x80, 0x100, 0x200},
};
/* The resident texture file and the common texture file. */
char sys_resident_path[0x10] = "00/saveicon.tpl";
char sys_common_tex_path[] = "00/capcom.tpl";
/* The sprite texture cells of languages 0 and 1 (ten sprites). */
SysLoadingUv loading_sprite_uv_short[10] = {
    {0, 2}, {64, 2}, {128, 2}, {192, 2}, {64, 2}, {0, 66}, {64, 66}, {128, 66}, {192, 66}, {0, 130},
};
/* Each sprite's starting angle: the first one starts tilted. */
u16 sys_loading_sprites[12] = {0xF1C7};
/* The sprite texture cells of languages 2 to 5 (up to eleven sprites). */
SysLoadingUv loading_sprite_uv_long[12] = {
    {0, 2}, {64, 2}, {128, 2}, {192, 2}, {0, 66}, {64, 66}, {128, 66}, {192, 66}, {0, 130}, {64, 130}, {128, 130},
};
SysLoadingUv* loading_sprite_uv[6] = {
    loading_sprite_uv_short, loading_sprite_uv_short, loading_sprite_uv_long,
    loading_sprite_uv_long,  loading_sprite_uv_long,  loading_sprite_uv_long,
};
/* The sprite positions of each language. */
SysLoadingPos sys_loading_pos_lang01[10] = {
    {332, 432}, {380, 432}, {422, 432}, {480, 432}, {528, 432}, {566, 432}, {610, 432}, {654, 432}, {694, 432},
    {738, 432},
};
SysLoadingPos sys_loading_pos_lang2[10] = {
    {332, 432}, {380, 432}, {424, 432}, {468, 432}, {512, 432}, {556, 432}, {600, 432}, {644, 432}, {688, 432},
    {732, 432},
};
SysLoadingPos sys_loading_pos_lang3[4] = {
    {596, 432}, {644, 432}, {688, 432}, {732, 432},
};
SysLoadingPos sys_loading_pos_lang4[12] = {
    {288, 432}, {336, 432}, {380, 432}, {424, 432}, {468, 432}, {512, 432}, {556, 432}, {600, 432}, {644, 432},
    {688, 432}, {732, 432},
};
SysLoadingPos sys_loading_pos_lang5[8] = {
    {420, 432}, {468, 432}, {512, 432}, {556, 432}, {600, 432}, {644, 432}, {688, 432}, {732, 432},
};
SysLoadingPos* sys_loading_pos[6] = {
    sys_loading_pos_lang01, sys_loading_pos_lang01, sys_loading_pos_lang2,
    sys_loading_pos_lang3,  sys_loading_pos_lang4,  sys_loading_pos_lang5,
};
/* The caption frame's cells: the three icons and the frame. */
SysLoadingUv loading_frame_uv[4] = {
    {0, 361}, {176, 361}, {88, 361}, {320, 361},
};

/* The unit's `.sdata`: the two stream reserves below the resident file, each language's sprite count and the caption
 * frame's colour. */
s32 stream_reserve_sizes[2] = {0xD5000, 0xC5000};
u8 sys_loading_counts[8] = {10, 10, 10, 4, 11, 8};
u32 loading_frame_color = 0x808080FF;
/* The unit's `.sbss`: the load queue's peak entry count, the pad-disconnect notices shown and the command-table
 * pair (8-byte aligned); `unused_sbss_0x04` fills the 4-byte hole of retail's layout, which no function reads. */
u32 load_queue_peak;
u32 unused_sbss_0x04;
u8 pad_notice_shown;
void* com_data_func[2];

struct _tex_info;

void* work_mem_alloc(u32 size);
u8* get_str_tbl_ptr(void);

/* Forward declarations: the bare `fn_` bodies below call each other, and the map's placeholder
 * names must be visible before the definitions (rule 9's spelling still comes from these exact names). */
extern "C" void load_queue_task(void);
extern "C" void fn_800CE680(void);
extern "C" void dvd_file_info_copy(DVDFileInfo* dst, DVDFileInfo* src);
extern "C" void load_queue_pop(void);
extern "C" void load_req_copy(SysEntry* dst, SysEntry* src);
extern "C" SysEntry* fn_800CE9F0(void);
/* untyped: byte range - the read destination */
extern "C" s32 dvd_read_wait(DVDFileInfo* info, void* buffer, s32 length, s32 offset);
extern "C" void enemy_work_release_all(void);
extern "C" void work_stack_reset(void);
extern "C" void fn_800CFDB0(void);
extern "C" void loading_disp_flag_set(u8 value);
extern "C" void fn_800CEF60(void);
extern "C" void loading_disp_reset(u8 mode);
extern "C" void fn_800D2954(u8 index);
extern "C" void fn_800CF73C(void);
extern "C" void fn_800CF8EC(void);
extern "C" void stream_bounds_arm(void);
extern "C" u32 fn_800CF61C(void* handle);
extern "C" u32 fn_800CE5A8(void);
extern "C" void move_work_kind_alloc(u8 kind, u16 count);
extern "C" void tex_slot_free(s32 index, s32 count);
extern "C" s32 tex_palette_bind(TPLPalette* pal, s32 index);
long load_file(char* path, unsigned long buffer, long size);
s32 TPLtexLoad(void* data, _tex_info* info);
void* work_mem_alloc(u32 size);
void* get_move_work_adrs(u8 index);
extern "C" void fn_800CE610(void);
extern "C" void my_player_no_set(u8 value);
extern "C" u8 GameMode_ck(void);
u8 PlayMode_ck(void);
void all_reset(void);
void system_w_clr(void);

extern "C" void fn_800CFC64(void);
extern "C" void loading_sprite_step(void);
extern "C" void fn_800D2098(f32 s, f32 t);
extern "C" void fn_800D20A8(u32 color);
extern "C" void fn_800D20B4(s16 x, s16 y);
extern "C" void loading_pad_icon_draw(u8 index);
extern "C" void system_nop(void);
extern "C" void tex_coord_gen_set(s32 dst, s32 func, s32 src, u32 mtx);
extern "C" u8 loading_disp_flag_get(void);
u8** get_str_tbl(long index);
extern "C" u32 fn_800CEDBC(void);
extern "C" void hbm_sound_fade_reset(void);
extern "C" u32 hbm_sound_fade_out(void);
extern "C" u32 hbm_sound_fade_in(void);
extern "C" void sound_volume_mute_set(u32 on);
/* Cast views of two foreign callees whose owner declarations differ from the call retail makes: the SE level is passed
 * sign-extended (an `s16` parameter) and the movie test's result is compared whole (an `int` return). */

extern "C" s32 fn_800D02C0(TPLPalette* pal, SysTask* slot);
extern "C" void tsk_start(void* fn, u32 count);
extern "C" void* MEMAllocFromAllocator(void* allocator, u32 size);
extern "C" void MEMFreeToAllocator(void* allocator, void* ptr);
extern "C" void MEMDestroyExpHeap(void* heap);
extern "C" void* MEMCreateExpHeapEx(u32 base, u32 size, u32 align);
extern "C" void MEMInitAllocatorForExpHeap(void* allocator, void* heap, u32 align);
extern "C" u32 MEMGetAllocatableSizeForExpHeapEx(void* handle, u32 mode);
extern "C" u32 player_work_array_get(void);

/* 0x800CE5A8 - the work-heap size the loader hands out (0x84D0). */
extern "C" u32 fn_800CE5A8(void) {
    return 0x84D0;
}

/* 0x800CE5B4 - reset the side table and zero the work heap. */
extern "C" void load_queue_reset(void) {
    memset(&load_queue_work, 0, 0x4C);
    load_queue_work.buf = (SysBuf*)system_w.field_0x948;
    memset(load_queue_work.buf, 0, sizeof(SysBuf));
}

/* 0x800CE610 - keep the work heap, clear the side table and register the stream callback. */
extern "C" void fn_800CE610(void) {
    SysBuf* buf = load_queue_work.buf;

    memset(&load_queue_work, 0, 0x4C);
    load_queue_work.buf = buf;
    memset(buf, 0, sizeof(SysBuf));
    tsk_start((void*)load_queue_task, 0x0F);
}

/* 0x800CE680 - mark the side table live and stamp the first entry. */
extern "C" void fn_800CE680(void) {
    load_queue_work.buf->entries[0].state = 2;
    load_queue_work.state = 3;
}

/* 0x800CE6A0 (0x168): Steps the background loader: opens the head request, reads it asynchronously, and once the
 * read finishes flushes it, runs its callback and drops it from the queue. */
extern "C" void load_queue_task(void) {
    DVDFileInfo info;
    u32 size;
    SysSideTable* table;
    SysEntry* entry;

    table = &load_queue_work;
    entry = table->buf->entries;

    switch (table->state) {
    case 0:
        if (table->count == 0) {
            break;
        }
        table->state = 1;
    case 1:
        if (!DVDOpen(entry->path.text, &info)) {
            for (;;) {
            }
        }
        size = (info.length + 0x1F) & ~0x1F;
        if (entry->size < size) {
            for (;;) {
            }
        }
        table->frames = 0;
        dvd_file_info_copy(&table->file, &info);
        table->state = 2;
        DVDReadAsyncPrio(&table->file, entry->buffer, size, 0, (DVDCallback)fn_800CE680, 2);
    case 2:
        table->frames++;
        break;
    case 3:
        DVDClose(&table->file);
        DCFlushRange(entry->buffer, entry->size);
        if (entry->state == 2) {
            table->frames = 0;
            if (entry->callback != NULL) {
                entry->callback(entry->path.text, entry->buffer, entry->argc, entry->args.arg);
            }
            load_queue_pop();
        }
        load_queue_work.state = load_queue_work.count != 0;
        break;
    }
}

/* 0x800CE808 (0x7C): Copies a DVD file record field by field. */
extern "C" void dvd_file_info_copy(DVDFileInfo* dst, DVDFileInfo* src) {
    *dst = *src;
}

/* 0x800CE884 (0x9C): Drops the head request: shifts the queue down one entry and clears the freed tail. */
extern "C" void load_queue_pop(void) {
    SysSideTable* table = &load_queue_work;
    SysEntry* entry = table->buf->entries;
    s32 i;

    if (table->count != 0) {
        if (table->count != 1) {
            for (i = 0; i < table->count - 1; i++, entry++) {
                load_req_copy(entry, entry + 1);
            }
        }
        memset(entry, 0, sizeof(SysEntry));
        table->count--;
    }
}

/* 0x800CE920 (0xD0): Copies a load request field by field. */
extern "C" void load_req_copy(SysEntry* dst, SysEntry* src) {
    dst->size = src->size;
    dst->buffer = src->buffer;
    dst->path = src->path;
    dst->callback = src->callback;
    dst->argc = src->argc;
    dst->args = src->args;
    dst->state = src->state;
}

/* 0x800CE9F0 - hand out the next side-table entry. */
extern "C" SysEntry* fn_800CE9F0(void) {
    SysBuf* buf = load_queue_work.buf;
    s32 n = load_queue_work.count;
    SysEntry* entry;

    if (n >= 0x63) {
        return 0;
    }
    entry = &buf->entries[n];
    load_queue_work.count = n + 1;
    if (load_queue_peak < (u32)(n + 1)) {
        load_queue_peak = n + 1;
    }
    return entry;
}

/* 0x800CEA34 (0x7C): Whether the background loader is busy; while it reads, copies the file's path and the frames
 * it has taken. */
BOOL file_loading_ck(char* path, long* frames) {
    if (load_queue_work.state == 0) {
        return FALSE;
    }
    if (load_queue_work.state == 2) {
        if (path != NULL) {
            strcpy(path, load_queue_work.buf->entries[0].path.text);
        }
        if (frames != NULL) {
            *frames = load_queue_work.frames;
        }
    }
    return TRUE;
}

/* 0x800CEAB0 (0x1B4): Queues a background load of `path` into `buffer` (`size` bytes) with the completion callback
 * and up to 16 of its arguments; 0 when the request is invalid or the queue is full. */
BOOL load_file_req(char* path, unsigned long buffer, long size, unsigned long callback, long argc,
                   unsigned long* args) {
    SysEntry* entry;
    s32 i;

    if (*path == 0) {
        return FALSE;
    }
    if (size <= 0) {
        return FALSE;
    }
    if (buffer == 0) {
        return FALSE;
    }
    if ((s32)strlen(path) >= 0x100) {
        return FALSE;
    }
    entry = fn_800CE9F0();
    if (entry == NULL) {
        return FALSE;
    }
    strcpy(entry->path.text, path);
    entry->state = 1;
    entry->buffer = (void*)buffer;
    entry->size = size;
    entry->callback = (SysLoadCallback)callback;
    if (argc > 16) {
        argc = 16;
    }
    entry->argc = argc;
    if (args != NULL) {
        for (i = 0; i < argc; i++) {
            entry->args.arg[i] = *args++;
        }
    }
    return TRUE;
}

/* 0x800CEC64 (0xAC): Loads `path` into `buffer` at once (the buffer must hold the 32-byte-rounded file); returns the
 * bytes read, 0 on failure. */
long load_file(char* path, unsigned long buffer, long size) {
    DVDFileInfo info;
    u32 length;

    movie_drive_wait(NULL);
    if (!DVDOpen(path, &info)) {
        return 0;
    }
    length = (info.length + 0x1F) & ~0x1F;
    if ((u32)size < length) {
        return 0;
    }
    size = dvd_read_wait(&info, (void*)buffer, length, 0);
    DVDClose(&info);
    DCFlushRange((void*)buffer, size);
    return size;
}

/* 0x800CED10 (0xAC): Loads `path` into `buffer` at once, as `load_file` does; returns the bytes read, 0 on failure. */
/* untyped: byte range - the load destination */
extern "C" s32 load_file_direct(char* path, void* buffer, u32 size) {
    DVDFileInfo info;
    u32 length;

    movie_drive_wait(NULL);
    if (!DVDOpen(path, &info)) {
        return 0;
    }
    length = (info.length + 0x1F) & ~0x1F;
    if (size < length) {
        return 0;
    }
    size = dvd_read_wait(&info, buffer, length, 0);
    DVDClose(&info);
    DCFlushRange(buffer, size);
    return size;
}

/* 0x800CEDBC - whether the side table's entry list is empty. */
extern "C" u32 fn_800CEDBC(void) {
    return load_queue_work.count == 0;
}

/* 0x800CEDD4 (0x58): Reads `length` bytes of an open file at `offset` and waits for it; returns the bytes read
 * (the file's length when shorter). */
/* untyped: byte range - the read destination */
extern "C" s32 dvd_read_wait(DVDFileInfo* info, void* buffer, s32 length, s32 offset) {
    s32 read;

    DVDReadAsyncPrio(info, buffer, length, offset, NULL, 2);
    movie_drive_wait(info);
    read = info->length;
    if (read > length) {
        read = length;
    }
    return read;
}

/* 0x800CEE2C (0x48): Opens `path` into `info` once the drive is idle. */
extern "C" BOOL dvd_open_wait(const char* path, DVDFileInfo* info) {
    movie_drive_wait(NULL);
    return DVDOpen(path, info);
}

/* 0x800CEE74 (0x14): Forwards to the command table's first entry, which writes the monster's size value in `out`. */
extern "C" void monster_size_value_get(u8 monster, u16 size, f32* out) {
    ((ComDataFunc)com_data_func[0])(monster, size, out);
}

/* 0x800CEE88 (0x14): Forwards to the command table's second entry, which hands back the monster's crown sizes. */
extern "C" void monster_size_table_get(u8 monster, const u16** out) {
    ((ComDataFunc1)com_data_func[1])(monster, out);
}

/* 0x800CEE9C - seed the four random-ring cells with one value. */
extern "C" void rand_ring_seed(u8 value) {
    system_w.field_0x18[0] = value;
    system_w.field_0x18[1] = value;
    system_w.field_0x18[2] = value;
    system_w.field_0x18[3] = value;
}

/* 0x800CEEBC - draw the next ring value and store it back. */
u16 ran_suu(long index) {
    u32 v = system_w.field_0x18[index];

    if (v == 0) {
        v = 1;
    }
    v = (v * 0xB0) % 0xFF53;
    system_w.field_0x18[index] = (u16)v;
    return (u16)v;
}

/* 0x800CEF18 - the ring's value transform (0 -> 1, then the 0xB0 over 0xAD mix). */
extern "C" u16 rand_lcg_step(u16 value) {
    u32 v = value;

    if (v == 0) {
        v = 1;
    }
    return (u16)((v * 0xB0) % 0xFF53);
}

/* 0x800CEF60 - clear the 0x4A8-byte command record. */
extern "C" void fn_800CEF60(void) {
    memset(&ainpc_w, 0, 0x4A8);
}

/* 0x800CEF74 - clear the mode/loading flags the reset path owns. */
void system_w_clr(void) {
    system_w.field_0x7d5 = 0;
    system_w.field_0x05 = 0;
    system_w.field_0x30 = 0;
    system_w.field_0x866 = 0;
    system_w.field_0x884 = 0;
    system_w.field_0x877 = 0;
}

/* 0x800CEF9C (0xC0): Resets every game system (primitives, sounds, effects, enemies, the player, camera, light,
 * filters, the loader and the network work, fade, user data and pads) and the system flags. */
void all_reset(void) {
    GXColorWord color;

    prim_init_all();
    sound_free_lists_reset();
    eft_res_release_all();
    effect_layer_reset();
    eft_res_pool_reset();
    em_model_pool_reset();
    player_control_release();
    em_prog_support_reset();
    camera_work_init();
    light_work_reset();
    light_init();
    filter_reset();
    fn_800CEF60();
    enemy_work_release_all();
    work_stack_reset();
    nwWorkInitialize();
    color.word = 0;
    system_clear_color_set(&color.color);
    fade_reset(0);
    filter_flag_clear();
    subTransReset();
    system_w.field_0x2a = 0;
    system_w.field_0x7c8 = 0;
    system_w.field_0x7c9 = 0;
    system_w.field_0x7ca = 0;
    system_w.field_0x7cb = 0;
    system_w.field_0x7cc = 0;
    system_w.field_0x7cd = 0;
    system_w.field_0x877 = 0;
    pad_connect_reset();
    draw_shape_reset();
    fn_800CFDB0();
    snd_bank_loader_reset();
    pad_motor_stop_all();
}

/* 0x800CF05C (0x94): Resets the quest-side systems (network work, primitives, sounds, effects, camera, light,
 * filters, fade) and the player number. */
extern "C" void quest_system_reset(void) {
    GXColorWord color;

    nwWorkInitialize();
    prim_init_all();
    sound_free_lists_reset();
    eft_res_pool_reset();
    camera_work_init();
    light_init();
    filter_reset();
    fn_800CEF60();
    color.word = 0;
    system_clear_color_set(&color.color);
    fade_reset(0);
    filter_flag_clear();
    subTransReset();
    system_w.field_0x2a = 0;
    system_w.field_0x7c8 = 0;
    system_w.field_0x7c9 = 0;
    system_w.field_0x7ca = 0;
    system_w.field_0x7cb = 0;
    system_w.field_0x7cc = 0;
    system_w.field_0x7cd = 0;
    pad_connect_reset();
    my_player_no_set(0);
}

/* 0x800CF0F0 (0x64): Stops the sound, releases both stage area slots and resets everything back to the title. */
extern "C" void game_reset_to_title(void) {
    s32 i;

    sound_frame_entry();
    bgm_stop_all();
    pad_motor_stop_all();
    for (i = 0; i < 2; i++) {
        stage_area_slot_release(i);
    }
    system_w_clr();
    all_reset();
    task_slot_table_clear();
    fn_800CE610();
    arena_task_start();
    loading_disp_flag_set(0);
}

/* 0x800CF154 (0x60): Stops the sound, releases both stage area slots and resets the whole system and the loader. */
extern "C" void system_full_reset(void) {
    s32 i;

    sound_frame_entry();
    bgm_stop_all();
    pad_motor_stop_all();
    for (i = 0; i < 2; i++) {
        stage_area_slot_release(i);
    }
    system_w_clr();
    all_reset();
    task_slot_table_clear();
    fn_800CE610();
    loading_disp_flag_set(0);
}

/* 0x800CF1B4 (0x54): Stops the sound, releases both stage area slots and resets the scene's systems. */
extern "C" void system_scene_reset(void) {
    s32 i;

    sound_frame_entry();
    bgm_stop_all();
    pad_motor_stop_all();
    for (i = 0; i < 2; i++) {
        stage_area_slot_release(i);
    }
    all_reset();
    loading_disp_flag_set(0);
}

/* 0x800CF208 - the current game mode. */
extern "C" u8 GameMode_ck(void) {
    return system_w.game_mode;
}

/* 0x800CF218 - the current play mode. */
u8 PlayMode_ck(void) {
    return system_w.play_mode;
}

/* 0x800CF228 - the loading-screen mode byte. */
extern "C" __declspec(export) u8 fn_800CF228(void) {
    return system_w.field_0x29;
}

/* 0x800CF238 - set the game mode, bounded. */
void GameMode_set(u8 mode) {
    if (mode < 4) {
        system_w.game_mode = mode;
    }
}

/* 0x800CF254 - set the play mode, bounded. */
void PlayMode_set(u8 mode) {
    if (mode < 7) {
        system_w.play_mode = mode;
    }
}

/* 0x800CF270 - store the loading-screen mode byte. */
extern "C" __declspec(export) void fn_800CF270(u8 value) {
    system_w.field_0x29 = value;
}

/* 0x800CF280 (0x44): Whether the quest move work is in its state 1. */
extern "C" u32 move_work_state_ck(void) {
    SysQuestMove* quest = (SysQuestMove*)get_move_work_adrs(0);

    if (quest == NULL) {
        return 0;
    }
    return quest->state_0x113 == 1;
}

/* 0x800CF2C4 (0xC0): Ends the current move: in a quest it raises the sub-state (state 1) or the result (state 7)
 * with its menu and BGM; in the lobby it marks the exit and counts it. */
extern "C" void ef_move_state_dispatch(u8 mode) {
    u8 game = GameMode_ck();
    SysQuestMove* quest;

    PlayMode_ck();
    switch (game) {
    case 1:
        if (move_work_state_ck() == 1) {
            quest_move_sub_state_4_set(mode);
            break;
        }
        quest = (SysQuestMove*)get_move_work_adrs(0);
        if (quest != NULL) {
            PlayMode_ck();
            quest->result_0x0FA = 7;
            menu_item_close();
            snd_quest_result_bgm_set();
        }
        break;
    case 2:
        get_now_mapno();
        lobby_w.field_0x0B0 = 1;
        system_w.field_0x7ce++;
        break;
    }
}

/* 0x800CF384 - the small mode bytes the reset path and the loader toggle. */
extern "C" u8 my_player_no(void) {
    return system_w.field_0x27;
}

extern "C" void my_player_no_set(u8 value) {
    system_w.field_0x27 = value;
}

extern "C" __declspec(export) u8 fn_800CF3A4(void) {
    return system_w.field_0x26;
}

extern "C" __declspec(export) void fn_800CF3B4(u8 value) {
    system_w.field_0x26 = value;
}

extern "C" s8 player_count_get(void) {
    return system_w.field_0x28;
}

extern "C" void player_count_set(s8 value) {
    system_w.field_0x28 = value;
}

/* 0x800CF3E4 (0x238): Lays the game's memory out: the resident blocks from MEM2 0x90048000 (user data, font,
 * loader work, the fixed work areas and the primitive pool), the arena regions, then clears them and builds the
 * work heap. */
extern "C" void memory_layout_init(void) {
    u32 sizes[11];
    u32* size = sizes;
    u32 addr;
    u32 base;
    SystemWork* sw = &system_w;

    addr = 0x90048000;
    *size++ = 0;
    sw->layout_0x940 = addr;
    addr += (*size++ = face_buf_size_get()) * 2;
    sw->layout_0x944 = addr;
    addr += (*size++ = font_buffer_size_get());
    sw->field_0x948 = (void*)addr;
    addr += (*size++ = fn_800CE5A8());
    sw->layout_0x94c = addr;
    addr += (*size++ = 0x29088);
    base = ((addr - 0x90048000 + 0x1F) & ~0x1F) + 0x90048000;
    sw->layout_0x950 = base;
    *size++ = 0x14000;
    sw->layout_0x954 = base + 0x14000;
    *size++ = 0x29670;
    sw->layout_0x958 = base + 0x14000 + 0x29670;
    *size++ = 0x97C0;
    sw->layout_0x95c = base + 0x14000 + 0x29670 + 0x97C0;
    base += 0x14000 + 0x29670 + 0x97C0 + 0x6000;
    *size++ = 0x6000;
    sw->layout_0x960 = base;
    base += (*size++ = 0xC4B0);
    sw->layout_0x968 = base;
    *size++ = 0xEA00;
    prim_rec_pool[0] = base;
    prim_rec_pool[1] = base + 0x1A00;
    sw->field_0x70 = 0x300000;
    sw->field_0x6c = 0x90348000;
    sw->field_0x74 = 0;
    sw->field_0x50 = 0x380000;
    sw->field_0x4c = 0x907C8000;
    sw->field_0x5c = 0x400000;
    sw->field_0x58 = 0x90B48000;
    sw->field_0x7c = 0x01B59C00;
    sw->field_0x78 = 0x90F48000;
    sw->stream_area_0x44 = 0x90348000;
    sw->stream_area_size_0x48 = 0x025D9C00;
    sw->field_0x64 = 0x1C0000;
    sw->field_0x60 = 0x90148000;
    sw->mem1_size_0x84 = 0x280000;
    sw->mem1_0x80 = 0x80FF6600;
    sw->arena_0x3c = 0x90148000;
    sw->arena_size_0x40 = 0x800000;
    memset((void*)sw->field_0x4c, 0, sw->field_0x50);
    memset((void*)sw->field_0x60, 0, sw->field_0x64);
    memset((void*)sw->field_0x6c, 0, sw->field_0x70);
    memset((void*)sw->mem1_0x80, 0, sw->mem1_size_0x84);
    sw->field_0x54 = 0;
    sw->field_0x90 = MEMCreateExpHeapEx(sw->field_0x60, sw->field_0x64, 4);
    MEMInitAllocatorForExpHeap(&sw->mem_allocator, sw->field_0x90, 0x20);
    sw->field_0x68 = fn_800CF61C(sw->field_0x90);
    nw_resource_init();
    pad_module_init();
    stream_bounds_arm();
}

/* 0x800CF61C - the stream handle's read-size report. */
extern "C" u32 fn_800CF61C(void* handle) {
    return MEMGetAllocatableSizeForExpHeapEx(handle, 4);
}

/* 0x800CF624 - reset the loaded-byte counter. */
extern "C" void system_work_mem_reset(void) {
    system_w.field_0x74 = 0;
}

/* 0x800CF638 - bytes loaded plus the streaming offset. */
extern "C" u32 system_work_mem_ptr_get(void) {
    return system_w.field_0x6c + system_w.field_0x74;
}

/* 0x800CF650 - the remaining byte count. */
extern "C" u32 system_work_mem_free_get(void) {
    return system_w.field_0x70 - system_w.field_0x74;
}

/* 0x800CF668 - advance the loaded-byte counter if it fits. */
extern "C" __declspec(export) u32 fn_800CF668(u32 delta) {
    u32 total = system_w.field_0x74 + delta;

    if (total > system_w.field_0x70) {
        return 0;
    }
    system_w.field_0x74 = total;
    return 1;
}

/* Swaps a big-endian word of an archive header. */
static inline u32 sys_swap32(s32 v) {
    return ((u32)v >> 24) | ((v & 0xFF0000) >> 8) | (((v & 0xFF) << 24) | ((v & 0xFF00) << 8));
}

/* 0x800CF698 (0x30): Returns an archive's entry count (stored big-endian). */
extern "C" u32 pack_entry_count(SysArchive* arc) {
    return sys_swap32(arc->count);
}

/* 0x800CF6C8 (0x3C): Returns the address of an archive's entry `index`. */
extern "C" u8* pack_entry_data(SysArchive* arc, s32 index) {
    return (u8*)arc + sys_swap32(arc->entries[index].offset);
}

/* 0x800CF704 (0x38): Returns the size of an archive's entry `index`. */
extern "C" __declspec(export) u32 pack_entry_size(SysArchive* arc, s32 index) {
    return sys_swap32(arc->entries[index].size);
}

/* 0x800CF73C - rebuild the work heap. */
extern "C" void fn_800CF73C(void) {
    SystemWork* sw = &system_w;
    if (sw->field_0x90) {
        MEMDestroyExpHeap(sw->field_0x90);
    }
    sw->field_0x90 = MEMCreateExpHeapEx(sw->field_0x60, sw->field_0x64, 4);
    MEMInitAllocatorForExpHeap(&sw->mem_allocator, sw->field_0x90, 0x20);
    sw->field_0x68 = fn_800CF61C(sw->field_0x90);
}

/* 0x800CF7A8 - aligned work-heap allocation. */
void* work_mem_alloc(u32 size) {
    SystemWork* sw = &system_w;
    void* p;

    if (size == 0) {
        return 0;
    }
    p = MEMAllocFromAllocator(&sw->mem_allocator, (size + 0x1F) & ~0x1F);
    sw->field_0x68 = fn_800CF61C(sw->field_0x90);
    return p;
}

/* 0x800CF814 - release a work-heap block. */
void work_mem_free(void* ptr) {
    MEMFreeToAllocator(&system_w.mem_allocator, ptr);
    system_w.field_0x68 = fn_800CF61C(system_w.field_0x90);
}

/* 0x800CF858 (0x94): Releases every enemy work record and the move work, rebuilds the work heap and resets the player
 * collision. */
extern "C" void enemy_work_release_all(void) {
    SystemWork* sys;
    s32 i;
    _ENEMY_WORK* work;
    u16 max;

    sys = &system_w;
    work = (_ENEMY_WORK*)get_move_work_adrs(3);
    max = get_move_work_max(3);

    for (i = 0; i < max; i++, work++) {
        if (work != NULL) {
            enemy_work_release(work);
        }
    }
    sys->field_0xa4 = NULL;
    fn_800CF73C();
    pl_coll_table_clear();
}

/* 0x800CF8EC - lazily build the move-work record. */
extern "C" void fn_800CF8EC(void) {
    SystemWork* sw = &system_w;
    if (sw->field_0xa4 == 0) {
        sw->field_0xa4 = (MoveWork*)work_mem_alloc(0x2C);
    }
    if (sw->field_0xa4) {
        memset(sw->field_0xa4, 0, 0x2C);
    }
}

/* 0x800CF948 (0x148): Allocates move work `kind` for `count` records (kind 2 is the player array) and records it. */
extern "C" void move_work_kind_alloc(u8 kind, u16 count) {
    SystemWork* sw = &system_w;
    u32 size;
    void* records;

    if (sw->field_0xa4 == NULL) {
        return;
    }
    if (kind >= 7) {
        return;
    }
    if (count == 0) {
        return;
    }
    switch (kind) {
    case 0:
        size = count * 0x22E8;
        break;
    case 1:
        size = count * 0x24;
        break;
    case 2:
        records = (void*)player_work_array_get();
        sw->field_0xa4->max[kind] = count;
        sw->field_0xa4->addr[kind] = records;
        return;
    case 3:
        size = count * 0xB18;
        break;
    case 4:
        size = count * 0x48;
        break;
    case 5:
        size = count * 0x168;
        break;
    case 6:
        size = count * 0x41;
        break;
    default:
        return;
    }
    records = work_mem_alloc(size);
    if (records != NULL) {
        sw->field_0xa4->max[kind] = count;
        sw->field_0xa4->addr[kind] = records;
        memset(records, 0, size);
    }
}

/* 0x800CFA90 - the move-work pointer for one slot. */
void* get_move_work_adrs(u8 index) {
    if (system_w.field_0xa4 == 0) {
        return 0;
    }
    if (index >= 7) {
        return 0;
    }
    return system_w.field_0xa4->addr[index];
}

/* 0x800CFAD0 - the move-work maximum for one slot. */
u32 get_move_work_max(u8 index) {
    if (system_w.field_0xa4 == 0) {
        return 0;
    }
    if (index >= 7) {
        return 0;
    }
    return system_w.field_0xa4->max[index];
}

/* 0x800CFB0C - store the move-work maximum for one slot. */
void set_move_work_max(u8 index, long value) {
    u16 v = value;

    system_w.field_0xa4->max[index] = v;
}

/* 0x800CFB2C (0x74): Builds the move work of scene kind `kind` (one record count per move-work kind). */
void create_move_work(long kind) {
    u16* counts;
    s32 i;

    if (kind >= 9) {
        return;
    }
    fn_800CF8EC();
    counts = move_work_counts[kind];
    for (i = 0; i < 7; i++, counts++) {
        if (*counts != 0) {
            move_work_kind_alloc(i, *counts);
        }
    }
}

/* 0x800CFBA0 - reset the stream record and stamp its top byte. */
#pragma dont_inline on
extern "C" void system_clear_color_set(const GXColor* color) {
    system_w.clear_color.color = *color;
    system_w.clear_color.color.a = 0xFF;
}
#pragma dont_inline reset

/* 0x800CFBE0 - the stream record's word. */
extern "C" __declspec(export) u32 fn_800CFBE0(void) {
    return system_w.clear_color.word;
}

/* 0x800CFBF0 (0x74): Loads the resident file into the top 0xA900 bytes of the +0x4C region and binds it. */
extern "C" void resident_file_load(void) {
    u32 file = system_w.field_0x880 = system_w.field_0x4c + system_w.field_0x50 - 0xA900;

    load_file(sys_resident_path, file, 0xA900);
    tex_slot_free(0, 5);
    tex_palette_bind((TPLPalette*)file, 0);
}

/* 0x800CFC64 (0x9C): Arms the two stream bounds below the resident file, frees texture slots 5..6 and 8, and loads
 * the common texture file into slot 8. */
extern "C" void fn_800CFC64(void) {
    SystemWork* sw = &system_w;
    u32 end = sw->field_0x4c + sw->field_0x50;

    end -= 0xA900;
    end -= stream_reserve_sizes[0];
    sw->field_0x878 = end;
    end -= stream_reserve_sizes[1];
    sw->field_0x87c = end;
    tex_slot_free(5, 2);
    tex_slot_free(8, 1);
    load_file(sys_common_tex_path, 0x90348000, 0x322C0);
    tex_palette_bind((TPLPalette*)0x90348000, 8);
}

/* 0x800CFD00 - arm the two stream bounds. */
extern "C" void fn_800CFD00(void) {
    SystemWork* sw = &system_w;
    u32 end;

    end = sw->field_0x4c;
    sw->field_0x878 = end;
    end += stream_reserve_sizes[0];
    sw->field_0x87c = end;
}

/* 0x800CFD20 - pick the stream arm path by the +0x22 mode byte. */
extern "C" void stream_bounds_arm(void) {
    if (system_w.field_0x22 >= 2) {
        fn_800CFC64();
    } else {
        fn_800CFD00();
    }
}

/* 0x800CFD3C (0x74): Clears the stream ring and spans it over the +0x4C region. */
extern "C" void stream_ring_reset(void) {
    u32 size;
    u32 head;

    memset(&sys_work_stack, 0, 0x664);
    sys_work_stack.head = head = system_w.field_0x4c;
    sys_work_stack.size = size = system_w.field_0x50;
    sys_work_stack.field_0x08 = head;
    sys_work_stack.cur_0x0C = head;
    sys_work_stack.used_0x10 = 0;
    sys_work_stack.top_0x18 = sys_work_stack.end_0x14 = head + size;
    sys_work_stack.used_top_0x1C = 0;
}

/* 0x800CFDB0 - rewind the counter ring. */
extern "C" void fn_800CFDB0(void) {
    sys_work_stack.field_0x08 = sys_work_stack.head;
    sys_work_stack.cur_0x0C = sys_work_stack.head;
    sys_work_stack.used_0x10 = 0;
}

/* 0x800CFDD0 (0x108): Takes `size` bytes of the work stack: from the bottom (recorded under `name`, at most 64
 * blocks) or, with `top`, from the top; 0 when it does not fit. */
extern "C" u32 work_stack_alloc(u32 size, u8 top, char* name) {
    u32 addr;
    SysStack* stack;
    u32 end;
    u8 n;

    stack = &sys_work_stack;
    if (top == 0) {
        n = stack->count_0x20;
        if (n >= 64) {
            return 0;
        }
        addr = stack->cur_0x0C;
        end = addr + size;
        if (end > stack->top_0x18) {
            return 0;
        }
        stack->used_0x10 += size;
        stack->cur_0x0C = end;
        stack->live_0x21[n] = 1;
        stack->addr_0x64[stack->count_0x20] = addr;
        stack->size_0x164[stack->count_0x20] = size;
        strcpy(stack->name_0x264[stack->count_0x20].text, name);
        stack->count_0x20++;
        return addr;
    }
    if (stack->top_0x18 - size < stack->cur_0x0C) {
        return 0;
    }
    stack->used_top_0x1C += size;
    return stack->top_0x18 += size;
}

/* 0x800CFED8 (0x88): Returns the index of the live work-stack block named `name`, -1 when none. */
extern "C" s32 work_stack_find(char* name) {
    SysStackName* entry;
    s32 count;
    SysStack* stack;
    s32 i;

    stack = &sys_work_stack;
    i = 0;
    entry = stack->name_0x264;
    count = stack->count_0x20;
    for (; i < count; entry++, i++) {
        if (stack->live_0x21[i] != 0 && strcmp(entry->text, name) == 0) {
            return i;
        }
    }
    return -1;
}

/* 0x800CFF60 (0xAC): Frees work-stack block `index` when it is the last one; 1 when it was. */
extern "C" s32 work_stack_free_index(s32 index) {
    SysStack* stack = &sys_work_stack;
    u8 last;

    if (stack->live_0x21[index] == 0) {
        return 0;
    }
    if (stack->count_0x20 - 1 != index) {
        return 0;
    }
    last = --stack->count_0x20;
    stack->used_0x10 -= stack->size_0x164[last];
    stack->cur_0x0C -= stack->size_0x164[last];
    stack->live_0x21[last] = 0;
    stack->addr_0x64[stack->count_0x20] = 0;
    stack->size_0x164[stack->count_0x20] = 0;
    stack->name_0x264[stack->count_0x20].text[0] = 0;
    return 1;
}

/* 0x800D000C (0xE0): Frees the work-stack block at `addr` when it is the last one; 1 when it was. */
extern "C" s32 work_stack_free(u32 addr) {
    SysStack* stack = &sys_work_stack;
    s32 i;
    u8 last;

    for (i = 0; i < stack->count_0x20; i++) {
        if (stack->live_0x21[i] != 0 && addr == stack->addr_0x64[i]) {
            if (i == stack->count_0x20 - 1) {
                last = --stack->count_0x20;
                stack->used_0x10 -= stack->size_0x164[last];
                stack->cur_0x0C -= stack->size_0x164[last];
                stack->live_0x21[last] = 0;
                stack->addr_0x64[stack->count_0x20] = 0;
                stack->size_0x164[stack->count_0x20] = 0;
                stack->name_0x264[stack->count_0x20].text[0] = 0;
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

/* 0x800D00EC (0x24): Resets the work stack and rebuilds the resident blocks. */
extern "C" void work_stack_reset(void) {
    stream_ring_reset();
    fn_800CFC64();
}

/* Builds texture slot `slot` from palette entry `id` (its image parameters and the GX object). */
static inline void sys_tex_slot_init(SysTask* slot, TPLPalette* pal, u32 id, u32 filter) {
    TPLDescriptor* desc = TPLGet(pal, id);

    slot->field_0x24 = (u32)desc->textureHeader->data;
    slot->width_0x28 = desc->textureHeader->width;
    slot->height_0x2A = desc->textureHeader->height;
    slot->format_0x2C = desc->textureHeader->format;
    slot->wrap_s_0x30 = desc->textureHeader->wrapS;
    slot->wrap_t_0x34 = desc->textureHeader->wrapT;
    GXInitTexObj((GXTexObj*)slot->body, (void*)slot->field_0x24, slot->width_0x28, slot->height_0x2A,
                 slot->format_0x2C, slot->wrap_s_0x30, slot->wrap_t_0x34, 0);
    GXInitTexObjLOD((GXTexObj*)slot->body, filter, filter, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    slot->active = 1;
}

/* 0x800D0110 (0x1B0): Binds palette `pal` and builds its textures into the free slots from `index` (the special
 * slots 0xFD..0xFF take one; slot 5's third texture goes to slot 11), linear-filtered; returns the count built. */
extern "C" s32 tex_palette_bind(TPLPalette* pal, s32 index) {
    s32 i;
    s32 built;
    SystemWork* sw;
    SysTask* slot;

    sw = &system_w;
    TPLBind(pal);
    built = 0;
    switch (index) {
    case 0xFF:
        slot = &sw->tex_0x96c[0];
        break;
    case 0xFE:
        slot = &sw->tex_0x96c[1];
        break;
    case 0xFD:
        slot = &sw->tex_0x96c[2];
        break;
    default:
        if (index >= 0x20) {
            return 0;
        }
        slot = &sw->tasks[index];
        break;
    }
    for (i = 0; i < pal->numDescriptors; i++, slot++) {
        if ((u32)(index - 0xFD) > 2) {
            if (index + i >= 0x20) {
                break;
            }
            if (slot->active != 0) {
                continue;
            }
        } else {
            if (slot->active != 0) {
                break;
            }
        }
        if (index == 5 && i == 2) {
            slot = &sw->tasks[11];
        }
        sys_tex_slot_init(slot, pal, i, 1);
        built++;
        if (index == 0xFF) {
            break;
        }
    }
    return built;
}

/* 0x800D02C0 (0x108): Binds palette `pal` and builds every texture into the slots from `slot`; returns the count. */
extern "C" s32 fn_800D02C0(TPLPalette* pal, SysTask* slot) {
    u32 i;
    s32 built;

    TPLBind(pal);
    built = 0;
    for (i = 0; i < pal->numDescriptors; i++, slot++) {
        sys_tex_slot_init(slot, pal, i, 1);
        built++;
    }
    return built;
}

/* 0x800D03C8 (0x1A0): As `tex_palette_bind` with the special slots 0xFE/0xFF only, point-filtered. */
extern "C" __declspec(export) s32 tex_palette_bind_point(TPLPalette* pal, s32 index) {
    s32 i;
    s32 built;
    SystemWork* sw;
    SysTask* slot;

    sw = &system_w;
    TPLBind(pal);
    built = 0;
    if (index == 0xFF) {
        slot = &sw->tex_0x96c[0];
    } else if (index == 0xFE) {
        slot = &sw->tex_0x96c[1];
    } else {
        if (index >= 0x20) {
            return 0;
        }
        slot = &sw->tasks[index];
    }
    for (i = 0; i < pal->numDescriptors; i++, slot++) {
        if (index != 0xFF && index != 0xFE) {
            if (index + i >= 0x20) {
                break;
            }
            if (slot->active != 0) {
                continue;
            }
        } else {
            if (slot->active != 0) {
                break;
            }
        }
        if (index == 5 && i == 2) {
            slot = &sw->tasks[11];
        }
        sys_tex_slot_init(slot, pal, i, 0);
        built++;
        if (index == 0xFF) {
            break;
        }
    }
    return built;
}

/* 0x800D0568/0x800D05A4/0x800D05DC - the task table accessors. */
extern "C" u8* sys_tex_obj_get(s32 index) {
    SystemWork* sw = &system_w;

    if (index >= 0x20) {
        return 0;
    }
    if (sw->tasks[index].active == 0) {
        return 0;
    }
    return sw->tasks[index].body;
}

extern "C" SysTask* sys_tex_info_get(s32 index) {
    SystemWork* sw = &system_w;

    if (index >= 0x20) {
        return 0;
    }
    if (sw->tasks[index].active == 0) {
        return 0;
    }
    return &sw->tasks[index];
}

/* 0x800D05DC - the task's +0x24 word, or NULL. */
extern "C" u32 sys_tex_image_get(s32 index) {
    SystemWork* sw = &system_w;

    if (index >= 0x20) {
        return 0;
    }
    if (sw->tasks[index].active == 0) {
        return 0;
    }
    return sw->tasks[index].field_0x24;
}

/* 0x800D0618 (0xA0): Frees `count` texture slots from `index`. */
extern "C" void tex_slot_free(s32 index, s32 count) {
    SystemWork* sw = &system_w;
    SysTask* slot;
    s32 i;

    if (index >= 0x20) {
        return;
    }
    slot = &sw->tasks[index];
    for (i = 0; i < count; i++, slot++) {
        if (index + i >= 0x20) {
            break;
        }
        if (slot->active != 0) {
            memset(slot, 0, sizeof(SysTask));
        }
    }
}

/* 0x800D06B8 - TPL texture load entry. */
s32 TPLtexLoad(void* data, _tex_info* info) {
    if (data == 0) {
        return -1;
    }
    return fn_800D02C0((TPLPalette*)data, info);
}

/* 0x800D06D0/0x800D06E0 - the loading-display flag. */
extern "C" void loading_disp_flag_set(u8 value) {
    system_w.field_0x867 = value;
}

extern "C" u8 loading_disp_flag_get(void) {
    return system_w.field_0x867;
}

/* 0x800D06F0 - raise both loader flags. */
extern "C" void quest_npc_flags_set(void) {
    system_w.field_0x7cc = 1;
    system_w.field_0x7cd = 1;
}

/* 0x800D0708 - whether the +0x7D3 flag is exactly 1. */
extern "C" u32 game_ready_ck(void) {
    return system_w.field_0x7d3 == 1;
}

/* 0x800D0724/0x800D0734/0x800D0744/0x800D0754 - the texture-load flags. */
extern "C" u8 system_lobby_flag_get(void) {
    return system_w.field_0x877;
}

extern "C" void system_lobby_flag_set(u8 value) {
    system_w.field_0x877 = value;
}

extern "C" u8 system_lobby_room_get(void) {
    return system_w.field_0x886;
}

extern "C" void system_weapon_class_set(u8 value) {
    system_w.field_0x886 = value;
}

/* 0x800D0764 (0x21C): Resets the loading display to style `mode`: its sprites and their positions for the current
 * language, the spinner quad, and (except in style 6) loads its texture file. */
extern "C" void loading_disp_reset(u8 mode) {
    SysLoading* disp = &sys_loading;
    s32 i;
    char path[0x80];
    f32 half;

    disp->shown_0x00 = 0;
    disp->prev_0x01 = 0;
    disp->phase_0x02 = 0;
    disp->head_0x03 = 0;
    disp->frame_0x06 = 1;
    disp->done_0x04 = 0;
    disp->mode_0xA6 = mode;
    disp->text_0xA7[0] = 0;
    for (i = 0; i < sys_loading_counts[system_w.field_0x09]; i++) {
        disp->angle_0x08[i] = sys_loading_sprites[i];
        disp->x_0x7A[i] = sys_loading_pos[system_w.field_0x09][i].x;
        disp->y_0x90[i] = sys_loading_pos[system_w.field_0x09][i].y;
        disp->timer_0x64[i] = 0;
    }
    half = 32.0f;
    disp->quad_0x34[0].x = -half;
    disp->quad_0x34[0].y = -half;
    disp->quad_0x34[0].z = 0.0f;
    disp->quad_0x34[1].x = half;
    disp->quad_0x34[1].y = -half;
    disp->quad_0x34[1].z = 0.0f;
    disp->quad_0x34[2].x = half;
    disp->quad_0x34[2].y = half;
    disp->quad_0x34[2].z = 0.0f;
    disp->quad_0x34[3].x = -half;
    disp->quad_0x34[3].y = half;
    disp->quad_0x34[3].z = 0.0f;
    if (disp->mode_0xA6 != 6) {
        disp->texture_0xD4 = 0x90F08000;
        ResFileEntry* files = &sys_tex_file_table.entries[0];
        cnvt_eur_fname(path, (char*)files[2].name);
        load_file(path, disp->texture_0xD4, files[2].size);
        TPLtexLoad((void*)disp->texture_0xD4, &disp->tex_0xD8[0]);
    }
}

/* 0x800D0980 (0x594): Steps the loading display's sprite wave: each sprite in turn hops up and spins, then drops back,
 * first left to right and then right to left, with a hold between the two passes. */
extern "C" void loading_sprite_step(void) {
    SysLoading* disp = &sys_loading;
    s32 i;
    s32 count;

    switch (disp->phase_0x02) {
    case 0:
        if ((disp->frame_0x06 & 1) == 0) {
            if (disp->head_0x03 < (s8)(sys_loading_counts[system_w.field_0x09] - 1)) {
                disp->head_0x03++;
            }
            if (disp->done_0x04 == (s8)sys_loading_counts[system_w.field_0x09]) {
                disp->phase_0x02 = 1;
                disp->frame_0x06 = 4;
                return;
            }
        }
        for (i = 0; i < sys_loading_counts[system_w.field_0x09]; i++) {
            if (i > disp->head_0x03) {
                break;
            }
            if (i == 0) {
                switch (disp->timer_0x64[i]) {
                case 0:
                case 1:
                    disp->x_0x7A[i] += 8;
                    disp->y_0x90[i] -= 8;
                    disp->angle_0x08[i] += 0x71C;
                    disp->timer_0x64[i]++;
                    break;
                case 2:
                case 3:
                    disp->y_0x90[i] += 8;
                    disp->timer_0x64[i]++;
                    if (disp->timer_0x64[i] == 4) {
                        disp->done_0x04++;
                    }
                    break;
                }
            } else {
                switch (disp->timer_0x64[i]) {
                case 0:
                case 1:
                    disp->x_0x7A[i] += 8;
                    disp->y_0x90[i] -= 8;
                    disp->angle_0x08[i] += 0x71C;
                    disp->timer_0x64[i]++;
                    break;
                case 2:
                case 3:
                    disp->y_0x90[i] += 8;
                    disp->angle_0x08[i] -= 0x71C;
                    disp->timer_0x64[i]++;
                    if (disp->timer_0x64[i] == 4) {
                        disp->done_0x04++;
                    }
                    break;
                }
            }
        }
        disp->frame_0x06++;
        break;
    case 1:
        if (disp->frame_0x06 > 0) {
            disp->frame_0x06--;
            return;
        }
        disp->head_0x03 = sys_loading_counts[system_w.field_0x09] - 1;
        disp->phase_0x02 = 2;
        disp->frame_0x06 = 1;
        disp->done_0x04 = 0;
        for (i = 0; i < sys_loading_counts[system_w.field_0x09]; i++) {
            disp->timer_0x64[i] = 0;
        }
        disp->angle_0x08[(s32)sys_loading_counts[system_w.field_0x09] - 1] = 0xE37;
        break;
    case 2:
        if ((disp->frame_0x06 & 1) == 0) {
            if (disp->head_0x03 > 0) {
                disp->head_0x03--;
            }
            if (disp->done_0x04 == (s8)sys_loading_counts[system_w.field_0x09]) {
                disp->phase_0x02 = 3;
                disp->frame_0x06 = 4;
                return;
            }
        }
        count = sys_loading_counts[system_w.field_0x09];
        for (i = count - 1; i >= 0; i--) {
            if (i < disp->head_0x03) {
                break;
            }
            if (i == count - 1) {
                switch (disp->timer_0x64[i]) {
                case 0:
                case 1:
                    disp->x_0x7A[i] -= 8;
                    disp->y_0x90[i] -= 8;
                    disp->angle_0x08[i] -= 0x71C;
                    disp->timer_0x64[i]++;
                    break;
                case 2:
                case 3:
                    disp->y_0x90[i] += 8;
                    disp->timer_0x64[i]++;
                    if (disp->timer_0x64[i] == 4) {
                        disp->done_0x04++;
                    }
                    break;
                }
            } else {
                switch (disp->timer_0x64[i]) {
                case 0:
                case 1:
                    disp->x_0x7A[i] -= 8;
                    disp->y_0x90[i] -= 8;
                    disp->angle_0x08[i] -= 0x71C;
                    disp->timer_0x64[i]++;
                    break;
                case 2:
                case 3:
                    disp->y_0x90[i] += 8;
                    disp->angle_0x08[i] += 0x71C;
                    disp->timer_0x64[i]++;
                    if (disp->timer_0x64[i] == 4) {
                        disp->done_0x04++;
                    }
                    break;
                }
            }
        }
        disp->frame_0x06++;
        break;
    case 3:
        if (disp->frame_0x06 > 0) {
            disp->frame_0x06--;
            return;
        }
        disp->head_0x03 = 0;
        disp->phase_0x02 = 0;
        disp->frame_0x06 = 1;
        disp->done_0x04 = 0;
        for (i = 0; i < sys_loading_counts[system_w.field_0x09]; i++) {
            disp->timer_0x64[i] = 0;
        }
        disp->angle_0x08[0] = 0xF1C7;
        break;
    }
}

/* 0x800D0F14 (0xB8): Shows (`on`) or hides the loading display in style `mode` (rebuilding its sprites when it
 * appears) and re-arms both pad motors. */
void loading_disp_set(u8 on, u8 mode) {
    SysLoading* disp = &sys_loading;

    disp->prev_0x01 = disp->shown_0x00;
    disp->mode_0xA6 = mode;
    if (mode == 0) {
        disp->text_0xA7[0] = 0;
    }
    if (on == 0) {
        disp->shown_0x00 = 0;
        system_w.field_0x7dc[0] = 0xFF;
        system_w.field_0x7dc[1] = 0xFF;
    } else {
        if (on != disp->prev_0x01) {
            loading_disp_reset(mode);
            system_w.field_0x7dc[0] = 0xFF;
            system_w.field_0x7dc[1] = 0xFF;
        }
        disp->shown_0x00 = 1;
    }
    fn_800D2954(0);
    fn_800D2954(1);
}

/* 0x800D0FCC (0x80): Sets the loading display's caption (at most 42 characters; an empty text clears it). */
extern "C" void loading_caption_set(char* text) {
    SysLoading* disp = &sys_loading;
    s32 len = flfntStrLen(text);

    if (len == 0) {
        disp->text_0xA7[0] = 0;
    } else if (len > 42) {
        strncpy(disp->text_0xA7, text, 42);
        disp->text_0xA7[42] = 0;
    } else {
        strcpy(disp->text_0xA7, text);
    }
}

/* 0x800D104C (0x1048): Draws the loading display: the backdrop, the caption frame with its three icons (styles 1-4),
 * the sprite wave, the pad icons and the caption text. */
extern "C" void loading_disp_draw(void) {
    _SPR_DATA_* spr;
    SysLoadingUv* uv;
    s32 j;
    char* text;
    u8 count;
    SysLoading* disp;
    s32 i;
    disp = &sys_loading;
    SysLoadingRect rect;
    Mtx44 proj;
    Mtx view;
    nw4r::math::VEC3 corner[4];
    GXTexObj* obj;
    GXTlutObj* tlut;
    f32 tex_w;
    f32 tex_h;
    f32 base_x;
    f32 cell_u;
    f32 cell_v;
    f32 text_y;
    f32 px;
    f32 py;
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;

    if (disp->shown_0x00 == 0) {
        return;
    }
    if (disp->mode_0xA6 == 6 && loading_disp_flag_get() == 0) {
        disp->shown_0x00 = 0;
        return;
    }
    kbd_reset_call();
    if (system_w.field_0x05 == 0) {
        loading_sprite_step();
    }
    dbg_drawgraph_init();
    GXSetCopyFilter(0, NULL, 0, NULL);
    GXInvalidateTexAll();
    GXSetBlendMode(1, 4, 5, 0);
    GXSetColorUpdate(1);
    C_MTXOrtho(proj, 0.0f, Screen_w.height_f, 0.0f, Screen_w.width_f, 0.0f, 1.0f);
    GXSetProjection(proj, 1);
    PSMTXIdentity(view);
    GXLoadPosMtxImm(view, 0);
    GXSetCurrentMtx(0);
    GXSetCullMode(0);
    GXSetZMode(1, 7, 0);
    GXSetNumTexGens(1);
    tex_coord_gen_set(0, 1, 4, 0x3C);
    GXSetNumTevStages(1);
    GXSetTevDirect(0);
    GXSetTevOp(0, 0);
    GXSetTevOrder(0, 0, 0, 4);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 0, 1, 0, 0, 2);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(11, 1);
    GXSetVtxDesc(13, 1);
    GXSetVtxAttrFmt(0, 9, 0, 3, 0);
    GXSetVtxAttrFmt(0, 11, 1, 5, 0);
    GXSetVtxAttrFmt(0, 13, 1, 4, 0);
    rect.w = 854.0f;
    rect.h = 480.0f;
    if ((u32)ck_WideMode() == 1) {
        rect.x = rect.y = rect.z = 0.0f;
    } else {
        rect.x = -107.0f;
        rect.y = rect.z = 0.0f;
    }
    do {
        if (disp->mode_0xA6 != 6) {
            tex_w = disp->tex_0xD8[0].width_0x28;
            tex_h = disp->tex_0xD8[0].height_0x2A;
            GXLoadTexObj((GXTexObj*)disp->tex_0xD8[0].body, 0);
        } else {
            spr = get_lsp_data(0x11C6, NULL);
            if (spr != NULL) {
                tex_h = tex_w = 256.0f;
                drawshape_tex_obj_get(spr->tex_flag, &obj, &tlut);
                GXLoadTlut(tlut, 0);
                GXLoadTexObj(obj, 0);
                break;
            }
            tex_w = disp->tex_0xD8[2].width_0x28;
            tex_h = disp->tex_0xD8[2].height_0x2A;
            GXLoadTexObj((GXTexObj*)disp->tex_0xD8[2].body, 0);
        }
        GXBegin(0x80, 0, 4);
        fn_800D20B4(rect.x, rect.y);
        fn_800D20A8(0xFFFFFFFF);
        fn_800D2098(0.0f, 0.0f);
        fn_800D20B4(rect.x + rect.w, rect.y);
        fn_800D20A8(0xFFFFFFFF);
        fn_800D2098(1.0f, 0.0f);
        fn_800D20B4(rect.x + rect.w, rect.y + rect.h);
        fn_800D20A8(0xFFFFFFFF);
        fn_800D2098(1.0f, 360.0f / tex_h);
        fn_800D20B4(rect.x, rect.y + rect.h);
        fn_800D20A8(0xFFFFFFFF);
        fn_800D2098(0.0f, 360.0f / tex_h);
        system_nop();
        if ((u32)(u8)(disp->mode_0xA6 + 0xFF) <= 3) {
            rect.w = 320.0f;
            rect.h = 112.0f;
            rect.x = (640.0f - rect.w) / 2.0f;
            rect.y = (480.0f - rect.h) / 2.0f;
            rect.z = 0.0f;
            if ((u32)ck_WideMode() == 1) {
                rect.x += 107.0f;
            }
            base_x = rect.x;
            text_y = 240.0f;
            cell_u = loading_frame_uv[3].u;
            cell_v = loading_frame_uv[3].v;
            u0 = cell_u / tex_w;
            v0 = cell_v / tex_h;
            u1 = (cell_u + rect.w) / tex_w;
            v1 = (cell_v + rect.h) / tex_h;
            GXSetBlendMode(3, 2, 2, 0);
            GXBegin(0x80, 0, 4);
            fn_800D20B4(rect.x, rect.y);
            fn_800D20A8(loading_frame_color);
            fn_800D2098(u0, v0);
            fn_800D20B4(rect.x + rect.w, rect.y);
            fn_800D20A8(loading_frame_color);
            fn_800D2098(u1, v0);
            fn_800D20B4(rect.x + rect.w, rect.y + rect.h);
            fn_800D20A8(loading_frame_color);
            fn_800D2098(u1, v1);
            fn_800D20B4(rect.x, rect.y + rect.h);
            fn_800D20A8(loading_frame_color);
            fn_800D2098(u0, v1);
            system_nop();
            GXSetBlendMode(1, 4, 5, 0);

            rect.w = 88.0f;
            rect.h = 112.0f;
            rect.x = base_x - 44.0f;
            cell_u = loading_frame_uv[0].u;
            cell_v = loading_frame_uv[0].v;
            u0 = cell_u / tex_w;
            v0 = cell_v / tex_h;
            u1 = (cell_u + rect.w) / tex_w;
            v1 = (cell_v + rect.h) / tex_h;
            GXBegin(0x80, 0, 4);
            fn_800D20B4(rect.x, rect.y);
            fn_800D20A8(0xFFFFFFFF);
            fn_800D2098(u0, v0);
            fn_800D20B4(rect.x + rect.w, rect.y);
            fn_800D20A8(0xFFFFFFFF);
            fn_800D2098(u1, v0);
            fn_800D20B4(rect.x + rect.w, rect.y + rect.h);
            fn_800D20A8(0xFFFFFFFF);
            fn_800D2098(u1, v1);
            fn_800D20B4(rect.x, rect.y + rect.h);
            fn_800D20A8(0xFFFFFFFF);
            fn_800D2098(u0, v1);
            system_nop();

            rect.w = 88.0f;
            rect.h = 112.0f;
            rect.x = 320.0f + base_x - 44.0f;
            cell_u = loading_frame_uv[1].u;
            cell_v = loading_frame_uv[1].v;
            u0 = cell_u / tex_w;
            v0 = cell_v / tex_h;
            u1 = (cell_u + rect.w) / tex_w;
            v1 = (cell_v + rect.h) / tex_h;
            GXBegin(0x80, 0, 4);
            fn_800D20B4(rect.x, rect.y);
            fn_800D20A8(0xFFFFFFFF);
            fn_800D2098(u0, v0);
            fn_800D20B4(rect.x + rect.w, rect.y);
            fn_800D20A8(0xFFFFFFFF);
            fn_800D2098(u1, v0);
            fn_800D20B4(rect.x + rect.w, rect.y + rect.h);
            fn_800D20A8(0xFFFFFFFF);
            fn_800D2098(u1, v1);
            fn_800D20B4(rect.x, rect.y + rect.h);
            fn_800D20A8(0xFFFFFFFF);
            fn_800D2098(u0, v1);
            system_nop();

            rect.w = 88.0f;
            rect.h = 112.0f;
            rect.x = 160.0f + base_x - 44.0f;
            cell_u = loading_frame_uv[2].u;
            cell_v = loading_frame_uv[2].v;
            u0 = cell_u / tex_w;
            v0 = cell_v / tex_h;
            u1 = (cell_u + rect.w) / tex_w;
            v1 = (cell_v + rect.h) / tex_h;
            GXBegin(0x80, 0, 4);
            fn_800D20B4(rect.x, rect.y);
            fn_800D20A8(0xFFFFFFFF);
            fn_800D2098(u0, v0);
            fn_800D20B4(rect.x + rect.w, rect.y);
            fn_800D20A8(0xFFFFFFFF);
            fn_800D2098(u1, v0);
            fn_800D20B4(rect.x + rect.w, rect.y + rect.h);
            fn_800D20A8(0xFFFFFFFF);
            fn_800D2098(u1, v1);
            fn_800D20B4(rect.x, rect.y + rect.h);
            fn_800D20A8(0xFFFFFFFF);
            fn_800D2098(u0, v1);
            system_nop();
        }
        tex_w = disp->tex_0xD8[1].width_0x28;
        tex_h = disp->tex_0xD8[1].height_0x2A;
        GXLoadTexObj((GXTexObj*)disp->tex_0xD8[1].body, 0);
    } while (0);

    count = sys_loading_counts[system_w.field_0x09];
    GXBegin(0x80, 0, count * 4);
    for (i = 0; i < count; i++) {
        px = disp->x_0x7A[i];
        py = disp->y_0x90[i];
        if ((u32)ck_WideMode() == 0) {
            px -= 160.0f;
        }
        uv = &loading_sprite_uv[system_w.field_0x09][i];
        cell_u = uv->u;
        cell_v = uv->v;
        u0 = cell_u / tex_w;
        v0 = cell_v / tex_h;
        u1 = (64.0f + cell_u) / tex_w;
        v1 = (64.0f + cell_v) / tex_h;
        for (j = 0; j < 4; j++) {
            corner[j] = disp->quad_0x34[j];
            if (disp->angle_0x08[i] != 0) {
                rotVecZ(&corner[j], disp->angle_0x08[i]);
            }
            corner[j].x += px;
            corner[j].y += py;
        }
        fn_800D20B4(corner[0].x, corner[0].y);
        fn_800D20A8(0xFFFFFFFF);
        fn_800D2098(u0, v0);
        fn_800D20B4(corner[1].x, corner[1].y);
        fn_800D20A8(0xFFFFFFFF);
        fn_800D2098(u1, v0);
        fn_800D20B4(corner[2].x, corner[2].y);
        fn_800D20A8(0xFFFFFFFF);
        fn_800D2098(u1, v1);
        fn_800D20B4(corner[3].x, corner[3].y);
        fn_800D20A8(0xFFFFFFFF);
        fn_800D2098(u0, v1);
    }
    system_nop();
    if (disp->mode_0xA6 == 6) {
        g3d_state_invalidate(0x7FF);
        GXSetNumIndStages(0);
        return;
    }
    if (system_w.field_0x7dc[0] != 0xFF) {
        loading_pad_icon_draw(0);
    }
    if ((u8)(disp->mode_0xA6 + 0xFC) <= 1 && system_w.field_0x7dc[1] != 0xFF) {
        loading_pad_icon_draw(1);
    }
    g3d_state_invalidate(0x7FF);
    GXSetNumIndStages(0);
    if ((u32)(u8)(disp->mode_0xA6 + 0xFF) <= 3) {
        if ((u32)ck_WideMode() == 1) {
            rect.w = 854.0f;
        } else {
            rect.w = 640.0f;
        }
        if (disp->text_0xA7[0] == 0) {
            u8** table = get_str_tbl(62);

            if (disp->mode_0xA6 == 1 || disp->mode_0xA6 == 4) {
                text = (char*)table[0];
            } else if (disp->mode_0xA6 == 3) {
                text = (char*)table[3];
            } else {
                text = (char*)table[2];
            }
        } else {
            text = disp->text_0xA7;
        }
        px = (rect.w - (s32)strlen(text) * 11) / 2.0f;
        text_y -= 11.0f;
        flfntSetSize(22, 22);
        flfntSetPos(px, text_y);
        flfntSetColor(0xC0C0C0FF);
        flfntPrintf(text);
        flfntFlush();
    }
}

/* 0x800D2094 (0x4): Does nothing. */
extern "C" void system_nop(void) {
}

/* 0x800D2098/0x800D20A8/0x800D20B4 - the GX FIFO writers. */
extern "C" void fn_800D2098(f32 a, f32 b) {
    GXWGFifo.f32 = a;
    GXWGFifo.f32 = b;
}

extern "C" void fn_800D20A8(u32 a) {
    GXWGFifo.u32 = a;
}

extern "C" void fn_800D20B4(s16 x, s16 y) {
    GXWGFifo.s16 = x;
    GXWGFifo.s16 = y;
}

/* 0x800D20CC (0xC): Sets a texture coordinate generation without normalisation or post-transform. */
extern "C" void tex_coord_gen_set(s32 dst, s32 func, s32 src, u32 mtx) {
    GXSetTexCoordGen2(dst, func, src, mtx, 0, 0x7D);
}

/* 0x800D20D8 - whether the hbm state byte is set. */
extern "C" __declspec(export) u32 fn_800D20D8(void) {
    return sys_loading.shown_0x00 != 0;
}

/* 0x800D20F0 (0x18): Mutes (0) or restores (non-zero) the sound volume. */
extern "C" void sound_volume_mute_set(u32 on) {
    if (on == 0) {
        stream_volume_slot_set(0);
    } else {
        stream_volume_slot_set(0x7F);
    }
}

/* 0x800D2108 - arm the hbm state. */
extern "C" __declspec(export) void fn_800D2108(u32 flag) {
    if (flag == 0) {
        system_w.field_0x2c = 1;
    } else {
        system_w.field_0x2c = 2;
    }
}

/* 0x800D2138/0x800D214C - the home-button-menu disable flag. */
void hbm_disable(void) {
    system_w.hbm_disabled = 1;
}

void hbm_enable(void) {
    if (system_w.field_0x86b == 1) {
        system_w.hbm_disabled = 1;
    } else {
        system_w.hbm_disabled = 0;
    }
}

/* 0x800D2178 - clear the system info record and suppress the home menu. */
extern "C" void hbm_work_reset(void) {
    memset(&hbm_work, 0, 0x44);
    hbm_work.alpha_step_0x24 = 0x10;
    system_w.hbm_disabled = 1;
}

/* 0x800D21CC (0x448): Runs the HOME button: latches a press of either pad, then either fades the screen out, holds
 * and fades it back (when the menu cannot open now), or fades the sound out, runs the menu and fades the sound back. */
extern "C" void hbm_control(void) {
    SysHbmWork* hbm = &hbm_work;

    if (system_w.field_0x31 == 1) {
        return;
    }
    if ((Psw[0].field_0xce & 0x8000) || ((u8)get_ControlType(0) == 2 && (get_rcSwitch_on(0) & 2))) {
        if (system_w.hbm_req_0x86c == 0) {
            system_w.hbm_req_0x86c = 1;
        }
    }
    if ((s32)Psw[1].field_0x30 != -1 &&
        ((Psw[1].field_0xce & 0x8000) || ((u8)get_ControlType(1) == 2 && (get_rcSwitch_on(1) & 2)))) {
        if (system_w.hbm_req_0x86c == 0) {
            system_w.hbm_req_0x86c = 1;
        }
    }
    switch (hbm->state_0x00) {
    case 0:
        if (system_w.hbm_req_0x86c == 0) {
            break;
        }
        if ((u32)isMoviePlaying() == 1) {
            system_w.hbm_req_0x86c = 0;
            break;
        }
        if (fn_800CEDBC() == 0 || sys_loading.shown_0x00 == 1 || system_w.hbm_disabled != 0 ||
            system_w.field_0x865 != 0 || event_demo_ck() == 1) {
            hbm->state_0x00++;
            hbm->alpha_0x20 = 0;
            hbm->fade_on_0x28 = 1;
            break;
        }
        if (system_w.title_req_0x86d != 0) {
            system_w.hbm_req_0x86c = 0;
            system_w.field_0x05 = 1;
            system_w.field_0x873 = 1;
            if (GameMode_ck() != 1) {
                system_w.hbm_pause_0x872 = 1;
            }
            system_w.hbm_open_0x8cc();
            hbm_sound_fade_reset();
            hbm->state_0x00 = 10;
            pad_motor_stop_all();
        }
        break;
    case 1:
        if (hbm->alpha_0x20 == 0xFF) {
            hbm->state_0x00++;
            hbm->hold_0x04 = 60;
            break;
        }
        if (GetSystemVcnt() == 1 && movie_playing_ck() == 0) {
            hbm->alpha_0x20 += hbm->alpha_step_0x24;
        } else {
            hbm->alpha_0x20 += hbm->alpha_step_0x24 * 2;
        }
        if (hbm->alpha_0x20 > 0xFF) {
            hbm->alpha_0x20 = 0xFF;
        }
        break;
    case 2:
        if (hbm->hold_0x04 <= 0) {
            hbm->state_0x00++;
            break;
        }
        if (GetSystemVcnt() == 1 && movie_playing_ck() == 0) {
            hbm->hold_0x04 -= 1;
        } else {
            hbm->hold_0x04 -= 2;
        }
        break;
    case 3:
        if (hbm->alpha_0x20 == 0) {
            hbm->state_0x00 = 0;
            hbm->fade_on_0x28 = 0;
            system_w.hbm_req_0x86c = 0;
            break;
        }
        if (GetSystemVcnt() == 1 && movie_playing_ck() == 0) {
            hbm->alpha_0x20 -= hbm->alpha_step_0x24;
        } else {
            hbm->alpha_0x20 -= hbm->alpha_step_0x24 * 2;
        }
        if (hbm->alpha_0x20 < hbm->alpha_step_0x24) {
            hbm->alpha_0x20 = 0;
        }
        break;
    case 10:
        system_w.screen_tex_mode_0x86F = 1;
        if (hbm_sound_fade_out() == 1) {
            hbm->state_0x00++;
        }
        break;
    case 11:
        sound_volume_mute_set(0);
        snd_track_pause();
        if (system_w.hbm_run_0x8d0() == 1) {
            system_w.screen_tex_mode_0x86F = 2;
            break;
        }
        hbm_sound_fade_reset();
        system_w.screen_tex_mode_0x86F = 1;
        snd_master_volume_set(0);
        hbm->state_0x00++;
        break;
    case 12:
        if (hbm_sound_fade_in() == 1) {
            system_w.field_0x05 = 0;
            quest_clock_reset();
            hbm->state_0x00++;
        }
        break;
    case 13:
        hbm->state_0x00 = 0;
        hbm->fade_on_0x28 = 0;
        system_w.hbm_req_0x86c = 0;
        system_w.field_0x873 = 0;
        system_w.screen_tex_mode_0x86F = 0;
        break;
    }
}

/* 0x800D2614 (0x4C): Draws the HOME menu while it runs, otherwise the HOME-button fade at its alpha. */
extern "C" void hbm_draw(void) {
    SystemWork* sw;
    SysHbmWork* hbm;

    hbm = &hbm_work;
    sw = &system_w;
    if (sw->screen_tex_mode_0x86F == 2) {
        sw->field_0x8d4();
        return;
    }
    if (hbm->fade_on_0x28 != 0) {
        sw->field_0x8dc(hbm->alpha_0x20);
    }
}

/* 0x800D2660 - clear the info record's flags. */
extern "C" void hbm_sound_fade_reset(void) {
    hbm_work.fade_step_0x01 = 0;
    hbm_work.fade_timer_0x06 = 0;
}

/* 0x800D2678 (0x134): Fades the sound out over four frames before the HOME menu opens, then mutes and pauses it;
 * returns 1 once the menu may start. */
extern "C" u32 hbm_sound_fade_out(void) {
    SysHbmWork* hbm = &hbm_work;
    u8 level;

    switch (hbm->fade_step_0x01) {
    case 0:
        if (++hbm->fade_timer_0x06 > 4) {
            snd_master_volume_set(0);
            snd_se_level_set(0);
            sound_volume_mute_set(0);
            snd_reverb_advance(0);
            snd_reverb_advance(1);
            snd_stream_reloc_pause();
            snd_track_pause();
            hbm->fade_timer_0x06 = 0;
            hbm->fade_step_0x01++;
        } else {
            snd_master_volume_set(((4 - hbm->fade_timer_0x06) << 15) / 4);
            if (hbm->fade_timer_0x06 < 4) {
                level = ((4 - hbm->fade_timer_0x06) * 127) / 4;
            } else {
                level = 0;
            }
            snd_fade_level_set(level);
        }
        break;
    case 1:
        sound_volume_mute_set(0);
        snd_track_pause();
        if (++hbm->fade_timer_0x06 > 1) {
            snd_master_volume_set(0x8000);
            return 1;
        }
        break;
    }
    return 0;
}

/* 0x800D27AC (0x150): Restores the sound after the HOME menu (the SE bank's reverbs, the levels, the streams) and
 * fades the master volume back in over four frames; returns 1 when done. */
extern "C" u32 hbm_sound_fade_in(void) {
    SysHbmWork* hbm = &hbm_work;
    SndWork* snd;

    switch (hbm->fade_step_0x01) {
    case 0:
        snd = (SndWork*)system_w.layout_0x958;
        snd_reverb_apply(0, snd->se_param_a);
        snd_reverb_apply(0, snd->se_param_b);
        snd_fade_level_set(127);
        if (system_w.vs_mode_0x8b0 == 0) {
            snd_se_level_set(se_volume_table[(s8)option_w[0x12]]);
        } else {
            snd_se_level_set(se_volume_table[get_arena_cfg(0, 0x12)]);
        }
        sound_volume_mute_set(1);
        snd_stream_reloc_resume();
        snd_track_resume();
        hbm->fade_timer_0x06 = 0;
        hbm->fade_step_0x01++;
        break;
    case 1:
        if (++hbm->fade_timer_0x06 > 4) {
            snd_master_volume_set(0x8000);
            return 1;
        }
        snd_master_volume_set((hbm->fade_timer_0x06 << 15) / 4);
        break;
    }
    return 0;
}

/* 0x800D28FC - step the display state. */
extern "C" void setTransferDisplayState(u8 value) {
    system_w.field_0xa58 = (u8)(value + 1);
}

/* 0x800D2914 - power the display off. */
void pmic_disp_off(void) {
    system_w.field_0xa58 = 0;
}

/* 0x800D2928 - notify the display-state owner. */
extern "C" void display_state_hook_call(void) {
    SystemWork* sw = &system_w;

    if (sw->field_0xa58 != 0) {
        sw->field_0xa54(sw->field_0xa58, 0x14, 0x140);
    }
}

/* 0x800D2954 - arm one of the four stream slots. */
extern "C" void fn_800D2954(u8 index) {
    system_w.field_0x7e4[index] = 1;
    system_w.field_0x7e0[index] = 0x78;
}

/* The pad icon cells, u0/v0/u1/v1 per rumble state. */
s16 loading_pad_icon_uv[5][4] = {
    {0x80, 0x1E0, 0xA0, 0x200}, {0x60, 0x1E0, 0x80, 0x200}, {0x40, 0x1E0, 0x60, 0x200}, {0x20, 0x1E0, 0x40, 0x200},
    {0x0, 0x1E0, 0x20, 0x200},
};

/* 0x800D2978 (0x3CC): Draws pad `index`'s status icon (its rumble state picks the cell) at the top right of the
 * loading display. */
extern "C" void loading_pad_icon_draw(u8 index) {
    Mtx44 proj;
    Mtx view;
    SysTask* tex = &sys_loading.tex_0xD8[0];
    u8 cell;
    f32 cell_u0;
    f32 cell_v0;
    f32 cell_u1;
    f32 cell_v1;
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
    f32 tex_w;
    f32 tex_h;
    s16 x;
    s16 y;

    if (tex != NULL) {
        tex_w = tex->width_0x28;
        tex_h = tex->height_0x2A;
        dbg_drawgraph_init();
        GXSetCopyFilter(0, NULL, 0, NULL);
        GXInvalidateTexAll();
        GXSetBlendMode(1, 4, 5, 0);
        GXSetColorUpdate(1);
        C_MTXOrtho(proj, 0.0f, Screen_w.height_f, 0.0f, Screen_w.width_f, 0.0f, 1.0f);
        GXSetProjection(proj, 1);
        PSMTXIdentity(view);
        GXLoadPosMtxImm(view, 0);
        GXSetCurrentMtx(0);
        GXSetCullMode(0);
        GXSetZMode(1, 7, 0);
        GXSetNumTexGens(1);
        tex_coord_gen_set(0, 1, 4, 0x3C);
        GXSetNumTevStages(1);
        GXSetTevDirect(0);
        GXSetTevOp(0, 0);
        GXSetTevOrder(0, 0, 0, 4);
        GXSetNumChans(1);
        GXSetChanCtrl(4, 0, 0, 1, 0, 0, 2);
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxDesc(11, 1);
        GXSetVtxDesc(13, 1);
        GXSetVtxAttrFmt(0, 9, 0, 3, 0);
        GXSetVtxAttrFmt(0, 11, 1, 5, 0);
        GXSetVtxAttrFmt(0, 13, 1, 4, 0);
        GXLoadTexObj((GXTexObj*)tex->body, 0);
        cell = system_w.field_0x7dc[index];
        cell_u0 = loading_pad_icon_uv[cell][0];
        cell_v0 = loading_pad_icon_uv[cell][1];
        cell_u1 = loading_pad_icon_uv[cell][2];
        cell_v1 = loading_pad_icon_uv[cell][3];
        u0 = cell_u0 / tex_w;
        v0 = cell_v0 / tex_h;
        u1 = cell_u1 / tex_w;
        v1 = cell_v1 / tex_h;
        if ((u32)ck_WideMode() == 1) {
            x = 770;
            y = 47;
        } else {
            x = 577;
            y = 47;
        }
        if (index == 1) {
            y += 48;
        }
        GXBegin(0x80, 0, 4);
        fn_800D20B4(x, y);
        fn_800D20A8(0xFFFFFFFF);
        fn_800D2098(u0, v0);
        fn_800D20B4(x + 32, y);
        fn_800D20A8(0xFFFFFFFF);
        fn_800D2098(u1, v0);
        fn_800D20B4(x + 32, y + 32);
        fn_800D20A8(0xFFFFFFFF);
        fn_800D2098(u1, v1);
        fn_800D20B4(x, y + 32);
        fn_800D20A8(0xFFFFFFFF);
        fn_800D2098(u0, v1);
        system_nop();
    }
}

/* 0x800D2D44 - clear the debug-BBA flag the reset path owns. */
extern "C" void pad_warn_mask_clear(void) {
    pad_notice_shown = 0;
}

/* 0x800D2D50 (0xD8): Tells the player once when pad `player`'s remote disconnects (a HUD notice), and re-arms the
 * notice when it reconnects. */
extern "C" void pad_disconnect_notice(u8 player) {
    char text[0x100];
    u8** table;
    s32 number;
    u8 bit;

    if (pad_hold_ck() == 1) {
        return;
    }
    number = player + 1;
    bit = number;
    if ((s32)Psw[player].field_0x30 == -1) {
        if ((pad_notice_shown & bit) == 0) {
            pad_notice_shown |= bit;
            table = get_str_tbl(4);
            text[0] = 0;
            sprintf(text, (char*)table[47], number);
            hud_msg_push_two_line(5, text);
        }
    } else if ((s32)Psw[player].field_0x30 == 0) {
        if ((pad_notice_shown & bit) != 0) {
            pad_notice_shown &= (u8)~bit;
        }
    }
}

/* 0x800D2E28 - the message-table tail. */
u8* get_str_tbl_ptr(void) {
    return str_tbl_work;
}

/* 0x800D2E34 (0x34): Returns string table `index` of the message tables. */
u8** get_str_tbl(long index) {
    return ((u8***)get_str_tbl_ptr())[index];
}

/* 0x800D2E68/0x800D2EA4/0x800D2EE0 - the three message-table lookups. */
extern "C" u32 str_tbl_skill_get(u32 id) {
    return ((StrTbl*)get_str_tbl_ptr())->field_0x90[(u16)id];
}

extern "C" u32 str_tbl_course_get(u32 id) {
    return ((StrTbl*)get_str_tbl_ptr())->field_0xfc[(u16)id];
}

extern "C" u32 str_tbl_item_kind_get(u32 id) {
    return ((StrTbl*)get_str_tbl_ptr())->field_0x94[(u16)id];
}

/* 0x800D2F1C - step the two stream counters. */
extern "C" void system_stream_count_step(void) {
    u32 n = ++system_w.field_0x894;

    if (n % 0x1E != 0) {
        return;
    }
    n = ++system_w.field_0x890;
    if (n > 0x22550FF) {
        system_w.field_0x890 = 0x22550FF;
    }
}

/* 0x800D2F74 (0x14): Builds system message `id` into `buf`. */
extern "C" __declspec(export) void sys_msg_build(char* buf, long id) {
    wii_sysmsg_gen(id, buf, 0);
}

/* The static initialiser calls the display's constructor out of line, as retail does. */
#pragma dont_inline on
