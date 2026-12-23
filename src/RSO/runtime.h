/*
 * Declarations for the symbols `src/RSO/runtime.c` owns (rule 2).
 *
 * `RSOModule` is the RSO file header (size 0x58); the consumers use `bss_size`, `prolog` and `epilog`.
 */
#ifndef MHTRI_RSO_RUNTIME_H
#define MHTRI_RSO_RUNTIME_H

#include "types.h"

/* One symbol table of a module: entries, their size in bytes and the string table. */
/* size: 0xC */
typedef struct RSOSymbolHeader {
    /* +0x00 */ u32 tableOffset;
    /* +0x04 */ u32 tableSize;
    /* +0x08 */ u32 stringOffset;
} RSOSymbolHeader;

/* The RSO file header; the offset fields become addresses once the module is located. */
/* size: 0x58 */
typedef struct RSOModule {
    /* +0x00 */ struct RSOModule* next_module_link;
    /* +0x04 */ struct RSOModule* prev_module_link;
    /* +0x08 */ u32 section_count;
    /* +0x0C */ u32 section_info_offset;
    /* +0x10 */ u32 module_name_offset;
    /* +0x14 */ u32 module_name_size;
    /* +0x18 */ u32 module_version;
    /* +0x1C */ u32 bss_size;
    /* +0x20 */ u8 prolog_section_index;
    /* +0x21 */ u8 epilog_section_index;
    /* +0x22 */ u8 unresolved_section_index;
    /* +0x23 */ u8 bss_section_index;
    union {
        /* +0x24 */ void (*prolog)(struct RSOModule*);
        /* +0x24 */ u32 prolog_function_offset;
    };
    union {
        /* +0x28 */ void (*epilog)(struct RSOModule*);
        /* +0x28 */ u32 epilog_function_offset;
    };
    /* +0x2C */ u32 unresolved_function_offset;
    /* +0x30 */ u32 internal_relocation_table_offset;
    /* +0x34 */ u32 internal_relocation_table_size;
    /* +0x38 */ u32 external_relocation_table_offset;
    /* +0x3C */ u32 external_relocation_table_size;
    /* +0x40 */ RSOSymbolHeader expHeader;
    /* +0x4C */ RSOSymbolHeader impHeader;
} RSOModule;

#ifdef __cplusplus
extern "C" {
#endif

/* 0x804D9EC4: fills the section table of the DOL's own module. */
BOOL RSOStaticLocateObject(RSOModule* module);

/* 0x804DA7E4: FALSE while any import still points at the unresolved handler. */
BOOL RSOIsImportSymbolResolvedAll(RSOModule* module);

/* 0x804DAE40 (0x70): resets the module queue, locates the static module and queues it. */
BOOL RSOListInit(RSOModule* staticRso);

/* 0x804DAF8C (0x8): locates `newRso`, links it both ways with every queued module and queues it. */
/* untyped: byte range (the module's bss buffer) */
BOOL RSOLinkList(RSOModule* newRso, void* bss);

/* 0x804DAF94 (0xB8): dequeues `oldRso`, unlinks it from every queued module and un-locates it. */
BOOL RSOUnLinkList(RSOModule* oldRso);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_RSO_RUNTIME_H */
