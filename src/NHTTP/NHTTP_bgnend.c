/*
 * NHTTP_bgnend.c - the Revolution SDK NHTTP library's begin/end TU, `.text`
 * 0x805145B8..0x80514928 (9 functions).
 *
 * REGISTRATION.  Left edge 0x805145B8 is the NHTTP library start: the
 * `-func_align 16` -> `-func_align 4` change at this address (every function above it is 16-byte
 * aligned with `gap_*` padding, this one and everything below packs on 4) is a hard instruction-level
 * boundary, and `NHTTPi_alloc` (0x805145E8), `NHTTPi_free`, `NHTTPi_SetError`, `NHTTPi_SetSSLError`
 * and `NHTTPi_Startup` (0x805146A0) begin here.  Right edge 0x80514928 is the `.data` seam: this
 * TU's literals end at 0x80630A8A and the next TU's first literal opens 8-aligned at 0x80630A90
 * (playbook idea 304), first referred to by `NHTTPi_SetHeaderField` (0x80514928, the first function
 * of `NHTTP/NHTTP_control.c`).  Before the re-cut the unit ran to 0x80515010 and its `.data` object
 * was 0xD9 B against the 0xE0 claim, four `.text` relocations landing 4 B early.
 *
 * SOURCE FILE.  Real name recovered from the unit's own pool: `NHTTPi_Startup` loads
 * `.data:0x80630A28` = `"NHTTP_bgnend.c"` (the group 0x80630A08, which also carries the
 * `NCDGetCurrentIpConfig`/`*warning: %d connections rests` strings).  `dumpmap.py`/the runtime dump
 * answer only `zz_05145b8_` for the code, so the `__FILE__` string is the name evidence.
 *
 * LIBRARY.  `NHTTP`: `NHTTPi_Startup` (the anchor for the file name above) and every other named
 * symbol here (`NHTTPi_alloc`/`free`/`SetError`/`SetSSLError`/`CleanupAsync`) is an NHTTPi entry
 * point, and the unit's callees are `NHTTPi_InitListInfo`/`initLockReqList`/`createCommThread` plus
 * `NCDGetCurrentIpConfig` - i.e. the HTTP library initialising itself, not the game.
 *
 * SECTIONS.  `.text` and `.data` 0x80630A08..0x80630A90 (the startup and cleanup messages, written
 * as literals; 0x80630A8A..0x80630A90 is the fill before the next object's 8-aligned `.data`).
 *
 * FLAGS.  `cflags_nhttp` (GC/3.0a5.2, `-func_align 4`, copied from `cflags_dwc`/`cflags_os`) - the
 * 4-byte packing above is the evidence for the alignment.
 *
 * NAMING (rule 7).  Three names were derived from their bodies (each a GUESS - the runtime dump
 * answers only `zz_05145b8_`):
 *   0x80514698 -> NHTTPi_GetSSLError     the 0x7D4 getter paired with NHTTPi_SetSSLError
 *   0x80514920 -> NHTTPi_GetError        the 0x7D8 getter paired with NHTTPi_SetError
 *   0x805145B8 -> NHTTPi_InitSystemInfo  zeroes the info block (ref'd by d_nhttp's GetSystemInfoP)
 * The callees it reaches in the next units are named with their owners
 * (`NHTTPi_commThreadMain`/`NHTTPi_InitRequestInfo` in `NHTTP_os_RVL.h`, the list, mutex and
 * comm-thread helpers in `NHTTP_control.h`).
 *
 * NAMES. The body of `NHTTPi_Startup` follows github.com/yannicksuter/mscharged-decomp (CC0)
 *   b843f01b0ba7 `src/RVL_SDK/nhttp/NHTTP_bgnend.c`.
 *
 * RESIDUALS. None: all 9 functions are byte-identical.
 */

#include "NHTTP/NHTTP_bgnend.h"
#include "NHTTP/NHTTP_control.h" /* the header-field, request-list, mutex and comm-thread helpers (rule 2) */
#include "NHTTP/NHTTP_os_RVL.h"   /* NHTTPi_InitRequestInfo, NHTTPi_CheckCurrentThread (rule 2) */
#include "unsplit/OS.h"           /* the OS thread/message set + OSReport/OSPanic (rule 2 band) */
#include "unsplit/SO.h"           /* SOClose (rule 2 band) */
#include "SO/soi.h"
#include "NCD/ncdsystem.h"        /* NCDGetCurrentIpConfig (its owner's header, rule 2) */
#include "unsplit/NHTTP.h"
#include "NHTTP/d_nhttp.h"
#include "NHTTP/NHTTP_request.h"
#include "NHTTP/NHTTP_util.h"
#include "NHTTP/NHTTP_thread.h"
#include "NHTTP/NHTTP_list.h"
#include "unsplit/Runtime.PPCEABI.H.h" /* printf (rule 2 band) */


/* -------------------------------------------------------------------------------------------------
 * .text 0x805145B8 .. 0x80515010, in address order.
 * ------------------------------------------------------------------------------------------------ */

/* 0x805145B8 (0x30): reset the info block's error, allocator and comm-buffer slots.  Retail clears
 * the two error words before the allocator pair, so the store order is kept verbatim. */
