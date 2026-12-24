/*
 * DWCi/dwc_nonport.c - the DWC library's platform layer ahead of the auth interface: the fast memory copy and the
 * console friend code.
 *
 * RANGE. `.text` 0x80507C40..0x80508750 (2 functions: `DWCi_Np_CPUCopyFast`, `DWCi_GetConsoleFriendCode`);
 *   `.data` 0x8062FF90..0x80630020 (the copy's jump table, the two friend-code report lines); `.sbss`
 *   0x807957D0..0x807957E0 (the friend code and its one-shot flag). The right edge is pinned by
 *   `DWCi/dwc_auth_interface.c`'s string-pool base: its functions address their `.data` off `DWCi_authDataPath`
 *   (0x80630020), which MWCC only does when that object starts the TU's `.data`; `dwc_report.cpp` (Matching) ends
 *   the left edge.
 * FLAGS. `cflags_base`, as its DWCi siblings (16-byte function alignment).
 * NAMES. `DWCi_Np_CPUCopyFast` is the map's; the file name is a GUESS from its `DWCi_Np_` (non-port) prefix (no
 *   `__FILE__` string); `DWCi_GetConsoleFriendCode` and the data names are GUESSes from the bodies.
 * SHAPES. `DWCi_Np_CPUCopyFast` is the SDK's goto dispatch on the copy width: the alignment code jumps forward
 *   into the shared `memcpy` tail and the three copy loops, and those jumps cross (no goto-free shape reaches it:
 *   93.82 with our earlier gotos, 91.11 without). Owner exemption 2026-12-24 (rule 8, `r08_goto.py` EXEMPT, ten
 *   gotos); body after github.com/yannicksuter/mscharged-decomp @ b843f01 (CC0), 100 % with no pragma. The
 *   `.sbss` objects are defined last first.
 * RESIDUALS. `DWCi_GetConsoleFriendCode` names `DWCi_consoleFriendCode` where retail names `lbl_807957DC` (the low
 *   word).
 */

#include "types.h"
#include "Runtime.PPCEABI.H/memcpy.h"    /* memcpy: the runtime unit's header (rule 2) */
#include "NWC24/nwc24_msg.h"             /* NWC24iGetUserId: the NWC24 band's own header (rule 2) */
#include "VF/vf.h"                       /* VFipf2*: its owner's header (rule 2) */
#include "DWCi/dwc_init.h"               /* DWC_AllocEx, DWC_Free */
#include "DWCi/dwc_report.h"             /* DWC_Printf */
#include "DWCi/dwc_nonport.h"

/* 0x80507C40 (0x9E4): copies `len` bytes, by the widest unit both pointers can be aligned to (8, 4 or 2
 * bytes, after copying the bytes in front of the boundary), falling back to `memcpy` for odd distances. */
/* Source: github.com/yannicksuter/mscharged-decomp @ b843f01 src/RVL_SDK/dwc/R4QK01/dwc_nonport.c (CC0);
 * its gotos are the SDK's shape (owner exemption 2026-12-24). */
