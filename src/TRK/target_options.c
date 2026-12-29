/*
 * TRK/target_options.c - the MetroTRK target option: whether console I/O goes over the serial link.
 *
 * RANGE. .text 0x8046D410..0x8046D420 (2 functions, 0x10 B); .sbss 0x80794E80..0x80794E88.  Cut from the tail of
 *    `TRK/targimpl.c`: the flag sits 8-aligned behind targimpl's `TRK_saved_exceptionID` (.sbss 0x80794E78), the
 *    start of another object, and only these two functions touch it.
 * FLAGS. the `OS` lib's `cflags_os` on `mw_version="Wii/1.0a"`, as `TRK/targimpl.c`.
 * NAMES. the file name and the two functions are MetroTRK's `target_options.c` (zeldaret/tww
 *    libs/TRK_MINNOW_DOLPHIN/src/Os/dolphin/target_options.c, CC0); `gTRKUseSerialIO` is the map's GUESS name.
 */
#include "TRK/target_options.h"

u8 gTRKUseSerialIO;

void SetUseSerialIO(u8 useSerial)
{
    gTRKUseSerialIO = useSerial;
}

u8 GetUseSerialIO(void)
{
    return gTRKUseSerialIO;
}
