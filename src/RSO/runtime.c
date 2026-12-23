/*
 * RSO runtime (DOL side): the loader/linker that rebases a loaded module and resolves its imports.
 *
 * RANGE. `.text` 0x804D9B4C..0x804DB050, thirteen functions; `.data` 0x80629B90..0x80629CA8 (the
 *   message strings and RSOStaticLocateObject's jump table); `.sbss` 0x80795440..0x80795448 (the module
 *   list).
 * FLAGS. `cflags_rso` with `mw_version: GC/3.0a3` (configure.py has the evidence).  The unit turns
 *   `pool_strings` and `readonly_strings` off: retail keeps each message 4-aligned in `.data`; pooled or
 *   read-only strings leave RSOStaticLocateObject, RSORelocate and RSORelocateSmallDataSection short of
 *   the retail stream.  RSORelocate wants level 3 and carries a scoped `optimization_level` pragma.
 * NAMES. The RVL SDK RSO API.  LocateObject, RSOStaticLocateObject, FindExportIndex, RSORelocate,
 *   RSORelocateSmallDataSection and the inline helpers follow github.com/doldecomp/forecast (CC0)
 *   92a5782ad2ff `src/revolution/RSO/RSOLink.c`; RSOLink, RSOUnLink, RSOIsImportSymbolResolvedAll and
 *   RSOLinkListFixed follow github.com/koopthekoopa/wii-ipl (CC0) 43469364f615
 *   `libs/RVL_SDK/src/rso/RSOLink.c` and `libs/RVL_SDK/include/revolution/rso.h`.  RSOSetImportSymbol
 *   is a GUESS (the helper both link directions inline).  The remaining names come from the shared
 *   memory dump (`docs/memory-dump.md`).
 * SHAPES. The helpers are `static inline`.  RSOUnresolveImportSymbolAll keeps its loop spelled out with
 *   `count`, `rel`, `impTab` declared after `i`; RSOSetImportSymbol declares `impTab` before `rel`.  Each
 *   order is what colours the last loop of its callers as retail does.
 */

#include "RSO/runtime.h"

#pragma pool_strings off
#pragma readonly_strings off

/* One entry of the section table. */
/* size: 0x8 */
typedef struct RSOSectionInfo {
    u32 offset; /* +0x00 */
    u32 size;   /* +0x04 */
} RSOSectionInfo;

/* One relocation record; the low byte of `info` is the R_PPC_* type, the rest an index. */
/* size: 0xC */
typedef struct RSORel {
    u32 offset; /* +0x00 */
    u32 info;   /* +0x04 */
    u32 addend; /* +0x08 */
} RSORel;

/* One export symbol; the table is sorted by `hash`. */
/* size: 0x10 */
typedef struct RSOExportTable {
    u32 strOffset; /* +0x00 */
    u32 value;     /* +0x04 */
    u32 section;   /* +0x08 */
    u32 hash;      /* +0x0C */
} RSOExportTable;

/* One import symbol. */
/* size: 0xC */
typedef struct RSOImportTable {
    u32 strOffset; /* +0x00 */
    u32 value;     /* +0x04 */
    u32 relOffset; /* +0x08 */
} RSOImportTable;

extern int strcmp(const char*, const char*);
extern void* memset(void*, int, u32);
extern void DCFlushRange(void* addr, u32 nBytes);
extern void ICInvalidateRange(void* addr, u32 nBytes);
extern void OSReport(const char* fmt, ...);

/* The four 4-byte hooks immediately before the unit (RSO/rso_notify.c). */
extern void RSONotifyModuleLoaded(RSOModule* module);
extern void RSONotifyModuleUnloaded(void);
extern void RSONotifyPreRSOLink(void);
extern void RSONotifyPostRSOLink(RSOModule* rsoImp, RSOModule* rsoExp);

