/* ef/system_core.h - the declarations of `ef/system_core.cpp`'s symbols other units call (docs/plan.md 6.5 rule 2). */
#ifndef MHTRI_EF_SYSTEM_CORE_H
#define MHTRI_EF_SYSTEM_CORE_H

#include "types.h"

/* 0x800CF7A8 - a block from the work heap (C++ scope: the map row is `work_mem_alloc__FUl`). */
/* untyped: byte range - the work heap hands out raw blocks the caller types */
void* work_mem_alloc(u32 size);

#ifdef __cplusplus
extern "C" {
#endif

/* 0x800D28FC - stores `mode + 1` as `system_w`'s display-state byte (+0xA58); the network transfer-mode switch
 * calls it with the transfer mode.  GUESS name. */
void setTransferDisplayState(u8 mode);
/* 0x800CEF18 - one step of the random ring's generator (0 is taken as 1; GUESS name). */
u16 rand_lcg_step(u16 value);

/* 0x800D2EA4 - the string table's course-name entry `id` (its +0xFC list; GUESS name). */
u32 str_tbl_course_get(u32 id);
/* 0x800D2E68 / 0x800D2EE0 - the string table's skill-name entry `id` (its +0x90 list) and item-kind-name entry
 * `id` (its +0x94 list; GUESS names). */
u32 str_tbl_skill_get(u32 id);
u32 str_tbl_item_kind_get(u32 id);

/* 0x800D2F1C - steps the system's two stream counters (GUESS name). */
void system_stream_count_step(void);
/* 0x800CF1B4 / 0x800CF154 - stop the sound, release both stage slots and reset the scene; the second also clears the
 * system work first (GUESS names). */
void system_scene_reset(void);
void system_full_reset(void);

/* 0x800CF698 */
/* untyped: byte range - the loaded archive image */
s32 pack_entry_count(void* data);
/* 0x800CF6C8 */
/* untyped: byte range - the loaded archive image and the member inside it */
void* pack_entry_data(void* data, s32 index);

/* 0x800CF208 - the game mode byte of the system work. */
u8 GameMode_ck(void);
/* 0x800CF280 - the move work's state test the menus and the enemy programs gate on. */
u32 move_work_state_ck(void);
/* 0x800D0708 - whether `system_w`'s +0x7D3 byte is 1. */
u32 game_ready_ck(void);
/* 0x800D0734 - stores the lobby flag byte of the system work. */
void system_lobby_flag_set(u8 value);
/* 0x800CEE74 - the size value of monster `monster` at size step `size`, written to `out`. */
void monster_size_value_get(u8 monster, u16 size, f32* out);
/* 0x800CEDD4 / 0x800CEE2C - the blocking DVD read and open: the read is clamped to the file's length and answers
 * the bytes read (0 on failure), the open answers whether it succeeded. */
/* untyped: byte range - the destination the caller's file is read into */
s32 dvd_read_wait(struct DVDFileInfo* info, void* buffer, s32 length, s32 offset);
BOOL dvd_open_wait(const char* path, struct DVDFileInfo* info);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
/* 0x800CEAB0 - requests a file load (C++ scope: `load_file_req__FPcUllUllPUl`): name, destination, size,
 * callback, mode and the callback's context. */
void load_file_req(char* name, u32 data, s32 size, u32 callback, s32 mode, u32* ctx);
#endif

#ifdef __cplusplus
/* 0x800CF7A8 - takes `size` bytes of work memory (C++ scope: `work_mem_alloc__FUl`). */
void* work_mem_alloc(u32 size); /* untyped: a byte range the caller types */
/* 0x800D2138 - turns the HOME button menu off (C++ scope: `hbm_disable__Fv`). */
void hbm_disable(void);
#endif

/* Declarations `enemy/em020_prog.cpp` calls (its lobby/quest bands). */
#ifdef __cplusplus
u8** get_str_tbl(s32 idx);
#endif

#ifdef __cplusplus
extern "C" {
#endif
/* 0x800CF05C / 0x800D2178 / 0x800D21CC / 0x800D2614 / 0x800D104C - the quest system reset, the HOME-menu work reset,
 * control and draw, and the loading display draw; `pad_connect.cpp`'s boot init and main-loop frame run them. */
void quest_system_reset(void);
void hbm_work_reset(void);
void hbm_control(void);
void hbm_draw(void);
void loading_disp_draw(void);
#ifdef __cplusplus
}
#endif

#endif /* MHTRI_EF_SYSTEM_CORE_H */
