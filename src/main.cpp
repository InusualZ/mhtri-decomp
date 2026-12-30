/*
 * The game's root translation unit: main(), the pre-main latches, and the init/video/mode helpers.
 *
 * .text 0x8003F200-0x80040478 - 47 functions, 4728 B, one file. `__start` calls `main` (0x8003F218, the DOL
 * entry point); the first 24 B are the two pre-main latches `fn_8003F200`/`fn_8003F20C` that set the bytes
 * main polls (0x807947A5/A6); then the GQR/VI/TV setup, the memory-heap creation, the wide-mode /
 * brightness / screen-size accessors, and finally the `Screen_w` flag/rectangle accessors and the two
 * expansion-heap wrappers that sys_mem.cpp's `operator new`/`operator delete` call.
 *
 * `.bss` 0x80658540-0x806585B8 is this unit's own: the main-heap `MEMAllocator`, the VI clock `OSAlarm`, the two arena
 * bound triples and the warning counters, defined at the foot of the file (a definition above the bodies folds their
 * addresses into one section base, which the target does not do).  `system_w`/`Screen_w` and the pad state that follow
 * belong to `mh3_pad.cpp`.
 *
 * NAMES. GUESS: `render_mode_copy` (0x8003F940: the aggregate `GXRenderModeObj` copy).
 *
 * Batch 4 extended the split from the 0x80040360 cut to the real seam 0x80040478 (`tudiscover`'s boundary,
 * commit 845a6d8): the `ck_WideMode`/`Screen_w` group belongs to this file, and 0x80040478 is where
 * sys_mem.cpp's `__nw__FUl` starts.
 *
 * Attribution (batch 2, step 1): `tudiscover at 0x8003F218` calls the whole range one TU (two must-link
 * anchors); main.cpp is first in link order, so its `.data` pool at 0x8057C820 is the first fragment of
 * `.data` and `OSPanic` in `fn_8003F730` names `__FILE__` from that pool, which no other file in the range
 * does; and the `.sdata2` label set 0x80795AA0-0x80795AD8 is shared across `main` <-> `fn_8003F9E4` <->
 * `screen_size_float_get`, which a per-TU literal pool cannot be split across. The runtime dump names the untitled
 * ones: `fn_8003F620` = create_memory_heaps, `fn_8003F728` = mem_create_exp_heap, `fn_8003F730` = render
 * init, `render_mode_copy` = GXRenderModeObj copy, `fn_8003F9E4` = TV-mode re-init, `fn_8003FCCC` = GX/VI setup,
 *
 * DATA (Matching). The unit owns `.data` 0x8057C820-0x8057C880 (the `"main.cpp"` `OSPanic` file name and the
 * three report strings, string literals under a file-scope `#pragma pool_data off`: retail addresses each one by
 * name, the pooled base costs `fn_8003F730` one hoisted `lis`/`addi`), `.sdata` (`vi_black_pending`,
 * `set_widemode_param`, `now_brightness`), `.sbss` (the 27 globals at the foot of the file, in address order) and
 * `.sdata2` (the ten float literals in first-use order, then MWCC's two int->float constants where the converting
 * functions are compiled).  `.data` starts at 0x8057C820, the section's first byte, which the old claim left out.
 * The `.bss` head 0x80658500-0x80658540 (the adjusted `GXRenderModeObj` `fn_8003F730` builds) is still addressed
 * through the linker's `_f_bss` and is not claimed.  The nine functions and the one array retail keeps
 * force-active with no caller are `__declspec(export)`.
 *
 * Flags - measured this batch against `build/RMHE08/obj/main.o`, all of it per-library for `main` (never
 * `cflags_base`):
 *   * `-O4,p` -> `-O3`. Decisive: `-O4,p` gives `main` 71.12 %, `fn_8003FC64` 65.62 %,
 *     `change_widemode_req__FUc` 58.00 %, `fn_8003F58C` 79.78 %; `-O3` gives 96.70 / 99.58 / 100 / 90.81.
 *   * **no `-func_align` flag is needed**: `-O3` already packs functions on 4 B, so the target's starts
 *     (`fn_8003F20C` at .text+0xC, `main` at +0x18, `SetSystemVcnt__Fl` at +0x30C) come out right. The
 *     `-O4,p` alternative would have needed `-func_align 4`, since `-O4,p` implies `-func_align 16`
 *     (+0x10/+0x20 there) - one more reason `-O3` is the retail setting.
 *   * `-inline off` -> **`-inline noauto`** (or plain `-inline on`, this compiler's default). With
 *     `-inline auto` (cflags_base's) the retail call to `fn_8003F554` inside `fn_8003F52C`/`fn_8003F564` is
 *     inlined (74.00 % on both, 48 B vs 40 B) and `change_widemode_req__FUc` is inlined into
 *     `change_widemode_req_default__Fv` (21.18 %); `-inline off` *and* `-inline noauto` both put them back at
 *     100 %. The two are not equivalent for `render_mode_copy`: its body is the retail aggregate
 *     `GXRenderModeObj` copy, which MWCC lowers to a call to the implicitly-*inline* copy-assignment
 *     operator under `-inline off` (4 B `bl`, 0.98 %) and inlines under `-inline noauto` (164 B, 100.00 %).
 *     Measured on the whole unit, `-inline noauto` moves nothing else (main 96.70, fn_8003F58C 90.81,
 *     fn_8003FC64 99.58, every other function unchanged), so `cflags_main` carries `-inline noauto` and
 *     `render_mode_copy` is at 100 %.
 *   * `-use_lmw_stmw` stays **off**: the target's 4728 B `.text` has no `lmw`/`stmw` at all (objdump), and
 *     `-use_lmw_stmw on` measures byte-identical to off.
 *
 * Load-bearing source shapes:
 *   * `.text` is the plain default section - no pragma here, unlike the `.init` units.
 *   * the unnamed `fn_*` entries are `extern "C"`: their map names are unmangled while the file is C++
 *     (`SetSystemVcnt__Fl`, `change_widemode_req__FUc`, `get_tv_mode__Fv`, `hbm_InitGX__Fv` are the mangled
 *     ones and are written by their *source* names so the compiler emits the map's spelling), so a plain C++
 *     definition of `fn_8003F200` would emit `fn_8003F200__Fv` and objdiff would pair nothing.
 *   * `#pragma peephole off` is scoped, and scoped per statement range. The peephole is what removes
 *     several retail shapes: the dead sign-extend of `change_widemode_req`'s byte parameter, that function's
 *     `srwi`+`clrlwi` fusion into one `rlwinm`, `clrlwi r0,r0,31; cmpwi r0,0` -> the record form `clrlwi.` in
 *     `fn_8003FE30`, the `clrlwi r0,r3,24` retail keeps in front of `stb` in `fn_8003F730`, and the redundant
 *     `clrlwi r0,r0,16` an explicit `(s32)` float conversion leaves in front of a halfword store (`main` runs
 *     with the peephole off and writes those two conversions implicitly). In `main` it is the state at the
 *     function's closing brace that decides the loop's `&system_w` pair: an off/reset pair inside the body
 *     leaves it coalesced. It also fuses the *second* `lis r0,0x4330` of the two
 *     int->float conversion temps in `fn_8003FEBC`/`frame_copy_display` away, so those two run with it off - each is
 *     then the target's own 220 B/428 B (98.00 -> 99.82 %, 99.02 -> 99.95 %).
 *   * a pragma region is **not local**: moving that `reset` down from before `fn_8003FEBC` to before
 *     `frame_swap_wait` also flipped `screen_aspect_get`/`fn_80040360` from our coalesced `lis r31` to retail's
 *     scratch `lis r3` (99.52/99.47 -> 100 %) without touching any other function. Adding anything earlier
 *     in this file can move a later function's register tie-break, so re-measure the whole unit.
 *   * the reset can also sit *inside* a function: `fn_8003F9E4`'s head needs the truncation kept (peephole
 *     off) but its `Screen_w` tail and the trailing `stb r31, wide_mode` need it removed (peephole on).
 *     `#pragma peephole off` is the only spelling this compiler honours (`opt_peephole`/`peep` parse but do
 *     nothing).
 *   * the unit's extab/extabindex are emitted by the lib's -Cpp_exceptions on: the target carries extab 0x90 +
 *     extabindex 0xD8 (18 unwind-only records, one per framed function) and our object emitted none. With the
 *     flag both sections equal the target's exactly and no function's .text moves.
 *   * `main`'s loop shape - four per-frame calls, three `system_w` byte polls, the two latch polls, the three
 *     function-pointer calls through `system_w`, and the two trailing `if`s - is what puts every `continue`
 *     on the loop head and keeps `&system_w` and the constant `1` in r31/r30.
 *   * `system_vcnt` is a **signed** 32-bit global: retail converts it with the `xoris`/`0x4330000080000000`
 *     (signed) idiom, not the `0x4330000000000000` (unsigned) one - MWCC emits them the opposite way round
 *     from the obvious guess, so `u32` there costs 2 instructions and `lfd`s the wrong constant. The same
 *     holds for `retrace_count` and for `GetSystemVcnt`'s return: the two frame-wait loops compare with `cmpw`
 *     (signed), and declaring them `u32` costs `cmplw` + a REPLACE row (`frame_swap_wait` 92.97 -> 100.00 %).
 *   * the TV-standard chains in `fn_8003F730`/`fn_8003F9E4` are `switch`es, not `if`/`else if` chains: MWCC
 *     lays a switch out as all the tests first (`beq` off to each case block) and the blocks after them,
 *     while an `if`/`else if` chain inlines the first block right after its test. That one shape is worth
 *     `fn_8003F730` 89.36 -> 96.25 % and `fn_8003F9E4` 85.70 -> 92.75 %.
 *   * a value that has to survive a call lives in a *named* local, because the compiler then cannot
 *     rematerialise it into a volatile register: `GXRenderModeObj* mode = Rmode;` in `fn_8003FEBC`
 *     (92.00 -> 98.00 %) and `u32 ticks = (OS_BUS_CLOCK >> 2) / 1000;` inside `frame_swap_wait`'s wait loops
 *     (argument-setup order: retail computes the tick count before the `li r3,0`).
 *   * the `Screen_w` block reads and writes a *local* base pointer (`ScreenWork* sw = &Screen_w;`) in both
 *     `main` and `fn_8003F9E4`: one live range across the `if`/`else` merge keeps the base in retail's r4 for
 *     the tail stores instead of re-materialising `lis r3; addi r3` there (+2 instructions, the whole 8 B
 *     overshoot of both functions). `main` 96.70 -> 99.91 %, `fn_8003F9E4` 95.73 -> 100 %.
 *   * `GXSetCopyClear` takes its 4-byte clear colour **by value** (`GXColor`), not by pointer. With the
 *     by-value aggregate MWCC passes its address and keeps the zero in a callee-saved register from the
 *     definition to the call (`li r31,0` at the top, `stw r31,8(r1)` at the call), which is retail's
 *     `fn_8003FCCC`: 0x30 frame with r31 saved. Taking `&clearColor` explicitly instead makes the local
 *     memory-resident and stores it at the definition (0x20 frame, 8 B short). The SDK's own `__GXInitGX`
 *     (0x804B3C38) shows the same shape.
 *   * `fn_8003F620`'s second framebuffer is written as `frame_buffers[1] = (u32)frame_buffers[0] + 0xA5000;`
 *     - reading the base back through the global keeps it in a register and gives retail's
 *     `addis`+`addi` delta pair; folding the two literals costs 4 ARG rows (98.92 -> 100.00 %).
 *   * `OSSetPeriodicAlarm(alarm, s64 start, s64 period, handler)` passes each 64-bit value in an odd/even pair
 *     (r5:r6, r7:r8; r4 stays unused), so the retail call is `(&alarm, OSGetTime(), 0xF7314, fn_8003F52C)`.
 *
 * All 47 functions are written (address order, .text 0x8003F200-0x80040478): F200, F20C, F218(main), F4D8,
 * F50C, F524, F52C, F554, F564, F58C, F620, F728, F730, F940, F9E4, FBE8, FBFC, FC04, FC48, FC50, FC58,
 * FC5C, FC64, FCC4, FCCC, FE20, FE24, FE30, FEBC, FF98, 40144, 4026C, 40274, 40280, 4028C, 4029C,
 * get_ScreenSize, 4030C, 40360, 403AC, ck_WideMode, 403DC, 403F8, 40414, 4041C, 40420, 40460. Nothing is
 * left to add: 39 of the 47 are at 100 % and the residuals below are what keeps the rest off 100 %.
 *
 * Residual (all measured with the committed `cflags_main`, i.e. `-O3 -inline noauto`; the five functions
 * whose `.text` sizes were wrong now match the target's size exactly):
 *   * `main` 100 % (was 99.94 %): a scoped `#pragma peephole off` over the function. With the peephole on, the
 *     loop's `&system_w` comes out as `lis r31; addi r31,r31` where retail forms the high half in scratch r3
 *     (`lis r3; addi r31,r3`). With it off, the two visible-width stores are written as the implicit
 *     conversion `sw->visible_width = fb;` (an explicit `(s32)fb` leaves a `clrlwi r0,r0,16` in front of each
 *     `sth` once the peephole no longer removes it).
 *   * `fn_8003F58C` 100 %: a scoped `#pragma peephole off` (retail loads the alarm start `r5` before `r6` and builds the
 *     handler address in `r4`) with an `s32` parameter (a `u8` one then adds a `clrlwi` retail does not have).
 *   * `fn_8003F730` 100 % (was 99.66 %): retail's `arg != 0` arm jumps past the `OSReport` and the
 *     `Rmode = _f_bss` store of the `else` arm (the `b` lands on the `sc_aspect_ratio` load), so `OSReport` and that
 *     store sit inside the `else`; the old source reported the mode on both paths. The PAL case reads the three
 *     mode fields back through `Rmode` (retail reloads the global after the store; 97.50 -> 99.66 % earlier).
 *     `fn_8003F9E4` keeps the direct spelling (the `Rmode` one measures 97.86 there). The `VIGetScanMode` and
 *     `WPADGetStatus` calls carry their real names (the map names 0x804E8D40 and 0x804ED620; the headers cannot be
 *     included here, they redefine `GXRenderModeObj`/`OSAlarm`).
 *   * `fn_8003FC64` 100 % (was 99.58 %): the same scoped `#pragma peephole off` gives retail's scratch `lis r3` for
 *     the `warning_counts` base, and the first parameter is `s32` (a `u8` adds a `clrlwi r4,r0,24` before the
 *     variadic `OSReport` that retail does not have; the same finding as `fn_8003F58C`).
 */