int FindExportIndex(const RSOModule* rso, const char* name);
void RSORelocate(RSORel* rel, int index, u32 offset);
void RSORelocateSmallDataSection(RSOModule* rsoImp, int impIndex, RSOModule* rsoExp);

/* RSO section load addresses, resolved by the linker script. */
extern char _f_init[];
extern char _f_text[];
extern char _f_rodata[];
extern char _f_data[];
extern char _f_bss[];
extern char _f_sdata[];
extern char _f_sdata2[];
extern char _f_sbss[];
extern char _f_sbss2[];

static inline RSOImportTable* RSOGetImport(const RSOSymbolHeader* imp)
{
    return (RSOImportTable*)imp->tableOffset;
}

static inline char* RSOGetImportSymbolName(const RSOSymbolHeader* imp, u32 index)
{
    RSOImportTable* impTab = &RSOGetImport(imp)[index];
    return (char*)impTab->strOffset + imp->stringOffset;
}

static inline int RSOGetNumImportSymbols(const RSOSymbolHeader* imp)
{
    return imp->tableSize / sizeof(RSOImportTable);
}

/* Points every import at the module's unresolved-function handler and patches its records. */
static inline void RSOUnresolveImportSymbolAll(RSOModule* rso)
{
    int i;
    int count;
    RSORel* rel;
    RSOImportTable* impTab;

    count = RSOGetNumImportSymbols(&rso->impHeader);
    for (i = 0; i < count; i++) {
        impTab = &RSOGetImport(&rso->impHeader)[i];
        impTab->value = rso->unresolved_function_offset;
        rel = (RSORel*)(rso->external_relocation_table_offset + impTab->relOffset);
        while ((rel->info >> 8) == (u32)i) {
            RSORelocate(rel, 0, impTab->value);
            rel++;
        }
    }
}

static inline int RSOGetNumExportSymbols(const RSOSymbolHeader* exp)
{
    return exp->tableSize / sizeof(RSOExportTable);
}

/* ELF symbol hash; the export table is sorted by it. */
static inline u32 RSOGetHash(const char* name)
{
    u32 h = 0;
    u32 g;

    while (*name != 0) {
        h = (h << 4) + *name++;
        g = h & 0xF0000000;
        if (g != 0) {
            h ^= g >> 24;
        }
        h &= ~g;
    }
    return h;
}

static inline char* RSOGetExportSymbolName(const RSOSymbolHeader* exp, int index)
{
    RSOExportTable* expTab = (RSOExportTable*)exp->tableOffset + index;
    return (char*)expTab->strOffset + exp->stringOffset;
}

/* The export entry of a symbol, or NULL. */
static inline RSOExportTable* RSOFindSymbol(const RSOModule* rso, const char* name)
{
    int index = FindExportIndex(rso, name);

    if (index == -1) {
        return NULL;
    } else {
        return &((RSOExportTable*)rso->expHeader.tableOffset)[index];
    }
}

/* The address of an exported symbol, or 0. */
static inline u32 RSOFindExportSymbolAddr(const RSOModule* rso, const char* name)
{
    int index = FindExportIndex(rso, name);

    if (index == -1) {
        return 0;
    } else {
        RSOExportTable* expTab = &((RSOExportTable*)rso->expHeader.tableOffset)[index];
        RSOSectionInfo* expSec = &((RSOSectionInfo*)rso->section_info_offset)[expTab->section];
        return expSec->offset + expTab->value;
    }
}

/* Writes one import's value and patches every relocation record that refers to it. */
static inline void RSOSetImportSymbol(RSOModule* rso, int index, u32 addr)
{
    RSOImportTable* impTab = &RSOGetImport(&rso->impHeader)[index];
    RSORel* rel;

    impTab->value = addr;
    rel = (RSORel*)(rso->external_relocation_table_offset + impTab->relOffset);
    while ((rel->info >> 8) == (u32)index) {
        RSORelocate(rel, 0, impTab->value);
        rel++;
    }
}