void DWCi_Np_CPUCopyFast(u8* destination, const u8* source, u32 size)
{
    u8* dst8 = destination;
    const u8* src8 = source;

    if (size > 32)
    {
        int relativeAlignment = ((u32)destination ^ (u32)source) & 15;

        if (relativeAlignment & 1)
        {
            goto copyBytes;
        }
        else if (relativeAlignment & 2)
        {
            // This SDK path consumes one byte for either nonzero prefix value.
            int prefix = 2 - ((u32)destination & 1);

            if (prefix != 0)
            {
                *destination = *src8++;
                source = src8;
                destination = destination + 1;
                --size;
            }
            goto copyHalfwords;
        }
        else if (relativeAlignment & 4)
        {
            int prefix = 4 - ((u32)destination & 3);

            switch (prefix)
            {
            case 3:
                *dst8++ = *src8++;
            case 2:
                *dst8++ = *src8++;
            case 1:
                *dst8 = *src8++;
                source = src8;
                destination = dst8 + 1;
                size -= prefix;
            }
            goto copyWords;
        }
        else
        {
            int prefix = 8 - ((u32)destination & 7);

            switch (prefix)
            {
            case 7:
                *dst8++ = *src8++;
            case 6:
                *dst8++ = *src8++;
            case 5:
                *dst8++ = *src8++;
            case 4:
                *dst8++ = *src8++;
            case 3:
                *dst8++ = *src8++;
            case 2:
                *dst8++ = *src8++;
            case 1:
                *dst8 = *src8++;
                source = src8;
                destination = dst8 + 1;
                size -= prefix;
            }
            goto copyDoublewords;
        }
    }
    else
    {
        if (((u32)destination & 7) == 0 && ((u32)source & 7) == 0)
        {
            goto copyDoublewords;
        }
        if (((u32)destination & 3) == 0 && ((u32)source & 3) == 0)
        {
            goto copyWords;
        }
        if (((u32)destination & 1) == 0 && ((u32)source & 1) == 0)
        {
            goto copyHalfwords;
        }
    }

copyBytes:
    memcpy(destination, source, size);
    return;

copyHalfwords:
    {
        u16* dst = (u16*)destination;
        const u16* src = (const u16*)source;
        int count = size >> 1;

        if (count != 0)
        {
            int blocks = count >> 4;

            while (blocks > 0)
            {
                dst[0] = src[0];
                dst[1] = src[1];
                dst[2] = src[2];
                dst[3] = src[3];
                dst[4] = src[4];
                dst[5] = src[5];
                dst[6] = src[6];
                dst[7] = src[7];
                dst[8] = src[8];
                dst[9] = src[9];
                dst[10] = src[10];
                dst[11] = src[11];
                dst[12] = src[12];
                dst[13] = src[13];
                dst[14] = src[14];
                dst[15] = src[15];
                dst += 16;
                src += 16;
                --blocks;
            }

            switch (count & 15)
            {
            case 15:
                *dst++ = *src++;
            case 14:
                *dst++ = *src++;
            case 13:
                *dst++ = *src++;
            case 12:
                *dst++ = *src++;
            case 11:
                *dst++ = *src++;
            case 10:
                *dst++ = *src++;
            case 9:
                *dst++ = *src++;
            case 8:
                *dst++ = *src++;
            case 7:
                *dst++ = *src++;
            case 6:
                *dst++ = *src++;
            case 5:
                *dst++ = *src++;
            case 4:
                *dst++ = *src++;
            case 3:
                *dst++ = *src++;
            case 2:
                *dst++ = *src++;
            case 1:
                *dst++ = *src++;
            }
        }

        dst8 = (u8*)dst;
        src8 = (const u8*)src;
        switch ((int)(size & 1))
        {
        case 1:
            *dst8++ = *src8++;
        }
        return;
    }

copyWords:
    {
        u32* dst = (u32*)destination;
        const u32* src = (const u32*)source;
        int count = size >> 2;

        if (count != 0)
        {
            int blocks = count >> 3;

            while (blocks > 0)
            {
                dst[0] = src[0];
                dst[1] = src[1];
                dst[2] = src[2];
                dst[3] = src[3];
                dst[4] = src[4];
                dst[5] = src[5];
                dst[6] = src[6];
                dst[7] = src[7];
                dst += 8;
                src += 8;
                --blocks;
            }

            switch (count & 7)
            {
            case 7:
                *dst++ = *src++;
            case 6:
                *dst++ = *src++;
            case 5:
                *dst++ = *src++;
            case 4:
                *dst++ = *src++;
            case 3:
                *dst++ = *src++;
            case 2:
                *dst++ = *src++;
            case 1:
                *dst++ = *src++;
            }
        }

        dst8 = (u8*)dst;
        src8 = (const u8*)src;
        switch ((int)(size & 3))
        {
        case 3:
            *dst8++ = *src8++;
        case 2:
            *dst8++ = *src8++;
        case 1:
            *dst8++ = *src8++;
        }
        return;
    }

copyDoublewords:
    {
        u64* dst = (u64*)destination;
        const u64* src = (const u64*)source;
        int count = size >> 3;

        if (count != 0)
        {
            int blocks = count >> 3;

            while (blocks > 0)
            {
                dst[0] = src[0];
                dst[1] = src[1];
                dst[2] = src[2];
                dst[3] = src[3];
                dst[4] = src[4];
                dst[5] = src[5];
                dst[6] = src[6];
                dst[7] = src[7];
                dst += 8;
                src += 8;
                --blocks;
            }

            switch (count & 7)
            {
            case 7:
                *dst++ = *src++;
            case 6:
                *dst++ = *src++;
            case 5:
                *dst++ = *src++;
            case 4:
                *dst++ = *src++;
            case 3:
                *dst++ = *src++;
            case 2:
                *dst++ = *src++;
            case 1:
                *dst++ = *src++;
            }
        }

        dst8 = (u8*)dst;
        src8 = (const u8*)src;
        switch ((int)(size & 7))
        {
        case 7:
            *dst8++ = *src8++;
        case 6:
            *dst8++ = *src8++;
        case 5:
            *dst8++ = *src8++;
        case 4:
            *dst8++ = *src8++;
        case 3:
            *dst8++ = *src8++;
        case 2:
            *dst8++ = *src8++;
        case 1:
            *dst8++ = *src8++;
        }
        return;
    }
}

/* 0x8062FFD0 (0x24) / 0x8062FFF4 (0x25): the two lines the friend-code reporter prints, the value
 * as `%016lld` (the 64-bit pair `DWCi_consoleFriendCode`/`0xDC` prints as two varargs registers). */
char DWCi_reportFriendCodeFormat[] = " get console friend code = %016lld\n";
char DWCi_reportFriendCodeFailedFormat[] = " failed to get console friend code.\n";

/* The unit's `.sbss` run, defined in reverse: MWCC emits `.sbss` objects last first. */
u64 DWCi_consoleFriendCode;
s32 DWCi_friendCodeReady;

/* 0x80508630 (0x118): the console's friend code, fetched once.  The first call brings the file
 * system up, takes the two blocks `DWC_AllocEx` hands it, reads the id into the unit's own
 * `.sbss` value and reports it; every later call answers out of that value. */
u64 DWCi_GetConsoleFriendCode(void) {
    s32 vfInitialized;
    u8* first;
    u8* second;

    if (DWCi_friendCodeReady == 0) {
        vfInitialized = VFipf2IsInitialized();
        first = DWC_AllocEx(3, 0x4000, 0x20);
        second = DWC_AllocEx(3, 0x8000, 0x20);
        DWCi_friendCodeReady = 1;
        if (vfInitialized != 1) {
        VFipf2Init(second, 0x8000);
        }
        if (NWC24iGetUserId((u32*)&DWCi_consoleFriendCode) == 0) {
        DWC_Printf(0x8000000, DWCi_reportFriendCodeFormat, DWCi_consoleFriendCode);
        } else {
        DWC_Printf(0x8000000, DWCi_reportFriendCodeFailedFormat);
        DWCi_consoleFriendCode = 0;
        }
        if (vfInitialized != 1) {
        VFipf2Shutdown();
        }
        DWC_Free(3, first, 0);
        DWC_Free(3, second, 0);
    }
    return DWCi_consoleFriendCode;
}
