/*
 * NHTTP/NHTTP_control.c - the Revolution SDK NHTTP library's header-field and post-field control TU and the
 *   request-list, mutex and comm-thread helpers that follow it.
 * RANGE. .text 0x80514928-0x80515010 (18 functions), .data 0x80630A90-0x80630AE8 (the "failed to allocate memory"
 *   and "already called NHTTPAddPostDataRaw" literals).  Left edge: retail's `.data` holds the
 *   `NHTTP_bgnend.c` literals up to 0x80630A8A, then 6 zero bytes, then this TU's first literal 8-aligned at
 *   0x80630A90 (an object's `.data` opens 8-aligned; playbook idea 304), and that literal's first referrer is
 *   NHTTPi_SetHeaderField (0x80514928), the function after NHTTPi_GetError.  The file name follows
 *   github.com/yannicksuter/mscharged-decomp (CC0) b843f01b0ba7 `src/RVL_SDK/nhttp/NHTTP_control.c` (the owner
 *   ruling on public decomps as an SDK oracle), which opens on `addHdrList` (NHTTPi_SetHeaderField here),
 *   `NHTTPi_getHdrFromList` (NHTTPi_RemoveNode), NHTTP_AddHeaderField and NHTTP_AddPostDataAscii.  The functions
 *   from NHTTPi_InitListInfo (0x80514C58) on are that oracle's `NHTTP_list.c` and the mutex/comm-thread helpers;
 *   they own no data, so no seam in the binary separates them, and they stay here until one does.  The right edge
 *   0x80515010 is `NHTTP/NHTTP_os_RVL.c`'s.
 * FLAGS. `cflags_nhttp` (GC/3.0a5.2, `-func_align 4`).  NHTTP_AddPostDataAscii takes a scoped
 *   `#pragma opt_propagation off` (measured: 99.55 -> 100 at 396 B, the digit index back in r24 and the
 *   digit in r25, retail's colouring; no other row moves).  NHTTPi_SetHeaderField, NHTTPi_insertRequest,
 *   NHTTPi_cancelRequest and NHTTPi_RemoveHeaderField keep the `#pragma dont_inline on` they needed inside
 *   `NHTTP/NHTTP_bgnend.c`, where NHTTPi_alloc/NHTTPi_free were visible (with `-inline auto` MWCC folded the small
 *   callees and dropped retail's `bl`).
 * NAMES. Each a GUESS from its body (the runtime dump answers only `zz_05145b8_`): NHTTPi_SetHeaderField (searches or
 *   allocates a header-field node), NHTTPi_RemoveNode (unlinks the head of the request's circular header list),
 *   NHTTP_AddPostDataAscii (the ascii post-field worker `NHTTPAddPostDataAscii` calls, named like
 *   NHTTP_AddHeaderField), NHTTPi_InitListInfo, NHTTPi_insertRequest (inserts a request node and hands back the
 *   list's next id), NHTTPi_cancelRequest (unlinks one id and completes its connection),
 *   NHTTPi_cancelConnectionRequests (that, for every node of one connection), NHTTPi_RemoveHeaderField (a 4-byte
 *   tail to NHTTPi_RemoveNode), NHTTPi_InitMutexInfo (clears the mutex-info lazy-init flag), NHTTPi_unlockReqList
 *   (the OSUnlockMutex half of NHTTPi_lockReqList), NHTTPi_receiveMessage (blocking receive on the comm queue),
 *   NHTTPi_sendQuitMessage (non-blocking null send, the quit signal).  The bodies of NHTTP_AddPostDataAscii and
 *   the boundary search follow the oracle's `NHTTP_control.c`.
 * SHAPES. NHTTPi_insertRequest declares `id` before the NHTTPi_alloc call (the -1 lives in a callee-saved register
 *   across it) and post-increments `list->nextId` in the assignment (`node->id = list->nextId++`), which stops the
 *   second `lwz r4,0x4(r29)`.  NHTTPi_SetHeaderField declares `found` before `node`; the `else { found = 1; }` arm
 *   puts the first comparison's hit block out of line.  `NHTTPRequestNode.id` and NHTTPi_cancelRequest's `id` are
 *   `s32` (retail's `cmpw`).
 * RESIDUALS. None: all 18 functions are byte-identical.
 */