static inline void RSOUnresolveImportSymbol(RSOModule* rso, int index)
{
    RSOSetImportSymbol(rso, index, rso->unresolved_function_offset);
}

/* ---- retail address order --------------------------------------------- */

/* Turns the offsets of a freshly loaded module into addresses, applies its internal relocations and
 * points all of its imports at the unresolved handler. */
BOOL LocateObject(RSOModule* module, void* bss, int fixLevel) /* untyped: byte range (the bss buffer) */
{
    u32 i;
    RSOSectionInfo* si;
    RSORel* intRel;
    u32 count;

    module->bss_section_index = 0;
    module->section_info_offset += (u32)module;
    module->module_name_offset += (u32)module;
    module->internal_relocation_table_offset += (u32)module;
    module->external_relocation_table_offset += (u32)module;
    module->expHeader.tableOffset += (u32)module;
    module->expHeader.stringOffset += (u32)module;
    module->impHeader.tableOffset += (u32)module;
    module->impHeader.stringOffset += (u32)module;

    for (i = 1; i < module->section_count; i++) {
        si = &((RSOSectionInfo*)module->section_info_offset)[i];
        if (si->offset != 0) {
            si->offset += (u32)module;
        } else if (si->size != 0) {
            module->bss_section_index = i;
            si->offset = (u32)bss;
        }
    }

    if (module->prolog_section_index != 0) {
        module->prolog_function_offset +=
            ((RSOSectionInfo*)module->section_info_offset)[module->prolog_section_index].offset;
    }
    if (module->epilog_section_index != 0) {
        module->epilog_function_offset +=
            ((RSOSectionInfo*)module->section_info_offset)[module->epilog_section_index].offset;
    }
    if (module->unresolved_section_index != 0) {
        module->unresolved_function_offset +=
            ((RSOSectionInfo*)module->section_info_offset)[module->unresolved_section_index].offset;
    }

    count = module->internal_relocation_table_size / sizeof(RSORel);
    for (i = 0; i < count; i++) {
        intRel = &((RSORel*)module->internal_relocation_table_offset)[i];
        intRel->offset += (u32)module;
        RSORelocate(intRel, 0, ((RSOSectionInfo*)module->section_info_offset)[intRel->info >> 8].offset);
    }

    if (fixLevel >= 1) {
        module->internal_relocation_table_size = 0;
    }

    count = module->external_relocation_table_size / sizeof(RSORel);
    for (i = 0; i < count; i++) {
        ((RSORel*)module->external_relocation_table_offset)[i].offset += (u32)module;
    }

    RSOUnresolveImportSymbolAll(module);

    if (fixLevel <= 1) {
        memset(bss, 0, module->bss_size);
    }

    RSONotifyModuleLoaded(module);
    return TRUE;
}

/* Fills each section-table entry with the address of the linker section it names (or zeroes it),
 * reports unknown sections, then rebases the external relocation record table. */
