/*
 * OS/OSPlayRecord.c - the OS play record: the NAND state machine that reads, updates and writes the title's play-time
 *    record (`play_rec.dat`), its alarm handler, and `__OSStartPlayRecord`/`__OSStopPlayRecord`.
 * RANGE. .text 0x804D5E00-0x804D6520 (4 functions); .data 0x806295E0-0x80629628; .bss 0x8074E160-0x8074E360; .sdata
 *    0x80793FC8-0x80793FD0; .sbss 0x807953D0-0x807953F0.  Cut from the OS core band 0x804C1760-0x804D9B4C.
 *    Evidence: the play-record path string and the callback jump table (.data 0x806295E0..0x80629628), the
 *    0x200-byte work buffer (.bss 0x8074E160) and the `PlayRecord*` words are read only here; the 12-byte handler
 *    GUESS PlayRecordAlarmHandler, PlayRecordPath and PlayRecordStartTime from their calls and uses.
 *    GUESS PlayRecordWork, PlayRecordAlarm, PlayRecordFile and PlayRecordCommandWork from the arguments
 *    to the NAND and alarm calls at offsets 0, 0x80, 0xB0 and 0x13C in the 0x200-byte work area.
 * SHAPES. The zero initializer puts the 0x80-byte record before the first use of the alarm. Separate
 *    objects produce the addi by zero for record addresses. Aligning the record to 32 bytes agrees with
 *    0x8074E160 and raises the stop path from 95.93 to 98.86. The final eight bytes are apparent padding.
 * RESIDUALS. The callback lacks a nop at the checksum loop, reverses the two timestamp stores on close
 *    and schedules the alarm address early at two retry sites. The stop path combines the 9/8 comparisons.
 *    __OSStartPlayRecord schedules li r3,0 early. The unreferenced .sdata pad at 0x80793FCC is not emitted.
 *    All of these came from the unit's former `mw_version="GC/3.0a5.2"` override: on the OS lib's Wii/1.3 (override
 *    dropped, owner-approved 2026-12-24) the whole object is the target's (flipcheck READY, main.dol OK).
 * SHAPES. the callback is `switch (state)` plus a shared tail `switch (state)` reached by `break`; the record write
 *    (time, word sum, checksum) is one `static inline` helper used by the callback and by the stop path, which
 *    reads `PlayRecordState` itself at each test (after github.com/koopthekoopa/wii-ipl (CC0) 43469364f615
 *    `libs/RVL_SDK/src/os/OSPlayRecord.c`).
 */
#include "types.h"
#include "NAND/nand.h"
#include "OS/OSAlarm.h"
#include "OS/OSSetAlarm.h"
#include "OS/OSPlayRecord.h"
#include "OS/OSTime.h"

/* States of the record machine. */
#define PLAYREC_IDLE 0
#define PLAYREC_OPEN 1
#define PLAYREC_READ 2
#define PLAYREC_SEEK 3
#define PLAYREC_WAIT 4
#define PLAYREC_WRITE 5
#define PLAYREC_CLOSE 6
#define PLAYREC_FAILED 7
#define PLAYREC_TIMEOUT 8
#define PLAYREC_STOPPED 9

#define PLAYREC_TIMER_CLOCK (OS_BUS_CLOCK >> 2)

/* size: 0x80 - the stored record: a word sum over the body and the time the title last ran. */
typedef struct PlayRecord {
    /* +0x00 */ u32 checksum;
    /* +0x04 */ u32 words[23];
    /* +0x60 */ s64 time;
    /* +0x68 */ u32 tail[6];
} PlayRecord; /* size: 0x80 */

/* Command storage extends to the end of the aligned work area. */
typedef struct PlayRecordCommand {
    /* +0x00 */ NANDCommandBlock block;
    /* +0xBC */ u8 pad_0xBC[8];
} PlayRecordCommand; /* size: 0xC4 */

static void PlayRecordCallback(s32 result, NANDCommandBlock* block);

PlayRecord PlayRecordWork __attribute__((aligned(32))) = {0};
static OSAlarm PlayRecordAlarm;
static NANDFileInfo PlayRecordFile;
static PlayRecordCommand PlayRecordCommandWork;
char PlayRecordPath[] = "/title/00000001/00000002/data/play_rec.dat";

s64 PlayRecordStartTime;
static s32 PlayRecordLastError;
static s32 PlayRecordRetry;
static s32 PlayRecordTerminated;
static s32 PlayRecordTerminate;
static s32 PlayRecordError;
static s32 PlayRecordGet;