#include "types.h"
#include "main.h"                /* `_MH_VEC2` (rule 1: the owner's header) */
#include "gx.h"                  /* the SDK colour record `GXColor` (rule 1) */
#include "RVLGX/GXSetZCompLoc.h"
#include "MEM/mem.h"               /* `MEMAllocator` (rule 1) */
#include "OS/OSReset.h"             /* `OSShutdownSystem`, owned by OS/OSReset.c (rule 2) */
#include "mh3_pad/Screen_w.h"      /* `ScreenWork`/`Screen_w`, owned by mh3_pad.cpp (rule 1/2) */
#include "unsplit/unknown.h"     /* `system_w`/`SystemWork` (undecided module, rule 1/2) */
#include "Runtime.PPCEABI.H/memset.h" /* owned by Runtime.PPCEABI.H/memset.c (rule 2) */
#include "sound/fn_800D7F54.h"   /* owned by sound/fn_800D7F54.cpp (rule 2) */
#include "menu/movie.h"           /* system_shutdown_prepare (rule 2) */
#include "Rmode.h"                /* Rmode, defined here (rule 2) */
#include "dvd_drive_status.h"     /* dvd_drive_status, reset_request, shutdown_request, defined here (rule 2) */
#include "OS/OSStateTM.h"         /* OSSetResetCallback, OSSetPowerCallback (rule 2) */