BOOL RSOStaticLocateObject(RSOModule* module)
{
    u32 i;
    u32 count;
    RSOSectionInfo* si;
    RSORel* extRel;

    module->bss_section_index = 0;

    module->section_info_offset += (u32)module;
    module->module_name_offset += (u32)module;
    module->internal_relocation_table_offset += (u32)module;
    module->external_relocation_table_offset += (u32)module;
    module->expHeader.tableOffset += (u32)module;
    module->expHeader.stringOffset += (u32)module;
    module->impHeader.tableOffset += (u32)module;
    module->impHeader.stringOffset += (u32)module;

    for (i = 1; i < module->section_count; i++) {
        si = &((RSOSectionInfo*)module->section_info_offset)[i];
        switch (i) {
        case 1:
            si->offset = (u32)_f_init;
            break;
        case 2:
            si->offset = (u32)_f_text;
            break;
        case 3:
            if (si->size != 0) {
                OSReport("Warrning! .ctors section[%d]! size=%x\n", i, si->size);
            }
            si->offset = 0;
            break;
        case 4:
            if (si->size != 0) {
                OSReport("Warrning! .dtors section[%d]! size=%x\n", i, si->size);
            }
            si->offset = 0;
            break;
        case 5:
            si->offset = (u32)_f_rodata;
            break;
        case 6:
            si->offset = (u32)_f_data;
            break;
        case 7:
            si->offset = (u32)_f_bss;
            break;
        case 8:
            si->offset = (u32)_f_sdata;
            break;
        case 11:
            si->offset = (u32)_f_sbss;
            break;
        case 9:
            si->offset = (u32)_f_sdata2;
            break;
        case 12:
            si->offset = (u32)_f_sbss2;
            break;
        case 10:
            si->offset = 0;
            break;
        case 13:
            si->offset = 0;
            break;
        default:
            if (si->size != 0) {
                OSReport("Warrning! unknown section[%d]! size=%x\n", i, si->size);
            }
            si->offset = 0;
            break;
        }
    }

    count = module->external_relocation_table_size / sizeof(RSORel);
    for (i = 0; i < count; i++) {
        extRel = &((RSORel*)module->external_relocation_table_offset)[i];
        extRel->offset += (u32)module;
    }

    return TRUE;
}

/* Undoes the locate step: turns every address stored in the object back into an offset relative
 * to the object, so the module can be moved. */
int RSOUnLocateObject(RSOModule* pObject)
{
    u32 base = (u32)pObject;
    int i;
    int n;

    RSONotifyModuleUnloaded();

    n = pObject->external_relocation_table_size / 12;
    for (i = 0; i < n; i++) {
        ((RSORel*)pObject->external_relocation_table_offset)[i].offset -= base;
    }

    n = pObject->internal_relocation_table_size / 12;
    for (i = 0; i < n; i++) {
        ((RSORel*)pObject->internal_relocation_table_offset)[i].offset -= base;
    }

    if (pObject->prolog_section_index != 0)
        pObject->prolog_function_offset -= ((RSOSectionInfo*)pObject->section_info_offset)[pObject->prolog_section_index].offset;
    if (pObject->epilog_section_index != 0)
        pObject->epilog_function_offset -= ((RSOSectionInfo*)pObject->section_info_offset)[pObject->epilog_section_index].offset;
    if (pObject->unresolved_section_index != 0)
        pObject->unresolved_function_offset -= ((RSOSectionInfo*)pObject->section_info_offset)[pObject->unresolved_section_index].offset;

    for (i = 1; i < pObject->section_count; i++) {
        RSOSectionInfo* pEntry = &((RSOSectionInfo*)pObject->section_info_offset)[i];

        if (i == pObject->bss_section_index) {
            pObject->bss_section_index = 0;
            pEntry->offset = 0;
        } else if (pEntry->offset != 0) {
            pEntry->offset -= base;
        }
    }

    pObject->section_info_offset -= base;
    pObject->module_name_offset -= base;
    pObject->internal_relocation_table_offset -= base;
    pObject->external_relocation_table_offset -= base;
    pObject->expHeader.tableOffset -= base;
    pObject->expHeader.stringOffset -= base;
    pObject->impHeader.tableOffset -= base;
    pObject->impHeader.stringOffset -= base;

    return TRUE;
}

/* Resolves the imports of `rsoImp` that `rsoExp` exports and returns how many were resolved. */
int RSOLink(RSOModule* rsoImp, RSOModule* rsoExp)
{
    RSOSymbolHeader* imp = &rsoImp->impHeader;
    int i;
    int resolved = 0;
    int count = RSOGetNumImportSymbols(imp);
    RSOImportTable* impTab = (RSOImportTable*)imp->tableOffset;
    const char* impName;
    u32 addr;

    RSONotifyPreRSOLink();

    for (i = 0; i < count; i++, impTab++) {
        impName = (const char*)(impTab->strOffset + imp->stringOffset);
        if (impName != NULL) {
            RSORelocateSmallDataSection(rsoImp, i, rsoExp);
            addr = RSOFindExportSymbolAddr(rsoExp, impName);
            if (addr != 0) {
                RSOSetImportSymbol(rsoImp, i, addr);
                resolved++;
            }
        }
    }

    RSONotifyPostRSOLink(rsoImp, rsoExp);
    return resolved;
}