#include "NHTTP/NHTTP_control.h"
#include "NHTTP/NHTTP_bgnend.h"   /* NHTTPi_alloc, NHTTPi_free, NHTTPi_SetError (rule 2) */
#include "NHTTP/NHTTP_os_RVL.h"   /* NHTTPi_InitRequestInfo, NHTTPi_CheckCurrentThread (rule 2) */
#include "unsplit/OS.h"           /* the OS thread/message set (rule 2 band) */
#include "SO/soi.h"
#include "unsplit/NHTTP.h"
#include "NHTTP/d_nhttp.h"
#include "NHTTP/NHTTP_request.h"
#include "NHTTP/NHTTP_util.h"
#include "NHTTP/NHTTP_thread.h"
#include "NHTTP/NHTTP_list.h"
#include "unsplit/Runtime.PPCEABI.H.h" /* printf (rule 2 band) */

/* 0x80514928 (0x13C): find the header-field node whose token matches and overwrite its value, or
 * allocate a new node, fill it in and link it in before the list head.  The search walks `prev`
 * around the circular list, retail's first comparison unrolled.  Retail keeps the
 * `bl NHTTPi_alloc`, so the inliner is held off here (playbook 61). */
#pragma dont_inline on
s32 NHTTPi_SetHeaderField(NHTTPHeaderField** ppHead, NHTTPInfo* owner, const char* token,
                          const char* value) {
    s32 found = 0;
    NHTTPHeaderField* node = *ppHead;

    if (node != 0) {
        if (NHTTPi_compareToken(token, node->token) != 0) {
            for (node = node->prev; node != *ppHead; node = node->prev) {
                if (NHTTPi_compareToken(token, node->token) == 0) {
                    found = 1;
                    break;
                }
            }
        } else {
            found = 1;
        }
    }
    if (found) {
        node->value = value;
    } else {
        NHTTPHeaderField* newNode = (NHTTPHeaderField*)NHTTPi_alloc(24, 4);

        if (newNode == 0) {
            printf("failed to allocate memory\n");
            NHTTPi_SetError(owner, 1);
            return 0;
        }
        newNode->token = token;
        newNode->value = value;
        newNode->field_0x10 = 0;
        newNode->field_0x14 = 0;
        if (*ppHead != 0) {
            newNode->next = (*ppHead)->next;
            newNode->prev = *ppHead;
            (*ppHead)->next->prev = newNode;
            (*ppHead)->next = newNode;
        } else {
            newNode->prev = newNode;
            newNode->next = newNode;
            *ppHead = newNode;
        }
    }
    return 1;
}
#pragma dont_inline off

/* 0x80514A64 (0x48): unlink the head node of a circular doubly-linked header-field list. */
NHTTPHeaderField* NHTTPi_RemoveNode(NHTTPHeaderField** ppHead) {
    NHTTPHeaderField* node = *ppHead;

    if (node != 0) {
        if (node != node->next) {
            node->next->prev = node->prev;
            node->prev->next = node->next;
            *ppHead = node->prev;
        } else {
            *ppHead = 0;
        }
    }
    return node;
}

/* 0x80514AAC (0x20): append a header field unless the request already committed one.  The four
 * arguments are forwarded verbatim to NHTTPi_SetHeaderField (retail's tail call leaves r4..r6
 * untouched), which is why the signature carries `owner`/`token`/`value` even though the body does
 * not read them. */
u32 NHTTP_AddHeaderField(NHTTPRequest* request, NHTTPInfo* owner, const char* token,
                         const char* value) {
    if (request->field_0x04 != 0) {
        return 0;
    }
    return (u32)NHTTPi_SetHeaderField(&request->headerList, owner, token, value);
}