#pragma pool_data off /* each string is reached by name, never through a shared .data anchor (playbook 194) */


/* The active render mode (`GXRenderModeObj`), the SDK's own layout: the 4-byte TV mode, the 7 16-bit
 * geometry fields, then the interlace/field/AA bytes, the 12x2 sample pattern and the 7-byte V filter.
 * Its padding stays implicit: gx/GXRenderModeObj.h's explicit pad members would add a copy to render_mode_copy's
 * memberwise aggregate copy. */
typedef struct GXRenderModeObj {
    u32 viTVMode;
    u16 fbWidth;
    u16 efbHeight;
    u16 xfbHeight;
    u16 viXOrigin;
    u16 viYOrigin;
    u16 viWidth;
    u16 viHeight;
    u32 xfbMode;
    u8 field_rendering;
    u8 aa;
    u8 sample_pattern[12][2];
    u8 vfilter[7];
} GXRenderModeObj;


/* The SDK alarm record (Dolphin `OSAlarm`, 0x30 B). */
typedef struct OSAlarm {
    /* +0x00 */ void* handler;
    /* +0x04 */ u32 tag;
    /* +0x08 */ u64 fire;
    /* +0x10 */ OSAlarm* prev;
    /* +0x14 */ OSAlarm* next;
    /* +0x18 */ u64 period;
    /* +0x20 */ u64 start;
    /* +0x28 */ void* userData;
    /* +0x2C */ u8 pad_0x2c[4];
} OSAlarm; /* size: 0x30 */

extern MEMAllocator main_heap_allocator;
extern OSAlarm vi_clock_alarm;
extern u32 mem1_arena_bounds[3];
extern u32 mem2_arena_bounds[3];
extern u32 warning_counts[8];


/* The game/system state block `system_w` (0xA5C B) comes from `unsplit/unknown.h`: its module
 * is undecided (no `.bss` range is registered), so the type and the declaration live there (rule 1/2). */

extern char _f_bss[];

/* The unit's own `.sbss`/`.sdata` globals, defined at the foot of the file in address order (`Rmode`,
 * `dvd_drive_status`, `reset_request` and `shutdown_request` are declared by `Rmode.h`/`dvd_drive_status.h`). */
extern u32 gx_fifo_base;
extern u32 gx_fifo;
extern void* frame_buffers[2];
extern void* frame_buffer_next;
extern u32 frame_buffer_index;
extern u8 sc_progressive_mode;
extern u8 sc_aspect_ratio;
extern u8 sc_language;
extern u8 vi_tv_format;
extern u8 tv_mode;
extern u8 vi_dtv_status;
extern void* main_exp_heap;
extern u32 main_exp_heap_size;
extern u8 set_widemode_flag;
extern u8 wide_mode;
extern u16 vi_x_origin;
extern u16 vi_y_origin;
extern s32 system_vcnt;
extern s32 retrace_count;
extern u8 vi_trap_filter;
extern u32 restart;
extern void* main_exp_heap_base;
extern u32 mem1_game_arena_size;
extern u8 vi_black_pending;
extern char set_widemode_param;
extern f32 now_brightness;

/* The other units' heaps `fn_8003F620` creates. */
extern void* wpad_mem2_heap;
extern void* snd_exp_heap;
extern GXRenderModeObj GXNtsc480IntDf;
extern GXRenderModeObj GXNtsc480ProgSoft;
extern GXRenderModeObj GXPal528IntDf;