/* Points every import of `rsoImp` that `rsoExp` exports back at the unresolved handler. */
void RSOUnLink(RSOModule* rsoImp, RSOModule* rsoExp)
{
    RSOSymbolHeader* imp = &rsoImp->impHeader;
    int i;
    int count = RSOGetNumImportSymbols(imp);
    const char* impName;
    u32 addr;

    RSONotifyPreRSOLink();

    for (i = 0; i < count; i++) {
        impName = RSOGetImportSymbolName(imp, i);
        if (impName != NULL) {
            addr = RSOFindExportSymbolAddr(rsoExp, impName);
            if (addr != 0) {
                RSOUnresolveImportSymbol(rsoImp, i);
            }
        }
    }

    RSONotifyPostRSOLink(rsoImp, rsoExp);
}

/* Reports whether every import has been located: returns FALSE as soon as an import still holds
 * the unresolved-function stub address. */
BOOL RSOIsImportSymbolResolvedAll(RSOModule* pObject)
{
    int count = pObject->impHeader.tableSize / 12;
    u32 offset = 0;
    RSOImportTable* pEntry;

    while (count-- > 0) {
        pEntry = (RSOImportTable*)((u8*)pObject->impHeader.tableOffset + offset);
        if (pEntry->value == pObject->unresolved_function_offset)
            return FALSE;
        offset += 12;
    }
    return TRUE;
}

/* Looks a symbol up in the module's export table: binary search by hash, then a linear scan over the
 * equal hashes. */
int FindExportIndex(const RSOModule* rso, const char* name)
{
    u32 hash = RSOGetHash(name);
    u32 i;
    const char* expName;
    int count = RSOGetNumExportSymbols(&rso->expHeader);
    RSOExportTable* expTab = (RSOExportTable*)rso->expHeader.tableOffset;
    RSOExportTable* entry;
    int top = 0;
    int last = count - 1;
    int index = -1;

    if (count <= 0) {
        return -1;
    }

    while (index == -1) {
        i = (top + last) >> 1;
        entry = &expTab[i];

        if (hash > entry->hash) {
            if (top == (int)i) {
                index = last;
            } else {
                top = i;
            }
        } else if (hash < entry->hash) {
            if (top == (int)i) {
                index = top;
            } else {
                last = i;
            }
        } else {
            index = i;
        }
    }

    entry = &expTab[index];
    if (hash != entry->hash) {
        return -1;
    }

    expName = RSOGetExportSymbolName(&rso->expHeader, index);
    if (!strcmp(name, expName)) {
        return index;
    }

    for (i = index + 1; (int)i <= last; i++) {
        entry = &expTab[i];
        if (hash == entry->hash) {
            expName = RSOGetExportSymbolName(&rso->expHeader, i);
            if (!strcmp(name, expName)) {
                return i;
            }
        } else {
            i = last + 1;
        }
    }

    for (i = index - 1; (int)i >= top; i--) {
        entry = &expTab[i];
        if (hash == entry->hash) {
            expName = RSOGetExportSymbolName(&rso->expHeader, i);
            if (!strcmp(name, expName)) {
                return i;
            }
        } else {
            return -1;
        }
    }

    return -1;
}

