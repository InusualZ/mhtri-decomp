/*
 * MSL_C/string.c - the C string routines: `strcpy`, `strncpy`, `strcat`, `strcmp`, `strncmp`, `strchr`, `strrchr`,
 *    `strtok`, `strstr`.
 *
 * RANGE. .text 0x8045F554..0x8045F9E8 (9 functions in the map, 0x494 B); .sdata 0x80793CE8..0x80793CF0; .sdata2
 *    0x8079CA00..0x8079CA08.
 * FLAGS. the `Runtime.PPCEABI.H` lib's `cflags_ppceabi`; `#pragma ipa file` is what moves the pooled "" literal from
 *    `.rodata` to `.sdata2` (the target has no `.rodata`); code scores are the same with and without it.
 * NAMES. file name GUESS (MSL `string`); `strtok` is the map's name and a GUESS (the dump has a placeholder there); `strlen` is registered separately (`MSL/strlen.cpp`); the statics
 *    `strtok_empty_string` and `strtok_cursor` are GUESS (the first is the never-written empty pointer the second
 *    is reset to).
 * EVIDENCE. `strtok`'s two `.sdata` statics (0x80793CE8 / 0x80793CEC) point at the pooled empty string `.sdata2`
 *    0x8079CA00; no function of the run calls outside it.
 * NAMES. the map rows of the two statics carry the compiler's function-local names
 *    (`@LOCAL@strtok__FPcPCc@strtok_empty_string`, `@LOCAL@strtok__FPcPCc@strtok_cursor@0`), so `.sdata` pairs by name.
 * SHAPES. `strcpy` and `strcmp` are MSL's own word-at-a-time bodies, `register` locals and `goto bytecopy`/`goto adjust`
 *    included, after koopthekoopa/wii-ipl (CC0, 43469364f615), libs/MSL/src/MSL_Common/string.c.
 *    `strstr` is byte-identical: the needle guard is one `needle == 0 || (first = *needle) == 0` return (retail's
 *    `beqlr` + `bne`/`blr` pair) and regsim search's exact plan declares the inner block's `a`, `b`, `p`, `q` in that order.
 * SHAPES. `strtok` keeps its two pointers as function-local statics (the last-byte store then precedes the cursor
 *    store, as retail has it; the statics are those of github.com/Cenzo239/radiant-dawn-decomp @ e1413d0
 *    lib/wiiplay/src/MSL/string.c, CC0).
 */
#pragma ipa file
#include "types.h"

/* The zero-byte test's constants. */
#define K1 0x80808080
#define K2 0xfefefeff

char* strcpy(char* dst, const char* src) {
    register u8* destb;
    register u8* fromb;
    register u32 w, t, align;
    register u32 k1;
    register u32 k2;

    fromb = (u8*)src;
    destb = (u8*)dst;

    if ((align = ((int)fromb & 3)) != ((int)destb & 3)) {
        goto bytecopy;
    }

    if (align) {
        if ((*destb = *fromb) == 0) {
            return dst;
        }

        for (align = 3 - align; align; align--) {
            if ((*(++destb) = *(++fromb)) == 0) {
                return dst;
            }
        }

        ++destb;
        ++fromb;
    }

    k1 = K1;
    k2 = K2;

    w = *((int*)(fromb));
    t = w + k2;
    t &= ~w;
    t &= k1;
    if (t) {
        goto bytecopy;
    }

    --((int*)(destb));

    do {
        *(++((int*)(destb))) = w;
        w = *(++((int*)(fromb)));
        t = w + k2;
        t &= ~w;
        t &= k1;

        if (t) {
            goto adjust;
        }
    } while (1);

adjust:
    ++((int*)(destb));
bytecopy:
    if ((*destb = *fromb) == 0) {
        return dst;
    }
    do {
        if ((*(++destb) = *(++fromb)) == 0) {
            return dst;
        }

    } while (1);

    return dst;
}

char* strncpy(char* dst, const char* src, u32 n)
{
    const u8* s = (const u8*)src;
    u8* d = (u8*)dst;

    s--;
    d--;
    n++;
    while (--n != 0) {
        u32 c = *++s;
        *++d = c;
        if (c == 0) {
            while (--n != 0) {
                *++d = 0;
            }
            return dst;
        }
    }
    return dst;
}

char* strcat(char* dst, const char* src)
{
    const u8* s = (const u8*)src;
    u8* d = (u8*)dst;
    u32 c;

    s--;
    d--;
    do {
        c = *++d;
    } while (c != 0);
    d--;
    do {
        c = *++s;
        *++d = c;
    } while (c != 0);
    return dst;
}