/* --- the SDK and runtime entry points this unit's init/video helpers call --- */
extern "C" void* OSGetMEM1ArenaLo(void);
extern "C" void* OSGetMEM1ArenaHi(void);
extern "C" void* OSGetMEM2ArenaLo(void);
extern "C" void* OSGetMEM2ArenaHi(void);
extern "C" void OSSetMEM1ArenaLo(void* lo);
extern "C" void MEMInitAllocatorForExpHeap(void* allocator, void* heap, int align);
extern "C" u8 SCGetProgressiveMode(void);
extern "C" u8 SCGetAspectRatio(void);
extern "C" u8 SCGetLanguage(void);
extern "C" u32 VIGetDTVStatus(void);
extern "C" u32 VIGetScanMode(void);
extern "C" u32 VIGetTvFormat(void);
extern "C" void VIInit(void);
extern "C" s32 WPADGetStatus(void); /* owned by WPAD/wpad.cpp; its header redefines OSAlarm here */
extern "C" void OSPanic(const char* file, int line, const char* msg, ...);
extern "C" void OSReport(const char* fmt, ...);
extern "C" void GXAdjustForOverscan(void* src, void* dst, u16 offset, u16 size);
extern "C" void render_mode_copy(GXRenderModeObj* dst, GXRenderModeObj* src);
extern "C" u32 GXInit(void* base, u32 size);
extern "C" void GXSetViewportJitter(f32, f32, f32, f32, f32, f32);
extern "C" void GXSetViewport(f32, f32, f32, f32, f32, f32);
extern "C" void GXSetScissor(u32, u32, u32, u32);
/* The SDK clear-colour record `GXColor` comes from `gx.h` (rule 1). */
extern "C" void GXSetCopyClear(GXColor clr, u32 mask);
extern "C" void GXSetDispCopySrc(u32, u32, u32, u32);
extern "C" void GXSetDispCopyDst(u32, u32);
extern "C" void GXGetYScaleFactor(u32, u32);
extern "C" void GXSetDispCopyYScale(void);
extern "C" void GXSetCopyFilter(u8 aa, u8* pattern, u32 enable, u8* filter);
extern "C" void GXSetDispCopyGamma(u32);
extern "C" void GXSetPixelFmt(u32, u32);
extern "C" void GXCopyDisp(void* fb, u32);
extern "C" void GXDrawDone(void);
extern "C" void GXSetDrawDoneCallback(void*);
extern "C" void VIConfigure(void*);
extern "C" void VISetNextFrameBuffer(void*);
extern "C" void VIGetNextField(void);
extern "C" void GXInvalidateVtxCache(void);
extern "C" void GXInvalidateTexAll(void);
extern "C" void GXSetAlphaCompare(u32, u32, u32, u32, u32);
extern "C" void GXSetZMode(u32, u32, u32);
extern "C" void GXSetAlphaUpdate(u32);
extern "C" void VISetBlack(u32);
extern "C" void VIFlush(void);
extern "C" void VIWaitForRetrace(void);
extern "C" void VISetTrapFilter(u8);
extern "C" void PPCSync(void);
extern "C" void OSSleepTicks(u32, u32);
#include "ef/fn_800CDB2C.h" /* my_player_no (the owner, `ef/system_core.cpp`) */

/* The bus clock lives in the DOL header at a fixed address; the frame wait converts it to ticks. */
#define OS_BUS_CLOCK (*(volatile u32*)0x800000F8)

extern "C" void OSInit(void);
extern "C" void DVDInit(void);
extern "C" void NANDInit(void);
extern "C" void OSRestart(u32 resetCode);
/* memset comes from Runtime.PPCEABI.H/memset.h (rule 2). */

extern "C" void fn_8003F4D8(void);
extern "C" void fn_8003F58C(s32 arg);
extern "C" void fn_8003F620(void);
extern "C" void* fn_8003F728(void* startAddress, u32 size);
extern "C" void fn_8003F730(s32 arg);
extern "C" void fn_8003FCCC(void);
extern "C" void fn_8003FE24(void);
extern "C" void fn_8003FE30(void);
extern "C" void fn_8003FEBC(void);
extern "C" void frame_copy_display(void);
extern "C" void frame_swap_wait(void);
extern "C" void rso_overlay_boot(void);
extern "C" void rso_pool_reset(void);
extern "C" void lang_index_set(void);
extern "C" void pad_motor_stop_all(void);
extern "C" void game_system_init(void);
extern "C" void game_frame_run(void);

/* C++ symbols: declared by their real (unmangled) source names so the compiler emits the map's mangled
 * forms, exactly as the retail callers do. */
extern void SetSystemVcnt(long vcnt);
extern void bgm_stop_all(void);

/* Raises the video-mode-change latch the game loop polls. */
extern "C" __declspec(export) void fn_8003F200(void)
{
    reset_request = 1;
}

/* Raises the restart-requested latch the game loop polls. */
extern "C" void fn_8003F20C(void)
{
    shutdown_request = 1;
}

#pragma push
#pragma peephole off
int main(void)
{
    fn_8003F4D8();
    OSInit();
    DVDInit();
    VIInit();
    fn_8003F730(0);
    fn_8003F620();
    fn_8003FCCC();
    fn_8003FE30();
    fn_8003F58C(tv_mode);
    SetSystemVcnt(2);
    fn_8003FE24();

    ScreenWork* sw = &Screen_w;
    sw->width = 640;
    sw->height = 448;
    if (sc_aspect_ratio == 1) {
        f32 fb = 854.0f;
        sw->width_f = fb;
        sw->height_f = 480.0f;
        sw->aspect = 1.7777778f;
        sw->visible_width = fb;
        sw->visible_height = Rmode->efbHeight;
        sw->wide_mode = 1;
    } else {
        f32 fb = 640.0f;
        sw->width_f = fb;
        sw->height_f = 480.0f;
        sw->aspect = 1.3333334f;
        sw->wide_mode = 0;
        sw->visible_width = fb;
        sw->visible_height = Rmode->efbHeight;
    }
    sw->frame_divisor = system_vcnt;
    sw->frame_scale = 60.0f / (f32)system_vcnt;
    sw->flag_0x18 = sc_progressive_mode;
    sw->margin_x = 16.0f;
    sw->margin_y = 20.0f;
    sw->inner_width = sw->width_f - sw->margin_x;
    sw->inner_height = sw->height_f - sw->margin_y;

    OSSetResetCallback(fn_8003F200);
    OSSetPowerCallback(fn_8003F20C);
    reset_request = 0;
    shutdown_request = 0;
    NANDInit();
    memset(&system_w, 0, 2652);
    system_w.unk2147 = 0xFF;
    system_w.unk2148 = 0xFF;
    system_w.unk8 = 1;
    if ((u32)(sc_language - 1) <= 5) {
        system_w.language_0x01 = sc_language;
    } else {
        system_w.language_0x01 = 1;
    }

    lang_index_set();
    rso_overlay_boot();
    rso_pool_reset();
    game_system_init();

    while (1) {
        fn_8003FEBC();
        game_frame_run();
        frame_copy_display();
        frame_swap_wait();
        if (system_w.system_halt_0x871 != 0) {
            continue;
        }
        if (system_w.field_0x865 != 0) {
            continue;
        }
        if (system_w.nand_corrupt_0x931 != 0) {
            continue;
        }
        if (shutdown_request != 1 && reset_request != 1) {
            continue;
        }
        if (reset_request != 0) {
            if (system_w.pad_lock_ck_0x8d8() == 1) {
                system_w.unk2272();
                system_w.system_halt_0x871 = 1;
                continue;
            }
        }
        if (WPADGetStatus() == 3) {
            pad_motor_stop_all();
        }
        if (reset_request != 0 && system_w.unk2158 != 0) {
            system_w.unk2276();
        }
        sound_frame_entry();
        bgm_stop_all();
        system_shutdown_prepare();
        if (reset_request != 0) {
            OSRestart(restart);
        }
        if (shutdown_request != 0) {
            OSShutdownSystem();
        }
    }
}
#pragma pop