/* Applies one R_PPC_* relocation to the word it points at, then flushes both caches over it. */
#pragma optimization_level 3
void RSORelocate(RSORel* rel, int index, u32 offset)
{
    u32* p;
    u32 x;
    u32 y;
    RSORel* targetRel = &rel[index];

    p = (u32*)targetRel->offset;

    switch ((u8)rel->info) {
    case 0: /* R_PPC_NONE */
        break;
    case 1: /* R_PPC_ADDR32 */
        *p = offset + rel->addend;
        break;
    case 2: /* R_PPC_ADDR24 */
        *p = (*p & 0xFC000003) | ((offset + rel->addend) & 0x03FFFFFC);
        break;
    case 3: /* R_PPC_ADDR16 */
        *(u16*)p = (u16)(offset + rel->addend);
        break;
    case 4: /* R_PPC_ADDR16_LO */
        *(u16*)p = (u16)(offset + rel->addend);
        break;
    case 5: /* R_PPC_ADDR16_HI */
        *(u16*)p = (u16)((offset + rel->addend) >> 16);
        break;
    case 6: /* R_PPC_ADDR16_HA */
        x = offset + rel->addend;
        *(u16*)p = (u16)((x >> 16) + ((x >> 15) & 1));
        break;
    case 7: /* R_PPC_ADDR14 */
    case 8: /* R_PPC_ADDR14_BRTAKEN */
    case 9: /* R_PPC_ADDR14_BRNTAKEN */
        *p = (*p & 0xFFFF0003) | ((offset + rel->addend) & 0xFFFC);
        break;
    case 10: /* R_PPC_REL24, with an out-of-range trap */
        x = offset + rel->addend - (u32)p;
        *p = (*p & 0xFC000003) | (x & 0x03FFFFFC);
        x = offset + rel->addend;
        y = ((u32)p & 0xFC000003) | ((((u32)p & 0x03FFFFFC) + (*p & 0x03FFFFFC)) & 0x03FFFFFC);
        if (x != 0 && x != y) {
            *p = (*p & 0xFC000003) | 0x03FFFFFC;
        }
        break;
    case 11: /* R_PPC_REL14 */
    case 12: /* R_PPC_REL14_BRTAKEN */
    case 13: /* R_PPC_REL14_BRNTAKEN */
        *p = (*p & 0xFFFF0003) | (((offset + rel->addend) - (u32)p) & 0xFFFC);
        break;
    case 109: /* R_PPC_EMB_SDA21, resolved by RSORelocateSmallDataSection */
        break;
    default:
        OSReport("OSLink: unknown relocation type %3d\n", (u8)rel->info);
        break;
    }

    DCFlushRange(p, 0x20);
    ICInvalidateRange(p, 0x20);
}
#pragma optimization_level 4

/* Patches every embedded SDA21 relocation of one import against the exporter's small data bases. */
void RSORelocateSmallDataSection(RSOModule* rsoImp, int impIndex, RSOModule* rsoExp)
{
    u8* p;
    u32 base;
    const char* impName;
    RSOImportTable* impTab;
    RSOExportTable* expTab;
    RSOExportTable* baseTab;
    RSORel* rel;
    RSOSectionInfo* si;

    impTab = &RSOGetImport(&rsoImp->impHeader)[impIndex];
    impName = RSOGetImportSymbolName(&rsoImp->impHeader, impIndex);
    rel = (RSORel*)((u8*)rsoImp->external_relocation_table_offset + impTab->relOffset);

    while ((rel->info >> 8) == (u32)impIndex) {
        if ((u8)rel->info == 109) {
            p = (u8*)rel->offset;

            switch ((u32)p & 3) {
            case 0:
                p += 1;
                break;
            case 2:
                p -= 1;
                break;
            case 3:
                p -= 2;
                break;
            }

            expTab = RSOFindSymbol(rsoExp, impName);
            if (expTab != NULL) {
                switch (expTab->section) {
                case 8:
                case 11:
                    *p = (*p & ~0x1F) | 0xD;
                    baseTab = RSOFindSymbol(rsoExp, "_SDA_BASE_");
                    if (baseTab == NULL) {
                        rel++;
                        continue;
                    }
                    base = baseTab->value;
                    break;
                case 9:
                case 12:
                    *p = (*p & ~0x1F) | 2;
                    baseTab = RSOFindSymbol(rsoExp, "_SDA2_BASE_");
                    if (baseTab == NULL) {
                        rel++;
                        continue;
                    }
                    base = baseTab->value;
                    break;
                case 10:
                case 13:
                    base = 0;
                    *p &= 0xE0;
                    break;
                case 0xF1:
                    OSReport("ERROR: incorrect R_PPC_EMB_SDA21 data.\n");
                    break;
                default:
                    OSReport("ERROR: incorrect R_PPC_EMB_SDA21 data.\n");
                    break;
                }

                si = &((RSOSectionInfo*)rsoExp->section_info_offset)[expTab->section];
                *(u16*)(p + 1) = (u16)((si->offset + expTab->value + rel->addend) - base);
                DCFlushRange(p, 0x20);
                ICInvalidateRange(p, 0x20);
            }
        }

        rel++;
    }
}