static s32 PlayRecordState = PLAYREC_STOPPED;

/* 0x804D5E00 (0xC): re-enters the record machine with a zero result when the retry alarm fires. */
void PlayRecordAlarmHandler(OSAlarm* alarm, OSContext* context)
{
    PlayRecordCallback(0, NULL);
}

static inline void PlayRecordSeal(PlayRecord* record)
{
    u32* p;
    u32 sum;
    s32 count;

    record->time = OSGetTime();
    sum = 0;
    p = record->words;
    count = 31;
    while (count-- > 0) {
        sum += *p++;
    }
    record->checksum = sum;
}

/* 0x804D5E10 (0x4B4): one step of the open, read, wait, write and close sequence; every NAND command completes
 * back into it. */
static void PlayRecordCallback(s32 result, NANDCommandBlock* block)
{
    s32 error = 0;

    PlayRecordLastError = result;
    if (PlayRecordTerminate != 0) {
        PlayRecordTerminated = 1;
        return;
    }
    if (PlayRecordRetry == 0) {
        switch ((u32)PlayRecordState) {
        case PLAYREC_IDLE:
            PlayRecordState = PLAYREC_OPEN;
            break;
        case PLAYREC_OPEN:
            if (result == -10) {
                PlayRecordRetry = 1;
                OSCreateAlarm(&PlayRecordAlarm);
                OSSetAlarm(&PlayRecordAlarm, PLAYREC_TIMER_CLOCK, PlayRecordAlarmHandler);
                return;
            }
            if (result == 0) {
                if (PlayRecordGet == 0) {
                    PlayRecordState = PLAYREC_READ;
                } else {
                    PlayRecordState = PLAYREC_WAIT;
                }
                break;
            }
            PlayRecordError = 1;
            PlayRecordState = PLAYREC_FAILED;
            return;
        case PLAYREC_READ:
            if ((u32)result == sizeof(PlayRecord)) {
                PlayRecordGet = 1;
                PlayRecordStartTime = PlayRecordWork.time;
                PlayRecordState = PLAYREC_SEEK;
            } else {
                PlayRecordError = 1;
                PlayRecordState = PLAYREC_CLOSE;
            }
            break;
        case PLAYREC_SEEK:
            if (result == 0) {
                PlayRecordState = PLAYREC_WAIT;
            } else {
                PlayRecordError = 1;
                PlayRecordState = PLAYREC_CLOSE;
            }
            break;
        case PLAYREC_WAIT:
            PlayRecordState = PLAYREC_WRITE;
            break;
        case PLAYREC_WRITE:
            if ((u32)result == sizeof(PlayRecord)) {
                if (OSGetTime() - PlayRecordStartTime > (s64)PLAYREC_TIMER_CLOCK * 300) {
                    PlayRecordState = PLAYREC_CLOSE;
                } else {
                    PlayRecordState = PLAYREC_SEEK;
                }
            } else {
                PlayRecordError = 1;
                PlayRecordState = PLAYREC_CLOSE;
            }
            break;
        case PLAYREC_CLOSE:
            if (PlayRecordError != 0) {
                PlayRecordState = PLAYREC_FAILED;
                return;
            }
            if (result == 0) {
                PlayRecordStartTime = PlayRecordWork.time;
                PlayRecordState = PLAYREC_OPEN;
                break;
            }
            PlayRecordState = PLAYREC_FAILED;
            PlayRecordError = 1;
            return;
        default:
            PlayRecordState = PLAYREC_FAILED;
            PlayRecordError = 1;
            return;
        }
    }

    PlayRecordRetry = 0;
    switch (PlayRecordState) {
    case PLAYREC_OPEN:
        error = NANDOpenAsync(PlayRecordPath, &PlayRecordFile, 3, PlayRecordCallback, &PlayRecordCommandWork.block);
        break;
    case PLAYREC_READ:
        error = NANDReadAsync(&PlayRecordFile, &PlayRecordWork, sizeof(PlayRecord), PlayRecordCallback,
                              &PlayRecordCommandWork.block);
        break;
    case PLAYREC_SEEK:
        error = NANDSeekAsync(&PlayRecordFile, 0, 0, PlayRecordCallback, &PlayRecordCommandWork.block);
        break;
    case PLAYREC_WAIT:
        OSCreateAlarm(&PlayRecordAlarm);
        OSSetAlarm(&PlayRecordAlarm, (s64)PLAYREC_TIMER_CLOCK * 60, PlayRecordAlarmHandler);
        break;
    case PLAYREC_WRITE:
        PlayRecordSeal(&PlayRecordWork);
        error = NANDWriteAsync(&PlayRecordFile, &PlayRecordWork, sizeof(PlayRecord), PlayRecordCallback,
                               &PlayRecordCommandWork.block);
        break;
    case PLAYREC_CLOSE:
        error = NANDCloseAsync(&PlayRecordFile, PlayRecordCallback, &PlayRecordCommandWork.block);
        break;
    }

    if (error != 0) {
        if (error == -3) {
            OSCreateAlarm(&PlayRecordAlarm);
            OSSetAlarm(&PlayRecordAlarm, PLAYREC_TIMER_CLOCK, PlayRecordAlarmHandler);
            PlayRecordRetry = 1;
        } else {
            PlayRecordError = 1;
            switch (PlayRecordState) {
            case PLAYREC_READ:
            case PLAYREC_SEEK:
            case PLAYREC_WRITE:
                PlayRecordState = PLAYREC_CLOSE;
                error = NANDCloseAsync(&PlayRecordFile, PlayRecordCallback, &PlayRecordCommandWork.block);
                if (error == -3) {
                    PlayRecordRetry = 1;
                    OSCreateAlarm(&PlayRecordAlarm);
                    OSSetAlarm(&PlayRecordAlarm, PLAYREC_TIMER_CLOCK, PlayRecordAlarmHandler);
                }
                break;
            default:
            case PLAYREC_WAIT:
                PlayRecordState = PLAYREC_FAILED;
                break;
            }
        }
    }
    PlayRecordLastError = error;
}