int strcmp(const char* a, const char* b) {
    register u8* left = (u8*)a;
    register u8* right = (u8*)b;
    s32 k1, k2, align, x, dist;
    u32 l1, r1;

    l1 = *left;
    r1 = *right;
    dist = l1 - r1;

    if (dist) {
        return dist;
    }

    if ((align = ((u32)left & 3)) != ((u32)right & 3)) {
        goto bytecopy;
    }
    if (align) {
        if (l1 == 0) {
            return (0);
        }
        for (align = 3 - align; align; align--) {
            l1 = *(++left);
            r1 = *(++right);
            if (l1 - r1) {
                return (l1 - r1);
            }
            if (l1 == 0) {
                return (0);
            }
        }
        left++;
        right++;
    }

    k1 = K1;
    k2 = K2;
    l1 = *(int*)left;
    r1 = *(int*)right;
    x = l1 + k2;
    x &= ~l1;
    if (x & k1) {
        goto adjust;
    }
    while (l1 == r1) {
        l1 = *(++((int*)(left)));
        r1 = *(++((int*)(right)));
        x = l1 + k2;
        if (x & k1) {
            goto adjust;
        }
    }

adjust:
    l1 = *left;
    r1 = *right;
    dist = l1 - r1;
    if (dist) {
        return (dist);
    }
bytecopy:
    if (l1 == 0) {
        return (0);
    }
    do {
        l1 = *(++left);
        r1 = *(++right);
        if (l1 - r1) {
            return (l1 - r1);
        }
        if (l1 == 0) {
            return (0);
        }
    } while (1);
}

int strncmp(const char* a, const char* b, u32 n)
{
    const u8* p = (const u8*)a;
    const u8* q = (const u8*)b;
    u32 c;
    u32 d;

    p--;
    q--;
    n++;
    while (--n != 0) {
        c = *++p;
        d = *++q;
        if (c != d) {
            return c - d;
        }
        if (c == 0) {
            break;
        }
    }
    return 0;
}

char* strchr(const char* s, int ch)
{
    const u8* p = &((const u8*)s)[-1];
    u32 want = (u8)ch;
    u32 c;

    while ((c = *++p) != 0) {
        if (c == want) {
            return (char*)p;
        }
    }
    if (want != 0) {
        return 0;
    }
    return (char*)p;
}

char* strrchr(const char* s, int ch)
{
    const u8* last = 0;
    const u8* p = &((const u8*)s)[-1];
    u32 want = (u8)ch;
    u32 c;

    while ((c = *++p) != 0) {
        if (c == want) {
            last = p;
        }
    }
    if (last != 0) {
        return (char*)last;
    }
    if (want != 0) {
        return 0;
    }
    return (char*)p;
}


char* strtok(char* str, const char* set)
{
    static char* strtok_empty_string = "";
    static char* strtok_cursor = "";
    u8 table[32] = {0};
    const u8* d;
    const u8* start;
    u32 c;

    if (str != 0) {
        strtok_cursor = str;
    }
    d = (const u8*)set;
    d--;
    while ((c = *++d) != 0) {
        table[(c >> 3) & 0x1F] |= (u8)(1 << (c & 7));
    }
    start = (const u8*)strtok_cursor;
    d = start - 1;
    while ((c = *++d) != 0) {
        if (!(table[(c >> 3) & 0x1F] & (u8)(1 << (c & 7)))) {
            break;
        }
    }
    if (c == 0) {
        strtok_cursor = strtok_empty_string;
        return 0;
    }
    start = d;
    while ((c = *++d) != 0) {
        if (table[(c >> 3) & 0x1F] & (u8)(1 << (c & 7))) {
            break;
        }
    }
    if (c == 0) {
        strtok_cursor = strtok_empty_string;
    } else {
        char* t = (char*)d;

        strtok_cursor = ++t;
        *(t - 1) = 0;
    }
    return (char*)start;
}

char* strstr(const char* haystack, const char* needle)
{
    const u8* h = (const u8*)haystack;
    u32 c;
    u32 first;

    h--;
    if (needle == 0 || (first = *(const u8*)needle) == 0) {
        return (char*)haystack;
    }
    while ((c = *++h) != 0) {
        if (c == first) {
            u32 a;
            u32 b;
            const u8* p = h - 1;
            const u8* q = (const u8*)needle;

            q--;
            do {
                a = *++p;
                b = *++q;
            } while (a == b && a != 0);
            if (b == 0) {
                return (char*)h;
            }
        }
    }
    return 0;
}