/* ---- 0x8003F4D8-0x8003F564: GQR/VI counters and the periodic wide-mode request ---- */


extern "C" u32 DVDGetDriveStatus(void);

/* Sets GQR2-GQR5 to the (4,4)...(7,7) quantisation pairs. */
asm void fn_8003F4D8(void)
{
    nofralloc
    li r3, 4
    oris r3, r3, 4
    mtspr 914, r3
    li r3, 5
    oris r3, r3, 5
    mtspr 915, r3
    li r3, 6
    oris r3, r3, 6
    mtspr 916, r3
    li r3, 7
    oris r3, r3, 7
    mtspr 917, r3
    blr
}

/* Stores the system VI clock counter, clamped to at least 1. */
void SetSystemVcnt(long vcnt)
{
    system_vcnt = (vcnt > 0) ? vcnt : 1;
}

/* Reads the system VI clock counter back. */
extern "C" s32 GetSystemVcnt(void)
{
    return system_vcnt;
}

extern "C" void fn_8003F554(void);

/* Latches the VI-clock alarm handle the periodic handler will install. */
extern "C" void fn_8003F52C(void)
{
    fn_8003F554();
    dvd_drive_status = DVDGetDriveStatus();
}

/* Bumps the periodic request counter. */
extern "C" void fn_8003F554(void)
{
    retrace_count++;
}

/* Latches the VI-clock alarm handle for the second periodic slot. */
extern "C" void fn_8003F564(void)
{
    fn_8003F554();
    dvd_drive_status = DVDGetDriveStatus();
}

/* ---- 0x8003F58C-0x8003F730: the periodic alarm and the memory arenas ---- */

/* owned by VI/vi.cpp; its header cannot be included here (it redefines GXRenderModeObj). */
typedef void (*VIRetraceCallback)(u32 retraceCount);
extern "C" VIRetraceCallback VISetPostRetraceCallback(VIRetraceCallback callback);
extern "C" void OSCancelAlarm(OSAlarm* alarm);
extern "C" s64 OSGetTime(void);
struct OSContext;
typedef void (*OSAlarmHandler)(OSAlarm* alarm, OSContext* context);
extern "C" void OSSetPeriodicAlarm(OSAlarm* alarm, s64 start, s64 period, OSAlarmHandler handler);
extern "C" void* MEMCreateExpHeapEx(void* startAddress, u32 size, u16 option);

#pragma push
#pragma peephole off
/* Arms or disarms the periodic alarm that keeps the VI-clock request counter running, and swaps the
 * audio DMA callback that services it. */
extern "C" void fn_8003F58C(s32 arg)
{
    VISetPostRetraceCallback(NULL);
    OSCancelAlarm(&vi_clock_alarm);
    if (arg == 0) {
        VISetPostRetraceCallback((VIRetraceCallback)fn_8003F564);
        OSCancelAlarm(&vi_clock_alarm);
    } else {
        VISetPostRetraceCallback(NULL);
        OSSetPeriodicAlarm(&vi_clock_alarm, OSGetTime(), 0xF7314, (OSAlarmHandler)fn_8003F52C);
    }
}
#pragma pop

/* Records the two memory arenas, carves the main exp heap out of MEM1 and the two MEM2 sub-heaps, and
 * installs the allocator that serves it. */
extern "C" void fn_8003F620(void)
{
    void* mem1Lo = OSGetMEM1ArenaLo();
    void* mem1Hi = OSGetMEM1ArenaHi();

    mem1_arena_bounds[0] = 0x80810000;
    mem1_arena_bounds[1] = (u32)mem1Lo;
    mem1_arena_bounds[2] = (u32)mem1Hi;
    gx_fifo_base = 0x80E2C600;
    frame_buffers[0] = (void*)0x80EAC600;
    frame_buffers[1] = (void*)((u32)frame_buffers[0] + 0xA5000);
    main_exp_heap_size = 0x1DF800;
    main_exp_heap_base = (void*)0x80C4CE00;

    void* heap = MEMCreateExpHeapEx((void*)0x80C4CE00, 0x1DF800, 4);
    main_exp_heap = heap;
    MEMInitAllocatorForExpHeap(&main_heap_allocator, heap, 8);
    mem1_game_arena_size = 0x43CE00;
    OSSetMEM1ArenaLo((void*)0x81700000);
    OSGetMEM1ArenaLo();

    void* mem2Lo = OSGetMEM2ArenaLo();
    void* mem2Hi = OSGetMEM2ArenaHi();
    mem2_arena_bounds[1] = (u32)mem2Lo;
    mem2_arena_bounds[2] = (u32)mem2Hi;
    wpad_mem2_heap = fn_8003F728((void*)0x90308000, 0x40000);
    snd_exp_heap = MEMCreateExpHeapEx((void*)0x92B78000, 0x80000, 4);
}

/* Creates an expansion heap over a raw memory range with the default (blocking) allocation mode. */
extern "C" void* fn_8003F728(void* startAddress, u32 size)
{
    return MEMCreateExpHeapEx(startAddress, size, 0);
}

#pragma peephole off

