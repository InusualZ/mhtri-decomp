/*
 * Runtime.PPCEABI.H/TRK_interrupt_vector_stubs.c - the remainder and the handler stubs of the Metrowerks TRK interrupt-vector image.
 *
 * RANGE. .init 0x80004514..0x800062C0 (7596 B), part of the 8,000 B TRK exception-vector table that sits
 *   between memset.c and __start.c: the reset slot, then 24 handler stubs at a 0x100 stride (0x200..0x1F00) -
 *   each saving r2-r4 in SPRG1-3, planting `TRKInterruptHandler` in SRR0 and returning with rfi - with zero
 *   padding everywhere else.
 * SHAPES. one `nofralloc` asm function.  The stride is position coding (a raw copy to 0x80000000 puts each
 *   handler at its own vector); no function alignment reaches it (`-func_align 256` is an unknown option) and
 *   MWCC's assembler has no `.org`, so the padding is written out as zero words.  The stubs load the handler's
 *   address through `@h`/`@l`: retail's object carries R_PPC_ADDR16_HI/LO relocations there.
 *
 * Why this file ends/starts here: 0x80004514 is referenced by name from `.data+0x3ea8` of
 * `auto_07_8057C820_data.o`, and MWCC pads every object in .init to 8 bytes, so the only place that
 * label can live is the start of an object.  The image is therefore two units.
 * NAMES. `gTRKSystemResetVectorSlot` is a weak GUESS: all that is known is that the address lies inside the
 *   0x100 (system reset) vector's 256-byte slot and that its bytes are zero.
 *
 * Nothing in the image is executed: no `lis`/`addi` base lands in the range and no 4-byte literal
 * 0x80004380 exists in the DOL, so it is dead runtime-library data kept because its object was linked
 * whole (docs/init-section.md).
 */

#include "types.h"
#include "TRK/targimpl.h"

/* Runs of zero words between the stubs. */
#define TRK_PAD_1 opword 0;
#define TRK_PAD_4 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1
#define TRK_PAD_16 TRK_PAD_4 TRK_PAD_4 TRK_PAD_4 TRK_PAD_4
#define TRK_PAD_64 TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_16

/* 0x80004514 (0x1DAC): the vector image from the reset slot to the last handler stub. */
__declspec(section ".init") asm void gTRKSystemResetVectorSlot(void)
{
    nofralloc
    TRK_PAD_16 TRK_PAD_4 TRK_PAD_4 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x80004514 */
    mtsprg 1, r2
    mfsrr0 r2
    icbi 0, r2
    mfdar r2
    dcbi 0, r2
    mfsprg r2, 1
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x200
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_4 TRK_PAD_4 TRK_PAD_4 TRK_PAD_1   /* 0x800045CC */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x300
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x800046B4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x400
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x800047B4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x500
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x800048B4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x600
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x800049B4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x700
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x80004AB4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x800
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x80004BB4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x900
    rfi
    TRK_PAD_64 TRK_PAD_64 TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x80004CB4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0xC00
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x80004FB4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0xD00
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x800050B4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0xE00
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x800051B4 */
    b L_0DC0
    TRK_PAD_4 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x80005284 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0xF20
    rfi
L_0DC0:
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0xF00
    rfi
    TRK_PAD_16 TRK_PAD_4 TRK_PAD_4 TRK_PAD_4 TRK_PAD_1 TRK_PAD_1   /* 0x80005308 */
    mtsprg 1, r2
    mfcr r2
    mtsprg 2, r2
    mfmsr r2
    andis. r2, r2, 2
    beq L_0E9C
    mfmsr r2
    xoris r2, r2, 2
    sync
    mtmsr r2
    sync
    mtsprg 1, r2
L_0E9C:
    mfsprg r2, 2
    mtcr r2
    mfsprg r2, 1
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x1000
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_4   /* 0x800053F0 */
    mtsprg 1, r2
    mfcr r2
    mtsprg 2, r2
    mfmsr r2
    andis. r2, r2, 2
    beq L_0F9C
    mfmsr r2
    xoris r2, r2, 2
    sync
    mtmsr r2
    sync
    mtsprg 1, r2
L_0F9C:
    mfsprg r2, 2
    mtcr r2
    mfsprg r2, 1
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x1100
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_4   /* 0x800054F0 */
    mtsprg 1, r2
    mfcr r2
    mtsprg 2, r2
    mfmsr r2
    andis. r2, r2, 2
    beq L_109C
    mfmsr r2
    xoris r2, r2, 2
    sync
    mtmsr r2
    sync
    mtsprg 1, r2
L_109C:
    mfsprg r2, 2
    mtcr r2
    mfsprg r2, 1
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x1200
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_4   /* 0x800055F0 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x1300
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x800056B4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x1400
    rfi
    TRK_PAD_64 TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x800057B4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x1600
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x800059B4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x1700
    rfi
    TRK_PAD_64 TRK_PAD_64 TRK_PAD_64 TRK_PAD_64 TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x80005AB4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x1C00
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x80005FB4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x1D00
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x800060B4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x1E00
    rfi
    TRK_PAD_16 TRK_PAD_16 TRK_PAD_16 TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x800061B4 */
    mtsprg 1, r2
    mtsprg 2, r3
    mtsprg 3, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 48
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, 0x1F00
    rfi
    TRK_PAD_1 TRK_PAD_1 TRK_PAD_1   /* 0x800062B4 */
}
