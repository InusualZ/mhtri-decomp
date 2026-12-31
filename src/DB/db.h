/* DB/db.h - the entry points `DB/db.c` owns that other units call (docs/plan.md 6.5 rule 2). */
#ifndef MHTRI_DB_DB_H
#define MHTRI_DB_DB_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 0x804A4AC0 - installs the exception destination hook in the debugger interface record (`__start` calls it). */
void DBInit(void);

/* Whether the debugger has marked an exception number. */
BOOL __DBIsExceptionMarked(u8 exception);

/* 0x804A4B70 - prints a formatted message to the debugger channel. */
void DBPrintf(const char* format, ...);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_DB_DB_H */
