/*
 * NHTTP/NHTTP_control.h - the NHTTP header-field control unit (`src/NHTTP/NHTTP_control.c`, `.text`
 * 0x80514928..0x80515010): the header/post-field lists, the request list, the request-list mutex and
 * the comm-thread helpers.  The records they operate on are `NHTTP/NHTTP_bgnend.h`'s and
 * `NHTTP/d_nhttp.h`'s.
 */
#ifndef MHTRI_NHTTP_NHTTP_CONTROL_H
#define MHTRI_NHTTP_NHTTP_CONTROL_H

#include "types.h"
#include "NHTTP/NHTTP_bgnend.h"

#ifdef __cplusplus
extern "C" {
#endif

void NHTTPi_InitListInfo(NHTTPListInfo* info);
void NHTTPi_InitMutexInfo(NHTTPMutexInfo* info);
void NHTTPi_initLockReqList(NHTTPMutexInfo* mutex);
void NHTTPi_lockReqList(NHTTPMutexInfo* mutex);
void NHTTPi_unlockReqList(NHTTPMutexInfo* mutex);
void NHTTPi_exitLockReqList(void);

s32 NHTTPi_SetHeaderField(NHTTPHeaderField** ppHead, NHTTPInfo* owner, const char* token,
                          const char* value);
u32 NHTTP_AddHeaderField(NHTTPRequest* request, NHTTPInfo* owner, const char* token,
                         const char* value);
s32 NHTTP_AddPostDataAscii(NHTTPRequest* request, NHTTPInfo* owner, const char* token,
                           const char* value);
NHTTPHeaderField* NHTTPi_RemoveNode(NHTTPHeaderField** ppHead);
NHTTPHeaderField* NHTTPi_RemoveHeaderField(NHTTPHeaderField** ppHead);

u32 NHTTPi_insertRequest(NHTTPRequestList* list, s32 request);
s32 NHTTPi_cancelRequest(NHTTPRequestList* list, void* connection, s32 id); /* untyped: opaque handle */
void NHTTPi_cancelConnectionRequests(NHTTPRequestList* list, void* connection); /* untyped: opaque handle */

s32 NHTTPi_createCommThread(NHTTPThreadInfo* thread, u32 arg, u8* stack);
void NHTTPi_destroyCommThread(NHTTPThreadInfo* thread, NHTTPInfo* info);
BOOL NHTTPi_receiveMessage(OSMessageQueue* queue);
BOOL NHTTPi_sendQuitMessage(OSMessageQueue* queue);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_NHTTP_NHTTP_CONTROL_H */