/* Reads the console's language/TV state, picks the render mode for the TV standard, copies it into the
 * unit's own render-mode object and publishes it. */
extern "C" void fn_8003F730(s32 arg)
{
    sc_progressive_mode = SCGetProgressiveMode();
    sc_aspect_ratio = SCGetAspectRatio();
    sc_language = SCGetLanguage();
    vi_dtv_status = VIGetDTVStatus();
    VIGetScanMode();
    vi_tv_format = VIGetTvFormat();
    tv_mode = 0;

    if (arg != 0) {
        render_mode_copy((GXRenderModeObj*)_f_bss, (GXRenderModeObj*)arg);
        Rmode = (GXRenderModeObj*)_f_bss;
    } else {
        if (sc_progressive_mode == 1 && vi_dtv_status == 1) {
            tv_mode = 0;
            Rmode = &GXNtsc480ProgSoft;
            GXAdjustForOverscan(&GXNtsc480ProgSoft, _f_bss, 0, 16);
            if (vi_tv_format != 0) {
                *(u32*)_f_bss = 22;
            }
        } else {
            switch (vi_tv_format) {
            case 0:
                tv_mode = 0;
                Rmode = &GXNtsc480IntDf;
                GXAdjustForOverscan(&GXNtsc480IntDf, _f_bss, 0, 16);
                break;
            case 5:
                tv_mode = 0;
                Rmode = &GXNtsc480IntDf;
                GXAdjustForOverscan(&GXNtsc480IntDf, _f_bss, 0, 16);
                *(u32*)_f_bss = 20;
                break;
            case 1:
                tv_mode = 1;
                Rmode = &GXPal528IntDf;
                GXAdjustForOverscan(&GXPal528IntDf, _f_bss, 0, 40);
                ((GXRenderModeObj*)_f_bss)->xfbHeight = Rmode->xfbHeight;
                ((GXRenderModeObj*)_f_bss)->viYOrigin = Rmode->viYOrigin;
                ((GXRenderModeObj*)_f_bss)->viHeight = Rmode->viHeight;
                break;
            default:
                OSPanic("main.cpp", 749, "RenderInit: invalid TV format\n");
            }
        }
        OSReport("RenderInit: %x\n", *(u32*)_f_bss);
        Rmode = (GXRenderModeObj*)_f_bss;
    }

    wide_mode = (sc_aspect_ratio == 1);
    vi_x_origin = Rmode->viXOrigin;
    vi_y_origin = Rmode->viYOrigin;
}

#pragma peephole reset

/* Copies one render-mode object over another. */
extern "C" void render_mode_copy(GXRenderModeObj* dst, GXRenderModeObj* src)
{
    *dst = *src;
}

#pragma peephole off

/* Re-applies a video mode: rebuilds the mode object for the console's TV standard, pushes the two
 * geometry fields into the active render mode and recomputes the screen geometry. */
extern "C" void fn_8003F9E4(u32 arg)
{
    GXRenderModeObj mode;

    if ((u8)arg == wide_mode) {
        return;
    }
    if (sc_progressive_mode == 1) {
        GXAdjustForOverscan(&GXNtsc480ProgSoft, &mode, 0, 16);
        if (vi_tv_format != 0) {
            *(u32*)&mode = 22;
        }
    } else {
        switch (vi_tv_format) {
        case 0:
            GXAdjustForOverscan(&GXNtsc480IntDf, &mode, 0, 16);
            break;
        case 5:
            GXAdjustForOverscan(&GXNtsc480IntDf, &mode, 0, 16);
            *(u32*)&mode = 20;
            break;
        case 1:
            GXAdjustForOverscan(&GXPal528IntDf, &mode, 0, 40);
            mode.xfbHeight = GXPal528IntDf.xfbHeight;
            mode.viYOrigin = GXPal528IntDf.viYOrigin;
            mode.viHeight = GXPal528IntDf.viHeight;
            break;
        default:
            return;
        }
    }

#pragma peephole reset

    Rmode->viWidth = mode.viWidth;
    Rmode->viXOrigin = mode.viXOrigin;
    VIConfigure(Rmode);

    ScreenWork* sw = &Screen_w;
    sw->width = 640;
    sw->height = 448;
    if ((u8)arg == 1) {
        f32 fb = 854.0f;
        sw->width_f = fb;
        sw->height_f = 480.0f;
        sw->aspect = 1.7777778f;
        sw->visible_width = fb;
        sw->visible_height = Rmode->efbHeight;
        sw->wide_mode = 1;
    } else {
        f32 fb = 640.0f;
        sw->width_f = fb;
        sw->height_f = 480.0f;
        sw->aspect = 1.3333334f;
        sw->wide_mode = 0;
        sw->visible_width = fb;
        sw->visible_height = Rmode->efbHeight;
    }
    sw->margin_x = 16.0f;
    sw->margin_y = 20.0f;
    sw->inner_width = sw->width_f - sw->margin_x;
    sw->inner_height = sw->height_f - sw->margin_y;
    wide_mode = arg;
}

#pragma peephole reset

/* ---- 0x8003FBE8-0x8003FCC8: wide mode / brightness / TV-mode accessors ---- */


extern "C" void OSReport(const char* fmt, ...);
extern "C" void GXSetColorUpdate(int enable);

/* Scoped peephole-off for this and the next function - evidence in the file header. */
#pragma peephole off

/* Requests a video-mode change; the flag is polled by the game loop and the parameter remembers the
 * requested mode. */
void change_widemode_req(unsigned char param)
{
    set_widemode_flag = 1;
    set_widemode_param = param;
}

/* Reports whether a video-mode change was requested. */
u8 check_change_widemode_flag(void)
{
    return set_widemode_flag;
}

/* Requests the default (ntsc/pal) video mode for the console's TV standard. */
u8 change_widemode_req_default(void)
{
    u8 mode = (sc_aspect_ratio == 1);
    change_widemode_req(mode);
    return mode;
}

#pragma peephole reset

/* Reads the screen brightness the game is currently using. */
extern "C" __declspec(export) f32 fn_8003FC48(void)
{
    return now_brightness;
}

/* Sets the screen brightness. */
void set_now_brightness(float brightness)
{
    now_brightness = brightness;
}

/* Empty; the retail object defines the symbol as a bare return. */
extern "C" __declspec(export) void fn_8003FC58(void)
{
}

/* Reads the TV standard detected at boot. */
u8 get_tv_mode(void)
{
    return tv_mode;
}