/* Steps the request's 18-character boundary code until `value` no longer contains it, walking the
 * digits from the last one back and wrapping each through `0-9`, `a-z`, `A-Z`; TRUE once the code is
 * unique, FALSE when every digit has run back round to its start without one. */
static inline char NHTTPi_incAscii(u8 c) {
    c++;
    if (c == 'z' + 1) {
        c = '0';
    } else if (c == 'Z' + 1) {
        c = 'a';
    } else if (c == '9' + 1) {
        c = 'A';
    }
    return (char)c;
}

static inline BOOL NHTTPi_makeUniqueCode(NHTTPRequest* request, const char* value, u32 length) {
    int n;

    if (NHTTPi_memfind(value, (int)length, &request->multipartBoundary[2], 18) < 0) {
        return TRUE;
    }

    for (n = 2 + 18 - 1; n >= 2; n--) {
        char c;

        for (c = request->multipartBoundary[n];;) {
            c = NHTTPi_incAscii((u8)c);
            request->multipartBoundary[n] = c;

            if (c == NHTTPi_postDataRawCode[n]) {
                break;
            }
            if (NHTTPi_memfind(value, (int)length, &request->multipartBoundary[2], 18) < 0) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

/* 0x80514ACC (0x18C): adds one ascii post field, refused once a raw body was set; the multipart
 * boundary is stepped until the value no longer contains it. */
#pragma push
#pragma opt_propagation off
s32 NHTTP_AddPostDataAscii(NHTTPRequest* request, NHTTPInfo* owner, const char* token,
                           const char* value) {
    int rc = FALSE;
    u32 length = 0;

    if (request->field_0x04 != 0) {
        return FALSE;
    }
    if (request->field_0x10 != 0) {
        printf("already called NHTTPAddPostDataRaw (exclusive fucntion)\n");
        return FALSE;
    }

    if (value) {
        length = (u32)NHTTPi_strlen(value);
    }
    if (NHTTPi_makeUniqueCode(request, value, length)) {
        rc = NHTTPi_SetHeaderField(&request->postDataList, owner, token, value);
        if (rc) {
            request->postDataList->next->field_0x10 = length;
        }
    }

    return rc;
}
#pragma pop

/* 0x80514C58 (0x10): zero a list-info record. */
void NHTTPi_InitListInfo(NHTTPListInfo* info) {
    info->head = 0;
    info->tail = 0;
}

/* 0x80514C68 (0xCC): link a new request node in after the list head and hand back the list's next
 * id (`-1` when the allocation failed).  `list->tail` is the id counter, not a tail pointer.
 * Retail keeps the `bl NHTTPi_alloc`, so the inliner is held off here (playbook 61). */
#pragma dont_inline on
u32 NHTTPi_insertRequest(NHTTPRequestList* list, s32 request) {
    u32 id = (u32)-1;
    NHTTPRequestNode* node = (NHTTPRequestNode*)NHTTPi_alloc(20, 4);

    if (node != 0) {
        if (list->head != 0) {
            node->next = list->head->next;
            node->prev = list->head;
            list->head->next->prev = node;
            list->head->next = node;
        } else {
            node->next = node;
            node->prev = node;
            list->head = node;
        }
        node->id = list->nextId++;
        node->request = request;
        node->state = -1;
        id = node->id;
        if ((s32)list->nextId < 0) {
            list->nextId = 0;
        }
    }
    return id;
}
#pragma dont_inline off

/* 0x80514D34 (0x11C): unlink the request with the given id, tear its request object down and
 * complete the connection it belonged to.  Retail keeps the `bl NHTTPi_free`, so the inliner is
 * held off here (playbook 61). */
#pragma dont_inline on
/* untyped: opaque handle */
s32 NHTTPi_cancelRequest(NHTTPRequestList* list, void* connection, s32 id) {
    NHTTPRequestNode* head = list->head;
    NHTTPRequestNode* node = 0;
    NHTTPRequestNode* n;
    s32 ret = 0;

    if (head != 0) {
        if (head->id == id) {
            node = head;
        } else {
            for (n = head->prev; n != head; n = n->prev) {
                if (n->id == id) {
                    node = n;
                    break;
                }
            }
        }
    }
    if (node != 0) {
        NHTTPConnection* obj;

        if (head != head->next) {
            node->next->prev = node->prev;
            node->prev->next = node->next;
            if (list->head == node) {
                list->head = node->prev;
            }
        } else {
            list->head = 0;
        }
        obj = NHTTPi_Request2Connection(connection, node->request);
        NHTTPi_destroyRequestObject(connection, node->request);
        NHTTPi_free(node);
        if (obj != 0) {
            obj->status = 8;
            NHTTPi_CompleteCallback(connection, obj);
        }
        ret = 1;
    }
    return ret;
}
#pragma dont_inline off

/* 0x80514E50 (0x54): cancel every request the list holds for one connection. */
/* untyped: opaque handle */
void NHTTPi_cancelConnectionRequests(NHTTPRequestList* list, void* connection) {
    while (list->head != 0) {
        NHTTPi_cancelRequest(list, connection, list->head->id);
    }
}

/* 0x80514EA4 (4): remove and return the list's head node.  Retail keeps the tail call to
 * NHTTPi_RemoveNode, so the inliner is held off for this one function (playbook 61). */
#pragma dont_inline on
NHTTPHeaderField* NHTTPi_RemoveHeaderField(NHTTPHeaderField** ppHead) {
    return NHTTPi_RemoveNode(ppHead);
}
#pragma dont_inline off

/* 0x80514EA8 (0xC): clear the mutex-info lazy-init flag. */
void NHTTPi_InitMutexInfo(NHTTPMutexInfo* info) {
    info->created = 0;
}

/* 0x80514EB4 (0x40): create the request-list mutex once. */
void NHTTPi_initLockReqList(NHTTPMutexInfo* mutex) {
    if (mutex->created == 0) {
        OSInitMutex(mutex);
        mutex->created = 1;
    }
}

/* 0x80514EF4 (4): no-op tail (the lock is a no-op in this build). */
void NHTTPi_exitLockReqList(void) {
}

/* 0x80514EF8 (4): tail to the OS mutex lock. */
void NHTTPi_lockReqList(NHTTPMutexInfo* mutex) {
    OSLockMutex(mutex);
}

/* 0x80514EFC (4): tail to the OS mutex unlock. */
void NHTTPi_unlockReqList(NHTTPMutexInfo* mutex) {
    OSUnlockMutex(mutex);
}

/* 0x80514F00 (0x94): initialise the comm thread's message queue once, then create and start the
 * thread over the caller's 8192-byte stack block (the stack pointer starts at its top). */
s32 NHTTPi_createCommThread(NHTTPThreadInfo* thread, u32 arg, u8* stack) {
    if (NHTTPi_isCommThreadReady(thread) == 0) {
        OSInitMessageQueue(&thread->queue, thread->msgArray, 3);
        NHTTPi_markCommThreadReady(thread);
    }
    OSCreateThread(&thread->thread, NHTTPi_commThreadMain, 0, stack + 8192, 8192, arg, 0);
    OSResumeThread(&thread->thread);
    return 1;
}

/* 0x80514F94 (0x48): flag the quit, wake the queue and wait for the thread to exit. */
void NHTTPi_destroyCommThread(NHTTPThreadInfo* thread, NHTTPInfo* info) {
    info->quitFlag = 1;
    OSSendMessage(&thread->queue, 0, OS_MESSAGE_NOBLOCK);
    OSJoinThread(&thread->thread, 0);
}

/* 0x80514FDC (0x28): take one message from the comm queue, blocking until there is one. */
BOOL NHTTPi_receiveMessage(OSMessageQueue* queue) {
    OSMessage message;

    return OSReceiveMessage(queue, &message, OS_MESSAGE_BLOCK);
}

/* 0x80515004 (0xC): post the null quit message without blocking. */
BOOL NHTTPi_sendQuitMessage(OSMessageQueue* queue) {
    return OSSendMessage(queue, 0, OS_MESSAGE_NOBLOCK);
}
