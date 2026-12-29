/*
 * TRK/target_options.h - declarations of the symbols owned by `TRK/target_options.c` that other units call or read.
 */
#ifndef TRK_TARGET_OPTIONS_H
#define TRK_TARGET_OPTIONS_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 0x8046D410 (0x8): selects whether console I/O goes over the serial link. */
void SetUseSerialIO(u8 useSerial);

/* 0x8046D418 (0x8): returns whether console I/O goes over the serial link. */
u8 GetUseSerialIO(void);

#ifdef __cplusplus
}
#endif

#endif