/* 0x804D62D0 (0x54): starts the record machine when the NAND filesystem comes up. */
void __OSStartPlayRecord(void)
{
    if (NANDInit() == 0) {
        PlayRecordTerminate = 0;
        PlayRecordGet = 0;
        PlayRecordState = PLAYREC_IDLE;
        PlayRecordError = 0;
        PlayRecordRetry = 0;
        PlayRecordTerminated = 0;
        PlayRecordLastError = 0;
        PlayRecordCallback(0, NULL);
    }
}

/* 0x804D6330 (0x1EC): stops the record machine, writing the record out itself when the machine is waiting. */
void __OSStopPlayRecord(void)
{
    BOOL enabled = OSDisableInterrupts();

    PlayRecordTerminate = 1;
    if (PlayRecordState == PLAYREC_FAILED || PlayRecordState == PLAYREC_IDLE || PlayRecordState == PLAYREC_STOPPED || PlayRecordState == PLAYREC_TIMEOUT) {
        OSRestoreInterrupts(enabled);
    } else if (PlayRecordState == PLAYREC_WAIT) {
        OSCancelAlarm(&PlayRecordAlarm);
        OSRestoreInterrupts(enabled);
        PlayRecordSeal(&PlayRecordWork);
        NANDWrite(&PlayRecordFile, &PlayRecordWork, sizeof(PlayRecord));
        NANDClose(&PlayRecordFile);
    } else {
        if (PlayRecordRetry != 0) {
            OSCancelAlarm(&PlayRecordAlarm);
            OSRestoreInterrupts(enabled);
        } else {
            s64 start;

            OSRestoreInterrupts(enabled);
            start = OSGetTime();
            for (;;) {
                if (PlayRecordTerminated != 0) {
                    break;
                }
                if (OSGetTime() - start > (PLAYREC_TIMER_CLOCK / 1000) * 500) {
                    PlayRecordState = PLAYREC_TIMEOUT;
                    return;
                }
            }
        }
        switch (PlayRecordState) {
        case PLAYREC_WAIT:
            break;
        case PLAYREC_READ:
        case PLAYREC_SEEK:
        case PLAYREC_WRITE:
            NANDClose(&PlayRecordFile);
            break;
        case PLAYREC_OPEN:
            if (PlayRecordLastError == 0 && PlayRecordRetry == 0) {
                NANDClose(&PlayRecordFile);
            }
            break;
        case PLAYREC_CLOSE:
            if (PlayRecordRetry != 0) {
                NANDClose(&PlayRecordFile);
            }
            break;
        }
    }
    PlayRecordState = PLAYREC_STOPPED;
}