/* The queue of linked modules the list functions below maintain, head and tail. */
/* size: 0x8 */
typedef struct RSOModuleQueue {
    RSOModule* head; /* +0x00 */
    RSOModule* tail; /* +0x04 */
} RSOModuleQueue;

static RSOModuleQueue RSOModuleList;

/* Appends a module to the tail of the linked-module queue. */
static inline void EnqueueModule_(RSOModule* module)
{
    RSOModule* prev = RSOModuleList.tail;

    if (prev == NULL) {
        RSOModuleList.head = module;
    } else {
        prev->next_module_link = module;
    }
    module->prev_module_link = prev;
    module->next_module_link = NULL;
    RSOModuleList.tail = module;
}

/* Resets the queue, locates the static module and makes it the queue's only entry; returns the locate result. */
BOOL RSOListInit(RSOModule* staticRso)
{
    BOOL result;

    RSOModuleList.tail = NULL;
    RSOModuleList.head = NULL;
    result = RSOStaticLocateObject(staticRso);
    EnqueueModule_(staticRso);
    return result;
}

/* Locates a module, links it both ways with every queued module and queues it; from fix level 2 on
 * the work buffer is cleared and the relocation and import tables are dropped. */
/* untyped: byte range (the module's bss buffer, cleared with memset) */
BOOL RSOLinkListFixed(RSOModule* newRso, void* bss, int fixLevel)
{
    RSOModule* module;

    if (!LocateObject(newRso, bss, fixLevel)) {
        return FALSE;
    }
    for (module = RSOModuleList.head; module != NULL; module = module->next_module_link) {
        RSOLink(newRso, module);
        RSOLink(module, newRso);
    }
    EnqueueModule_(newRso);
    if (fixLevel >= 2) {
        memset(bss, 0, newRso->bss_size);
        newRso->external_relocation_table_size = 0;
        newRso->impHeader.tableSize = 0;
    }
    return TRUE;
}

/* Locates and links a module with no fix level. */
/* untyped: byte range (the module's bss buffer) */
BOOL RSOLinkList(RSOModule* newRso, void* bss)
{
    return RSOLinkListFixed(newRso, bss, 0);
}

/* Removes a queued module, unlinks it both ways from every remaining module and un-locates it. */
BOOL RSOUnLinkList(RSOModule* oldRso)
{
    RSOModule* next;
    RSOModule* prev;
    RSOModule* module;

    if (oldRso->next_module_link == NULL && oldRso->prev_module_link == NULL) {
        return FALSE;
    }
    next = oldRso->next_module_link;
    prev = oldRso->prev_module_link;
    if (next == NULL) {
        RSOModuleList.tail = prev;
    } else {
        next->prev_module_link = prev;
    }
    if (prev == NULL) {
        RSOModuleList.head = next;
    } else {
        prev->next_module_link = next;
    }
    for (module = RSOModuleList.head; module != NULL; module = module->next_module_link) {
        RSOUnLink(module, oldRso);
        RSOUnLink(oldRso, module);
    }
    RSOUnLocateObject(oldRso);
    return TRUE;
}
