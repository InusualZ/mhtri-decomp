/* VI/i2c.cpp - the bit-banged I2C writer the video encoder is programmed through (`WaitMicroTime`, `sendSlaveAddr`, `__VISendI2CData`).
 * RANGE. .text 0x804E91C0-0x804E9AE0 (3 functions); .sdata 0x80794180-0x80794188; .sbss 0x80795688-0x80795690.
 *   Edges: the 8-byte .sdata object 0x80794180 and the .sbss word 0x80795688 are read only here; the callers are the
 *   vi3in1 functions (0x804E9AE0..) and none of vi.c.
 * FLAGS. `cflags_base` (-O4,p, 16-byte function alignment): every start is 16-aligned.
 * NAMES. all three functions are the map's names; `i2cSdaActiveHigh` and `i2cStarted` are GUESSES (the former selects
 *   which output level a logical 1 is driven with and starts at 1, the latter is set by the first send); both are
 *   two-word arrays because the target objects are 8 bytes (the second word is never read).  `i2cSdaActiveHigh` is
 *   volatile: `sendSlaveAddr` reloads it after the acknowledge check.
 * SHAPES. The line helpers return TRUE, mask their argument with `value &= 1` and spell the merge `(u32)(reg | ...)`; the clock wait returns TRUE to a tested
 *   caller: this inline structure gives retail's colouring (github.com/revvmp/pokemon-rumble-decomp @ cef1bf3
 *   src/RVL_SDK/vi/i2c.c, MIT; the same shape in zeldaret/tp libs/revolution/src/vi/i2c.c).
 * RESIDUALS. none; the compiled .text ends 12 bytes before the end of the split because of trailing padding.
 */
#include "types.h"
#include "OS/OSDisableInterrupts.h"
#include "OS/OSRestoreInterrupts.h"
#include "OS/__OSGetSystemTime.h"
#include "VI/i2c.h"

/* The GPIO output, direction and input registers that carry the I2C clock (0x4000) and data (0x8000) lines. */
#define I2C_GPIO_OUT (*(volatile u32*)0xCD8000C0)
#define I2C_GPIO_DIR (*(volatile u32*)0xCD8000C4)
#define I2C_GPIO_IN (*(volatile u32*)0xCD8000C8)

#define I2C_SCL 0x4000
#define I2C_SDA 0x8000

static volatile u32 i2cSdaActiveHigh[2] = {1, 0};
static u32 i2cStarted[2];

void WaitMicroTime(s32 us)
{
    s64 start = __OSGetSystemTime();
    while ((__OSGetSystemTime() - start) * 8 / 486 < us) {
    }
}

static inline void i2cResetPolarity(void)
{
    i2cSdaActiveHigh[0] = 1;
}

static inline BOOL i2cSetScl(u32 value)
{
    u32 reg;

    value &= 1;
    reg = I2C_GPIO_OUT;
    reg &= ~(1 << 14);
    reg = (u32)(reg | (value << 14));
    I2C_GPIO_OUT = reg;
    return TRUE;
}

static inline BOOL i2cSetSda(u32 value)
{
    u32 reg;

    value &= 1;
    reg = I2C_GPIO_OUT;
    reg &= ~(1 << 15);
    reg = (u32)(reg | (value << 15));
    I2C_GPIO_OUT = reg;
    return TRUE;
}

static inline u32 i2cGetSda(void)
{
    u32 reg = I2C_GPIO_IN;

    return (reg >> 15) & 1;
}

static inline void i2cOpen(u32 dir)
{
    u32 reg = I2C_GPIO_DIR;

    reg &= ~I2C_SDA;
    reg |= I2C_SCL | (dir << 15);
    I2C_GPIO_DIR = reg;
}

static inline BOOL i2cWaitClockHigh(void)
{
    WaitMicroTime(2);
    return TRUE;
}

/* Drives the data line to logical 1 or 0 under the polarity flag. */
static inline void i2cSendOne(void)
{
    if (i2cSdaActiveHigh[0] == 0) {
        i2cSetSda(0);
    } else {
        i2cSetSda(1);
    }
}

static inline void i2cSendZero(void)
{
    if (i2cSdaActiveHigh[0] == 0) {
        i2cSetSda(1);
    } else {
        i2cSetSda(0);
    }
}

BOOL sendSlaveAddr(u8 slaveAddr)
{
    s32 i;

    i2cSendZero();
    WaitMicroTime(2);
    i2cSetScl(0);

    for (i = 0; i < 8; i++) {
        if (slaveAddr & 0x80) {
            i2cSendOne();
        } else {
            i2cSendZero();
        }
        WaitMicroTime(2);
        i2cSetScl(1);
        if (!i2cWaitClockHigh()) {
            return FALSE;
        }
        i2cSetScl(0);
        slaveAddr <<= 1;
    }

    i2cOpen(0);
    WaitMicroTime(2);
    i2cSetScl(1);
    if (!i2cWaitClockHigh()) {
        return FALSE;
    }
    if (i2cSdaActiveHigh[0] == 1 && i2cGetSda() != 0) {
        return FALSE;
    }

    i2cSendZero();
    i2cOpen(1);
    i2cSetScl(0);
    return TRUE;
}

BOOL __VISendI2CData(u8 slaveAddr, const u8* data, s32 size)
{
    s32 i;
    u8 value;
    BOOL level;

    if (i2cStarted[0] == 0) {
        i2cResetPolarity();
        i2cStarted[0] = 1;
    }

    level = OSDisableInterrupts();

    i2cOpen(1);
    i2cSetScl(1);
    if (i2cSdaActiveHigh[0] == 0) {
        i2cSetSda(0);
    } else {
        i2cSetSda(1);
    }
    WaitMicroTime(2);
    WaitMicroTime(2);

    if (!sendSlaveAddr(slaveAddr)) {
        OSRestoreInterrupts(level);
        return FALSE;
    }

    i2cOpen(1);

    while (size != 0) {
        value = *data++;
        for (i = 0; i < 8; i++) {
            if (value & 0x80) {
                if (i2cSdaActiveHigh[0] == 0) {
                    i2cSetSda(0);
                } else {
                    i2cSetSda(1);
                }
            } else {
                if (i2cSdaActiveHigh[0] == 0) {
                    i2cSetSda(1);
                } else {
                    i2cSetSda(0);
                }
            }
            WaitMicroTime(2);
            i2cSetScl(1);
            if (!i2cWaitClockHigh()) {
                OSRestoreInterrupts(level);
                return FALSE;
            }
            i2cSetScl(0);
            value <<= 1;
        }

        i2cOpen(0);
        WaitMicroTime(2);
        i2cSetScl(1);
        if (!i2cWaitClockHigh()) {
            OSRestoreInterrupts(level);
            return FALSE;
        }
        if (i2cSdaActiveHigh[0] == 1) {
            if (i2cGetSda() != 0) {
                OSRestoreInterrupts(level);
                return FALSE;
            }
        }

        if (i2cSdaActiveHigh[0] == 0) {
            i2cSetSda(1);
        } else {
            i2cSetSda(0);
        }
        i2cOpen(1);
        i2cSetScl(0);
        size--;
    }

    i2cOpen(1);
    if (i2cSdaActiveHigh[0] == 0) {
        i2cSetSda(1);
    } else {
        i2cSetSda(0);
    }
    WaitMicroTime(2);
    i2cSetScl(1);
    WaitMicroTime(2);
    if (i2cSdaActiveHigh[0] == 0) {
        i2cSetSda(0);
    } else {
        i2cSetSda(1);
    }

    OSRestoreInterrupts(level);
    return TRUE;
}