void NHTTPi_InitSystemInfo(NHTTPInfo* info) {
    info->ssl_error = 0;
    info->error = 0;
    info->alloc_fn = 0;
    info->free_fn = 0;
    info->field_0x7CC = 0;
    info->socket = -1;
    info->quitFlag = 0;
    info->comm_stack = 0;
    info->sslHook = NULL;
}

/* 0x805145E8 (0x5C): forward to the registered allocator (a null slot answers null). */
/* untyped: byte range */
void* NHTTPi_alloc(u32 size, u32 align) {
    NHTTPAllocFn fn = (NHTTPAllocFn)NHTTPi_GetSystemInfoP()->alloc_fn;
    void* memory;

    if (fn != 0) {
        memory = fn(size, align);
    } else {
        memory = 0;
    }
    return memory;
}

/* 0x80514644 (0x44): forward to the registered free. */
/* untyped: byte range */
void NHTTPi_free(void* block) {
    NHTTPFreeFn fn = (NHTTPFreeFn)NHTTPi_GetSystemInfoP()->free_fn;

    if (fn != 0) {
        fn(block);
    }
}

/* 0x80514688 (8): store the NHTTP error into the info block. */
void NHTTPi_SetError(NHTTPInfo* info, s32 err) {
    info->error = err;
}

/* 0x80514690 (8): same, the SSL slot. */
void NHTTPi_SetSSLError(NHTTPInfo* info, s32 err) {
    info->ssl_error = err;
}

/* 0x80514698 (8): the SSL error getter. */
s32 NHTTPi_GetSSLError(NHTTPInfo* info) {
    return info->ssl_error;
}

/* 0x805146A0 (0x190): initialise the caller's info block, allocate the comm thread's stack and
 * start the comm thread.  The allocator and free come from the *singleton* info block, not from the
 * block being initialised, so the two are distinct objects here. */
s32 NHTTPi_Startup(NHTTPInfo* info, NHTTPAllocFn alloc, NHTTPFreeFn free, u32 arg) {
    NHTTPInfo* bgnend = (NHTTPInfo*)NHTTPi_GetBgnEndInfoP(info);
    NHTTPListInfo* list = (NHTTPListInfo*)NHTTPi_GetListInfoP(info);
    NHTTPRequestInfo* request = (NHTTPRequestInfo*)NHTTPi_GetReqInfoP(info);
    NHTTPMutexInfo* mutex = (NHTTPMutexInfo*)NHTTPi_GetMutexInfoP(info);
    NHTTPThreadInfo* thread = (NHTTPThreadInfo*)NHTTPi_GetThreadInfoP(info);
    u8* memory;
    s32 error;

    bgnend->alloc_fn = (void*)alloc;
    bgnend->free_fn = (void*)free;
    bgnend->error = 0;
    bgnend->ssl_error = 0;
    bgnend->quitFlag = 0;
    NHTTPi_InitListInfo(list);
    NHTTPi_InitRequestInfo(request);
    NHTTPi_initLockReqList(mutex);
    NHTTPi_InitConnectionList();
    bgnend->socket = -1;
    memory = (u8*)NHTTPi_alloc(8192, 8);
    bgnend->comm_stack = memory;
    if (memory == 0) {
        bgnend->error = 1;
        NHTTPi_exitLockReqList();
        return 0;
    }
    if (NHTTPi_createCommThread(thread, arg, memory) == 0) {
        bgnend->error = 9;
        NHTTPi_free(bgnend->comm_stack);
        bgnend->comm_stack = 0;
        NHTTPi_exitLockReqList();
        return 0;
    }
    error = NCDGetCurrentIpConfig(bgnend);
    if (error < 0) {
        OSReport("NCDGetCurrentIpConfig err = %d\n", error);
        OSPanic("NHTTP_bgnend.c", 230, "NCDGetCurrentIpConfig");
    }
    bgnend->field_0x7CC = 1;
    return 1;
}

/* 0x80514830 (0xF0): stop the comm thread, free its stack, close the socket and report whatever the
 * caller's completion callback and the leftover connections have to say. */
void NHTTPi_CleanupAsync(NHTTPInfo* info, NHTTPCompletionCallback callback) {
    NHTTPInfo* bgnend = (NHTTPInfo*)NHTTPi_GetBgnEndInfoP(info);
    NHTTPThreadInfo* thread = (NHTTPThreadInfo*)NHTTPi_GetThreadInfoP(info);
    u8* buffer;
    s32 count;
    s32 fd;

    NHTTPi_CheckCurrentThread(thread, 1);
    NHTTPi_cancelAllRequests(info);
    NHTTPi_destroyCommThread(thread, bgnend);
    buffer = (u8*)bgnend->comm_stack;
    {
        NHTTPInfo* sys = NHTTPi_GetSystemInfoP();

        if (sys->free_fn != 0) {
            ((NHTTPFreeFn)sys->free_fn)(buffer);
        }
    }
    buffer = 0;
    bgnend->comm_stack = buffer;
    NHTTPi_exitLockReqList();
    bgnend->field_0x7CC = 0;
    if (callback != 0) {
        callback();
    }
    count = NHTTPi_GetConnectionListLength();
    if (count != 0) {
        printf("*warning: %d connections rests! Please free connections.\n", count);
    }
    fd = bgnend->socket;
    if (fd >= 0) {
        SOClose(fd);
        bgnend->socket = -1;
    }
}

/* 0x80514920 (8): the NHTTP error getter. */
s32 NHTTPi_GetError(NHTTPInfo* info) {
    return info->error;
}