/* Logs a warning and counts it per warning id. */
#pragma push
#pragma peephole off
extern "C" __declspec(export) void fn_8003FC64(s32 arg, u32 id, u32 value)
{
    OSReport("Level %d, Warning %d: %s\n", arg, id, value);
    warning_counts[id]++;
}
#pragma pop

/* Enables GX colour output. */
void hbm_InitGX(void)
{
    GXSetColorUpdate(1);
}

/* ---- 0x8003FCCC-0x8004035C: the per-frame GX/VI setup and the screen-geometry accessors ---- */

/* Brings GX up for the active render mode: initialises the FIFO, sets the projection and copy
 * configuration from the render-mode object, then binds both framebuffers. */
extern "C" void fn_8003FCCC(void)
{
    GXColor clearColor = { 0, 0, 0, 0 };

    gx_fifo = GXInit((void*)gx_fifo_base, 0x80000);

    GXSetViewport(0.0f, 0.0f, (f32)Rmode->fbWidth, (f32)Rmode->efbHeight,
                0.0f, 1.0f);
    GXSetScissor(0, 0, Rmode->fbWidth, Rmode->efbHeight);

    GXSetCopyClear(clearColor, 0xFFFFFF);

    GXSetDispCopySrc(0, 0, Rmode->fbWidth, Rmode->efbHeight);
    GXSetDispCopyDst(Rmode->fbWidth, Rmode->xfbHeight);
    GXSetCopyFilter(Rmode->aa, Rmode->sample_pattern[0], 1, Rmode->vfilter);
    GXSetDispCopyGamma(0);
    GXSetZCompLoc(0);
    if (Rmode->aa != 0) {
        GXSetPixelFmt(2, 0);
    } else {
        GXSetPixelFmt(0, 0);
    }
    GXCopyDisp(frame_buffers[0], 1);
    GXCopyDisp(frame_buffers[0], 0);
    GXCopyDisp(frame_buffers[1], 0);
    GXDrawDone();
}

/* Empty; the retail object defines the symbol as a bare return. */
extern "C" void fn_8003FE20(void)
{
}

/* Installs the empty callback above as the GX draw-done handler. */
extern "C" void fn_8003FE24(void)
{
    GXSetDrawDoneCallback((void*)fn_8003FE20);
}

#pragma peephole off

/* Swaps to the other framebuffer: sets the display copy source for it, flushes, and waits for a
 * field if the mode is interlaced. */
extern "C" void fn_8003FE30(void)
{
    GXGetYScaleFactor(Rmode->efbHeight, Rmode->xfbHeight);
    GXSetDispCopyYScale();
    VIConfigure(Rmode);
    VISetNextFrameBuffer(frame_buffers[frame_buffer_index]);
    frame_buffer_index ^= 1;
    frame_buffer_next = frame_buffers[frame_buffer_index];
    VIFlush();
    VIWaitForRetrace();
    if ((Rmode->viTVMode & 1) != 0) {
        VIWaitForRetrace();
    }
}

#pragma peephole off

/* Sets the copy/projection state that the frame's first draw needs, and clears the texture cache. */
extern "C" void fn_8003FEBC(void)
{
    GXRenderModeObj* mode = Rmode;

    if (mode->field_rendering != 0) {
        VIGetNextField();
        GXSetViewportJitter(0.0f, 0.0f, (f32)mode->fbWidth, (f32)mode->efbHeight,
                    0.0f, 1.0f);
    } else {
        GXSetViewport(0.0f, 0.0f, (f32)mode->fbWidth, (f32)mode->efbHeight,
                    0.0f, 1.0f);
    }
    GXInvalidateVtxCache();
    GXInvalidateTexAll();
    GXSetAlphaCompare(7, 0, 1, 7, 0);
}

/* Per-frame GX setup: depth/alpha/colour state, then the copy filter rebuilt from the current
 * brightness scale and the render-mode V filter, and finally the other framebuffer. */
extern "C" void frame_copy_display(void)
{
    GXSetZMode(1, 3, 1);
    GXSetAlphaUpdate(1);
    GXSetColorUpdate(1);

    f32 scale = (system_w.screen_tex_mode_0x86F == 2) ? 1.0f : now_brightness;
    u8 filter[7];
    for (int i = 0; i < 7; i++) {
        filter[i] = (u8)(scale * (f32)Rmode->vfilter[i]);
    }
    GXSetCopyFilter(Rmode->aa, Rmode->sample_pattern[0], 1, filter);

    GXCopyDisp(frame_buffer_next, 1);
    GXSetCopyFilter(Rmode->aa, Rmode->sample_pattern[0], 1, Rmode->vfilter);
    GXDrawDone();
}

#pragma peephole reset

/* Waits for the pending VI requests, presents the frame, applies a queued video-mode change and then
 * waits out the second half of the frame before flipping the framebuffer. */
extern "C" void frame_swap_wait(void)
{
    while (retrace_count < GetSystemVcnt() - 1) {
        u32 ticks = (OS_BUS_CLOCK >> 2) / 1000;
        OSSleepTicks(0, ticks);
    }
    VISetNextFrameBuffer(frame_buffer_next);
    if (vi_black_pending != 0) {
        VISetBlack(0);
        vi_black_pending = 0;
    }
    if (set_widemode_flag != 0) {
        fn_8003F9E4((u8)set_widemode_param);
        set_widemode_flag = 0;
        set_widemode_param = -1;
    }
    VIFlush();
    VISetTrapFilter(vi_trap_filter);
    frame_buffer_index ^= 1;
    frame_buffer_next = frame_buffers[frame_buffer_index];
    PPCSync();
    while (retrace_count < GetSystemVcnt()) {
        u32 ticks = (OS_BUS_CLOCK >> 2) / 1000;
        OSSleepTicks(0, ticks);
    }
    frame_counter++;
    retrace_count = 0;
}

/* The framebuffer the next frame will draw into. */
extern "C" void* vi_next_frame_buffer(void)
{
    return frame_buffer_next;
}

/* The active framebuffer width. */
extern "C" u16 rmode_fb_width_get(void)
{
    return Rmode->fbWidth;
}

/* The active EFB height. */
extern "C" u16 rmode_efb_height_get(void)
{
    return Rmode->efbHeight;
}

/* The screen's visible origin pair. */
extern "C" u16* fn_8004028C(void)
{
    return &Screen_w.visible_width;
}

/* The aspect ratio the current draw should use: the per-player one while the screen is split, the
 * plain screen aspect otherwise. */
extern "C" f32 screen_aspect_get(void)
{
    if (Screen_w.split_mode != 0) {
        return Screen_w.player_aspect[(s8)my_player_no()];
    }
    return Screen_w.aspect;
}

