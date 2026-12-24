/*
 * NHTTP declarations with no registered owner (docs/plan.md 6.5 rule 2).
 *
 * The NHTTP library's info block `NHTTPi_systemInfo` (`.bss` 0x80762C60, 0x51A B) is inside `NHTTP/d_nhttp.c`'s
 * `.bss` claim (0x80762C20..0x80763900), so it is declared in `NHTTP/d_nhttp.h` (rule 2).
 *
 * The singleton slot `NHTTPi_systemInfoP` (`.sbss` 0x80795884) that `NHTTPi_GetSystemInfoP` lazily
 * points at it was declared here too until `d_nhttp.c` claimed the 16-byte `.sbss` run
 * 0x80795878..0x80795888 (rule 12); the slot is now that unit's own object, so this header no
 * longer names it.
 *
 * `struct NHTTPInfo`'s definition stays with the unit that reconstructs it
 * (`NHTTP/d_nhttp.h`), so only the forward declaration is here.
 */
#ifndef MHTRI_UNSPLIT_NHTTP_H
#define MHTRI_UNSPLIT_NHTTP_H

#include "types.h"

struct NHTTPInfo;

#endif /* MHTRI_UNSPLIT_NHTTP_H */
