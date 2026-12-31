/* The declarations `src/screen_filter.cpp` owns (docs/plan.md 6.5 rule 2).  The unit was written before
 * any other TU called its bodies, so it had no header; this one carries the two the multiplayer-result
 * band drives (`menu/multi_result.cpp`).  Add the rest here as their consumers appear.
 */
#ifndef MHTRI_SCREEN_FILTER_H
#define MHTRI_SCREEN_FILTER_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 0x80058BB0 - request the copy filter: +0x868 becomes 1 unless it already is (the handshake's first
 * step; `system_copy_filter_arm` follows it).  GUESS name. */
void system_copy_filter_request(void);
/* 0x80058EE8 - arm the system block's copy-filter handshake: it flags +0x869 only while +0x868 is
 * already 2 (i.e. the filter is preparing). */
void system_copy_filter_arm(void);
/* 0x80058F08 - clear both handshake bytes (+0x868/+0x869). */
void system_copy_filter_clear(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
/* 0x80058044 - starts fade `slot` toward table entry `table_index`; the map's `fade_set__Fll`.  Added with
 * `quest/arenatask.cpp` (rule 2: this range owns the address). */
void fade_set(s32 slot, s32 table_index);
/* 0x800584B0 - resets the screen copy filter (`filter_reset__Fv`; the owner defines it at C++ scope,
 * src/screen_filter.cpp:436).  Added with `quest/arenatask.cpp`. */
void filter_reset(void);
#endif

#ifdef __cplusplus
extern "C" {
#endif
/* 0x80058008 - turns the filter panel on. */
void filter_panel_on(void);
/* 0x800594C8 / 0x8005801C - clear the filter's +0x13C flag and its panel's first word (GUESS names). */
void filter_flag_clear(void);
void filter_panel_flag_clear(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
/* 0x800578A0 - turns the glare filter on (C++ scope: the map row is `GlareFilter_on__Fv`). */
/* free: retail C++ global function (map mangling GlareFilter_on__Fv), not a member */
void GlareFilter_on(void);
#endif

#ifdef __cplusplus
/* 0x800580EC - resets fade slot `slot` (C++ scope: `fade_reset__Fl`). */
void fade_reset(long slot);
#endif

/* Declarations `enemy/em020_prog.cpp` calls (its lobby/quest bands). */
#ifdef __cplusplus
s32 get_fade_stat(long slot);
#endif

#ifdef __cplusplus
extern "C" {
#endif
/* 0x80058030 / 0x80058140 / 0x80058288 - clear, step and draw the fade work; 0x800584F8 / 0x8005863C - the game draw
 * setup and its per-frame calc; 0x80058F20 - captures the screen into the copy texture.  `pad_connect.cpp`'s boot init
 * and main-loop frame run them. */
void fade_work_clear(void);
void fade_update(void);
void fade_draw_screen(void);
void game_draw_init(void);
void game_draw_calc(void);
void screen_copy_tex_capture(void);
#ifdef __cplusplus
}
#endif

#endif /* MHTRI_SCREEN_FILTER_H */