/* Writes the screen size the game is rendering at into `v`. */
void get_ScreenSize(_MH_VEC2* v)
{
    v->x = Screen_w.width_f;
    v->y = Screen_w.height_f;
}

/* Writes the screen size as floats, signed, for the display-list paths that need a float size. */
extern "C" void screen_size_float_get(_MH_VEC2* v)
{
    v->x = (f32)(s16)Screen_w.width;
    v->y = (f32)(s16)Screen_w.height;
}

/* ---- 0x80040360-0x80040478: the screen-size accessors and the game's expansion-heap allocator ---- */

extern "C" void* MEMAllocFromExpHeapEx(void* heap, u32 size, u32 align);
extern "C" void MEMFreeToExpHeap(void* heap, void* block);
extern "C" void copyVec2(_MH_VEC2* dst, const _MH_VEC2* src);

/* Copies the two screen-size rectangles out of the calibration block. */
extern "C" __declspec(export) void fn_80040360(_MH_VEC2* dst)
{
    copyVec2(&dst[0], (const _MH_VEC2*)&Screen_w.margin_x);
    copyVec2(&dst[1], (const _MH_VEC2*)&Screen_w.inner_width);
}

/* Copies one screen-size rectangle. */
extern "C" void copyVec2(_MH_VEC2* dst, const _MH_VEC2* src)
{
    dst->x = src->x;
    dst->y = src->y;
}

/* Reports whether the console is running in wide mode. */
int ck_WideMode(void)
{
    return Screen_w.wide_mode != 0;
}

/* Reports whether the calibration block's wide-mode flag is set. */
extern "C" __declspec(export) u32 fn_800403DC(void)
{
    return Screen_w.flag_0x18 != 0;
}

/* Reports whether the calibration block's third flag is set. */
extern "C" u32 screen_split_ck(void)
{
    return Screen_w.split_mode != 0;
}

/* Returns 0; the retail object defines the symbol as a constant load. */
extern "C" __declspec(export) u32 fn_80040414(void)
{
    return 0;
}

/* Empty; the retail object defines the symbol as a bare return. */
extern "C" __declspec(export) void fn_8004041C(void)
{
}

/* Allocates `size` bytes, 8-aligned, from the expansion heap. */
extern "C" void* fn_80040420(u32 size)
{
    void* block = NULL;
    if (size != 0) {
        block = MEMAllocFromExpHeapEx(main_exp_heap, size, 8);
    }
    return block;
}

/* Returns a block to the expansion heap. */
extern "C" void fn_80040460(void* block)
{
    if (block != NULL) {
        MEMFreeToExpHeap(main_exp_heap, block);
    }
}

/* This unit's own `.bss` (`splits.txt` `.bss 0x80658540..0x806585B8`), in address order.  Defined at the foot of
 * the file, after every use: with the definitions above the bodies MWCC folds these addresses into one section
 * base plus displacements, where the target emits a `lis`/`addi` pair per symbol (fn_8003F620 88.5 %). */
MEMAllocator main_heap_allocator;   /* +0x80658540: allocator over the main MEM1 exp heap (align 8) */
OSAlarm vi_clock_alarm;             /* +0x80658550: periodic alarm of `fn_8003F58C` */
u32 mem1_arena_bounds[3];           /* +0x80658580: {0x80810000, MEM1 arena lo, MEM1 arena hi} */
u32 mem2_arena_bounds[3];           /* +0x8065858C: {unwritten, MEM2 arena lo, MEM2 arena hi} */
__declspec(export) u32 warning_counts[8]; /* +0x80658598: per-warning-id counters of `fn_8003FC64` */

/* This unit's `.sbss` (0x80794760..0x807947B4) and `.sdata` (0x80790E20..0x80790E28), in address order.  Names
 * other than `Rmode`, `dvd_drive_status`, `reset_request`, `shutdown_request`, `restart`, `set_widemode_flag` and
 * `set_widemode_param` are GUESSes from their users. */
u32 gx_fifo_base;               /* 0x80794760: the GX FIFO buffer `fn_8003F620` places */
u32 gx_fifo;                    /* 0x80794764: what `GXInit` returns */
GXRenderModeObj* Rmode;         /* 0x80794768: the active render mode */
void* frame_buffers[2];         /* 0x80794770: the two external framebuffers */
void* frame_buffer_next;        /* 0x80794778: the framebuffer the next frame copies to */
u32 frame_buffer_index;         /* 0x8079477C: which of `frame_buffers` is on screen */
u8 sc_progressive_mode;         /* 0x80794780: `SCGetProgressiveMode` */
u8 sc_aspect_ratio;             /* 0x80794781: `SCGetAspectRatio` (1: 16:9) */
u8 sc_language;                 /* 0x80794782: `SCGetLanguage` */
u8 vi_tv_format;                /* 0x80794783: `VIGetTvFormat` */
u8 tv_mode;                     /* 0x80794784: the TV standard `get_tv_mode` reports (1: PAL) */
u8 vi_dtv_status;               /* 0x80794785: `VIGetDTVStatus` */
void* main_exp_heap;            /* 0x80794788: the main MEM1 exp heap */
u32 main_exp_heap_size;         /* 0x8079478C */
u8 set_widemode_flag;           /* 0x80794790: a video-mode change is queued */
u8 wide_mode;                   /* 0x80794791: the current mode is 16:9 */
u16 vi_x_origin;                /* 0x80794792 */
u16 vi_y_origin;                /* 0x80794794 */
s32 dvd_drive_status;           /* 0x80794798: `DVDGetDriveStatus`, sampled by the VI alarm */
s32 system_vcnt;                /* 0x8079479C: retraces per game frame (`SetSystemVcnt`) */
s32 retrace_count;              /* 0x807947A0: retraces since the last frame swap */
u8 vi_trap_filter;              /* 0x807947A4: `VISetTrapFilter`'s argument */
u8 reset_request;               /* 0x807947A5: the reset button was pressed */
u8 shutdown_request;            /* 0x807947A6: the power button was pressed */
u32 restart;                    /* 0x807947A8: the `OSRestart` code */
void* main_exp_heap_base;       /* 0x807947AC */
u32 mem1_game_arena_size;       /* 0x807947B0 */

u8 vi_black_pending = 1;        /* 0x80790E20: the first frame swap un-blanks the video */
char set_widemode_param = -1;   /* 0x80790E21: the queued video mode (-1: none) */
f32 now_brightness = 1.0f;      /* 0x80790E24: the copy-filter brightness scale */
