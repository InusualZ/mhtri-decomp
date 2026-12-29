/*
 * Network/NetworkWiiMediator.cpp - `NetworkWiiMediator`: the head (`mediatorEventCallback`, the constructors and
 *   destructors, `getReflectService`, `update`, the SC/SO queries), the class band (the account/opening/reflect query
 *   surface and the reflect sub-machine) and the opening part (the game-info copy pair, the terms entry points, the
 *   transfer-slot family and the opening/EC steps).  C++; every unmangled helper is `extern "C"`.
 * RANGE. .text 0x80413450-0x80417BC0 (165 functions); .rodata 0x80570E70-0x80570E98 (read by 0x80416A30), .data
 *   0x806024B8-0x80602988, .sdata2 0x8079C870-0x8079C878 (the constructor's 0.0f, `initMediatorTerms`'s 1.0f), extab,
 *   extabindex.  The `.data` (three jump tables, the opening strings, the two mediator tables) is one D/S/V run with no
 *   seam until V->D at 0x80602988.  The left cut is 0x80413450, not 0x80413384: `NetworkRandom`'s table 0x806024A0
 *   precedes the first jump table 0x806024B8, so `NetworkRandom` is `Network/NetworkPool.cpp`'s.
 * FLAGS. `-O3 -inline noauto` (configure.py; measured in docs/network.md: the `-O4,p` epilogue-swap /
 *   hoisted-`li` signature of playbook 27).  `#pragma peephole off` from the constructor on (retail stages the table
 *   address in r0, keeps `extsh`/`extsb`+`cmpwi`, and sets a `memcpy`'s address up before its constants:
 *   `setMediatorParams`, `setMediatorBuffer*`, `getReflectPage`, `parseReflectLines`), back on around
 *   `setMediatorTransferMode` and `setPatTermsFlag` (the raw `stb` of a u32); the opening part adds
 *   `#pragma auto_inline off` (retail calls `clearTransferQueue`) and `#pragma pool_data off` (each log string its own
 *   `lis`/`addi`).
 * NAMES. The `NetworkWiiMediator::*` spellings are the runtime dump's, `ECStart`/`openingStart`/`openingStop` the
 *   strings'. GUESSes: `NetworkMediator` (the `sNetworkLibrary`/`sNetworkLibraryWii` pairing), `update`,
 *   `deleteNetworkPool`, `enableMediatorLinkError`/`disableMediatorLinkError` (the `flag_21` setters); the helpers
 *   after the field they touch (`getReflectField30`, `getReflectName3C`, `getReflectPageRange`;
 *   `getReflectField30/34/38` and `getAccountQuery1..5` are positional; the `pat_*`/`line_table_*`/`buffer_*` fields
 *   from the functions that use them), the singleton forwarders after the PatInterface helper they call
 *   (`updatePatField854`, `queryOpeningFlag208`), the packet helpers after what they do (`parseReflectPacket`,
 *   `buildReflectPacket`, `validateReflectName`, `getReflectModeFromLanguage`, `isShiftJisLeadByte`); the opening
 *   members (the ones other units call keep a C name: `setGameInfo2d1c`, `initMediatorTerms`, `setMediatorTransfer*`)
 *   and the callees named in their owners' headers (`reportPatError`, `notifyPatEvent`, `openPatInterface`,
 *   `NetworkPool::start`), `NetworkPool::isECStarted`; the terms wrappers 0x80416800..0x80416C18 (`cancelTermsUpdate`,
 *   `getTermsProgressLevel`, `getMediatorTermsProgress*`, `set/getMediatorTermsFlag`, `isPatTermsReady`,
 *   `set/getPatTermsFlag`) and the `menu/menu_plsearch.cpp` callees (`initPatTerms`, `requestPatTermsCheck`,
 *   `requestPatTermsUpdate`, `cancelPatTermsUpdate`, `getPatTermsProgress`).  Also GUESSed:
 *   `setMediatorParams`/`getMediatorParams` (the five words they copy), `filterReflectText`/`filterReflectTextSingle`
 *   (the word masking with '*'), the pool forwarders after the `NetworkPool` method each calls (`initNetworkPool`,
 *   `purchaseNetworkPoolItem`, ...) and the voice helpers after their callees (`writeVoice`, `encodeVoice`,
 *   `getEncodedVoiceSize`, `suppressVoiceEcho`).  The six PatInterface sub-state tests keep
 *   their semantic names (`isSubState_8254_3`, `isSubState_894F_2..6`).
 * SHAPES. `parseReflectPacket` holds the first input byte in an `s32` (`in` is `const char*`, so every value fits).
 * RESIDUALS. Every row has a body.  `flipcheck`: 22 functions retail's `.comment`
 *   marks force-active are not marked in ours (row 36: unreferenced, the linker would deadstrip them) -
 *   `disableMediatorLinkError`, `getMediatorField24`, `updateServerTime`, `queryOpeningFlag250`, `queryOpeningFlag290`,
 *   `getAccountQuery1..5`, `isShiftJisLeadByte`, `ECStart` and others; `.rodata` 0x22 against 0x28.  Partial rows:
 *  - `filterReflectText`: same 2520-byte extent; the remaining differences are register allocation and
 *    a few commuted additions. Signed continuation counts and explicit character/mask pointers restore retail's
 *    `add` of the scan offset and count at both forward-boundary tests, removing the unwanted induction registers.
 *    The branch-local counters and register-order probe also restore `self`/`text` to r15/r16. Retail keeps `found`
 *    in r25 and uses different colours for the outer chunk and position; the pass-2 regsim search still falls short.
 *  - `parseReflectPacket`: retail stores the copied bytes (`out[0] = in[0]`, `out[0] = c`) without the `extsb` ours
 *    keeps under `peephole off`, and re-reads `in[1]` after the `out[0]` store (`peephole on`, `u8*`/`const u8*`
 *    parameters and a `char` `c` tried: each trades one `extsb` for another or a `clrlwi`);
 *  - `updateServerTime`: the 64-bit tail `return 0` emits `li r3,0` where retail emits `li r4,0` + `mr r3,r4`;
 *  - `popTransferRecord`: retail computes `&length` before the queue address for the first `memcpy`;
 *  - `setGameInfo2d1c` (99.85): the title's scaled count `count * 2` takes r29 where retail reuses `text`'s r28
 *    (regsim's EXACT plan numbers that temporary above `text`, which no source local reaches).  Only a terminator
 *    stored at the byte offset `length` reached 100, and raw byte offsets are not accepted (playbook 486).  These
 *    measured equal or lower: `[length / sizeof(u16)]`, `*(title_buf + count)`, a `u16* dst` local, `length` declared
 *    first or a `size` local for the byte count, `count` at function scope or as `length`, every order of the three
 *    declarations, and `static inline` length or copy helpers.
 *  - `.data`: MWCC names the jump tables anonymously while the map calls them `jumptable_806024B8` (177 entries),
 *    `jumptable_8060277C` (10), `jumptable_806027A4` (32), so objdiff reports their relocations unpaired.
 * SHAPES. `postMediatorRecord` ORs both filter results into a `bool found = false` with `|=`: the first `|=` is retail's
 *   `ori r3,r3,0` before the test.
 * SHAPES. `NetworkMediator` (table 0x80602978: destructor 0x804136D0, a pure `update`) and `NetworkWiiMediator :
 *   NetworkMediator` (table 0x80602968: destructor 0x80413724, `update` 0x804138EC) are emitted here (rule 10), with
 *   `PatTerms` (`menu/PatTerms.h`) as the member at +0x6DD8.
 *  - `initializeNetworkMediator` and `reflectInit` allocate with real `new PatInterface();` / `new
 *    NetworkReflectService();` / `new GameSpyInterfaceThread();` (playbook 62): each class has a declared constructor
 *    and a padding member making `sizeof` the allocation size (0xD640 / 0x816C / 0x44A0);
 *  - a byte classifier keeps retail's two compares per range with the upper bound constant-first (`159 >= value`,
 *    playbook 117) and a `result` local, or with each range as `(u8)(value - lo) > n` in one positive test whose
 *    `return 1` comes first (`isShiftJisLeadByte`, `isNameSymbolChar`); a 0xC3-escaped Latin-1 `0xBF` (y-diaeresis)
 *    becomes the two-byte `C5 B8`;
 *  - the slot range test is `slot < 0 || 4 <= slot` with an early return; the transfer queue is one flat array indexed
 *    by `slot << 12`; `applyEvent` takes the code as `s32` (the `addis` before the unsigned case compares);
 *  - each terms leaf accessor sits right after its first caller, the layout MWCC gives an uninlined inline function;
 *  - `getNASToken` returns the token inside `DWCSvlResult` (`DWCi/dwc_nasfunc.h`);
 *  - `NetworkPool::isECStarted` (0x8041793C) is defined here: retail emits the pool's accessor in this range.
 * RESIDUALS. updateServerTime: regsim EXACT; retail returns the empty path as `li r4,0; mr r3,r4` (a zero u64 kept in
 *            a register), ours `li r3,0`; a `result` local (80.69), an else assignment, a ternary, inline helpers, typed
 *            zeros (`0ull`, `(s64)0`, `(u32)0`) and scoped optimizer pragmas (98.46) do not produce it.
 * SHAPES. `pushTransferRecord` addresses the second copy as `&queue[*queued + 2]` (the pointer-sum spellings colour
 *         the size, the count pointer and the queue the other way round).
 * SHAPES. filterReflectText's local declarations follow the pass-2 register allocation probe: the flags & 3
 *   and flags & 8 branches use separate offsets, the second search pass has its own word pointer and index,
 *   and the two tail scans declare the character/mask pointers before
 *   their signed continuation count, and the final memmove forms the destination and source from their index sums.
 *   These changes raise objdiff from 97.11905% to 99.49206% at 2520 B, with all other function scores,
 *   sizes and all 18 call relocations unchanged.
 */

#include "types.h"
#include "Network/NetworkWiiMediator.h"
#include "Network/PatInterface.h"            /* the singleton's Pat accessors */
#include "Network/NetworkReflectService.h"   /* the reflect service's entry points */
#include "Network/NetworkPool.h"          /* getNetworkPool */
#include "Network/gamespy_interface_types.h"  /* the worker thread `initializeNetworkMediator` spawns */
#include "Runtime.PPCEABI.H/memcpy.h"
#include "Runtime.PPCEABI.H/memset.h"
#include "unsplit/Runtime.PPCEABI.H.h"
#include "Network/NetworkSessionBase.h"    /* getNetworkBinaryState */
#include "enemy/em020_ai.h"                /* getInstance_ */
#include "unsplit/Network.h"               /* getNetworkLogger */
#include "Network/network_pat_control.h"     /* struct PatTerms; getPatTerms (through NetworkSessionManagerPat.h) */
#include "menu/menu_plsearch.h"            /* initPatTerms and the terms object's requests */
#include "MSL_C/alloc.h"                   /* memmove, snprintf */
#include "MSL/strlen.h"
#include "SC/sc.h"                         /* the parental-control, country and language queries */
#include "SO/soi.h"                        /* SOGetInterfaceOpt - the link check */
#include "DSPADPCM/dspadpcm.h"                       /* the DSP-ADPCM helpers of the voice path */

/* The console's bus clock in Hz (low memory 0x800000F8), spelled exactly as `unsplit/OS.h` defines `OS_BUS_CLOCK`:
   that header clashes with this unit's includes (its thread prototypes), so the one-line spelling is kept locally. */
#define OS_BUS_CLOCK (*(u32*)0x800000F8)


/* The reflect sub-service the mediator starts, stops and agrees through is `NetworkReflectService`
 * (`Network/NetworkReflectService.h`): this band dispatches into its `+0x08` slot and allocates it with
 * `new` - its out-of-line constructor keeps the allocation alive across the call (the `mr r31,r3` of
 * `reflectInit`). */

/* The network singleton the two buffer loaders forward to is `PatInterface` (`Network/PatInterface.h`):
 * this band allocates it and calls its five buffer setters by their mangled member names. */

/* The GameSpy worker thread `initializeNetworkMediator` spawns is `GameSpyInterfaceThread`
 * (`Network/gamespy_interface_types.h`, the class alone - the GameSpy band's full header is not needed). */

/* `operator new` is what the band's allocation lowers to (`__nw__FUl`). */
void* operator new(unsigned long size);   /* untyped: allocation returns a raw byte range */

extern "C" {
void initializeNetworkMediator(NetworkWiiMediator* self, u32 value);

u32   getMediatorField24(NetworkWiiMediator* self);
u8    getNetworkPoolProgress(NetworkPool* self);
u8    getPatOpeningState(PatInterface* self);
void  setNetworkPoolTimestamp(NetworkPool* self, u64 value);
u64   getNetworkPoolTimestamp(NetworkPool* self);
s32   getAccountQuery1(NetworkWiiMediator* self);
s32   getAccountQuery2(NetworkWiiMediator* self);
s32   getAccountQuery3(NetworkWiiMediator* self);
s32   getAccountQuery4(NetworkWiiMediator* self);
s32   getAccountQuery5(NetworkWiiMediator* self);

s32  getReflectModeFromLanguage();
u64  updateServerTime(NetworkWiiMediator* self);
u64  setServerTimeResult(NetworkWiiMediator* self);
s32  queryOpeningFlag208(NetworkWiiMediator* self);
s32  queryOpeningFlag250(NetworkWiiMediator* self);
s32  queryOpeningFlag290(NetworkWiiMediator* self);
char* getReflectPageText(char* self, char* out, u32 size);
void getMediaVersionString(NetworkWiiMediator* self, char* out, u32 size);
void getStr1String(NetworkWiiMediator* self, char* out, u32 size);
void updatePatField854(NetworkWiiMediator* self, u32 value);
void updatePatField860(NetworkWiiMediator* self, u32 value);
s32  isNameSymbolChar(NetworkWiiMediator* self, char value);
s32  isShiftJisLeadByte(NetworkWiiMediator* self, u8 value);
void parseReflectLines(NetworkWiiMediator* self, s32 source);
s32  parseReflectPacket(NetworkWiiMediator* self, char* out, const char* in, u32 unused4,
                        u32 length, s32 allowSymbolMap);
s32  validateReflectName(NetworkWiiMediator* self, const char* name);
s32  buildReflectPacket(NetworkWiiMediator* self, const char* text, s32* skipCount, s32* flags);

/* The singleton's Pat surface is declared in `Network/PatInterface.h`, the reflect service's in
 * `Network/NetworkReflectService.h` and the layer queries in `Network/PatInterface.h`. */

} /* extern "C" */

/* The network singleton as the `PatInterface` it is: its owner's header (`enemy/em020_ai.h`) spells it
 * `NetworkInstance`, so the two views meet here instead of in two declarations. */
static inline PatInterface* getPatInstance(void)
{
    return (PatInterface*)getInstance_();
}

extern "C" {

/* Forwards a Pat interface event to the mediator the callback was installed with. */
void mediatorEventCallback(u32 code, s32 a, s32 b, s32 c, const union GameSpyEventMsg* msg,
                           NetworkWiiMediator* mediator)
{
    mediator->applyEvent(code, a, b, c, msg);
}

}

/* The unit keeps retail's unfused forms (the table address staged in r0, the destructors' extsh+cmpwi, a memcpy's
   address set up before its constants) from here on. */
#pragma peephole off

/* Builds the mediator: the terms object, every buffer and table cleared, the default term/maintenance texts and
   the four transfer slots closed and emptied. */
NetworkWiiMediator::NetworkWiiMediator()
{
    s32 slot;

    memset(param_04, 0, 4);
    memset(param_08, 0, 4);
    memset(param_0C, 0, 4);
    memset(param_10, 0, 4);
    memset(param_14, 0, 4);
    flag_1C = 0;
    flag_1D = 0;
    flag_1E = 0;
    flag_1F = 0;
    field_28 = 0;
    field_2C = 0;
    field_30 = 0;
    field_34 = 22;
    field_38 = 5;
    memset(reflect_name_3C, 0, 32);
    memset(reflect_name_5C, 0, 32);
    memset(buffer_A, 0, 262);
    memset(buffer_B, 0, 262);
    memset(name_buffer_68B, 0, 256);
    memset(field_288, 0, 1026);
    flag_68A = 0;
    flag_78B = 0;
    flag_78C = 0;
    library_started = 0;
    flag_21 = 0;
    field_24 = 0;
    memset(reflect_page, 0, 1024);
    memset(&terms_default, 0, 1);
    memset(&maintenance_default, 0, 1);
    memset(single_line_buffer, 0, 1);
    memset(line_table_a, 0, 4096);
    memset(line_table_b, 0, 4096);
    memset(line_table_c, 0, 4);
    pat_terms_ptr = (u32)&terms_default;
    pat_maintenance_ptr = (u32)&maintenance_default;
    pat_terms_size = 1;
    pat_maintenance_size = 1;
    memset(game_info, 0, 36);
    memset(game_info_name, 0, 17);
    memset(game_info_secret, 0, 17);
    memset(game_info_title, 0, 52);
    closeTransferSlots();
    for (slot = 0; slot < 4; slot++) {
        clearTransferQueue(slot);
    }
    transfer_mode = 0;
    transfer_flag_6DD1 = 1;
    transfer_flag_6DD2 = 1;
    transfer_level = 0.0f;
}

/* The interface owns nothing. */
NetworkMediator::~NetworkMediator()
{
}

/* Builds the interface (its table alone). */
NetworkMediator::NetworkMediator()
{
}

/* Tears the network down in order: the Pat interface, the reflect service, the GameSpy worker thread (waiting
   while it still runs), the terms check (waiting until it finishes) and the network pool. */
NetworkWiiMediator::~NetworkWiiMediator()
{
    if (getInstance_() != NULL) {
        getInstance_()->clear();
        delete getInstance_();
    }
    if (getReflectService() != NULL) {
        finalizeReflectService(getReflectService());
        delete getReflectService();
    }
    if (GameSpyInterfaceThread::getInstance() != NULL) {
        while (GameSpyInterfaceThread::getInstance()->requestClose()) {
            OSSleepTicks(17 * (s64)(OS_BUS_CLOCK / 4 / 1000));
        }
        delete GameSpyInterfaceThread::getInstance();
    }
    if (getPatTerms() != NULL) {
        requestPatTermsCheck(getPatTerms());
        while (updatePatTerms(getPatTerms()) == 0) {
            OSSleepTicks(17 * (s64)(OS_BUS_CLOCK / 4 / 1000));
        }
    }
    deleteNetworkPool();
}


extern "C" {

/* The reflect service singleton (null until `reflectInit` builds it). */
NetworkReflectService* getReflectService(void)
{
    return sNetworkReflectService;
}

}

/* The per-frame step: the network pool and the terms object first, then the opening stop or start the flags
   request, or else the reflect service. */
void NetworkWiiMediator::update()
{
    if (getNetworkPool() != NULL) {
        getNetworkPool()->update();
    }
    if (getPatTerms() != NULL) {
        updatePatTerms(getPatTerms());
    }
    if (flag_1D != 0) {
        openingStop();
    } else if (flag_1C != 0) {
        openingStart();
    } else if (getReflectService() != NULL) {
        updateReflectService(getReflectService());
    }
}

extern "C" {


/* 0x80413980 (0xB4): copies each given word into the five parameter words. */
void setMediatorParams(NetworkWiiMediator* self, const u32* a, const u32* b, const u32* c, const u32* d,
                       const u32* e)
{
    if (a != NULL) {
        memcpy(self->param_04, a, 4);
    }
    if (b != NULL) {
        memcpy(self->param_08, b, 4);
    }
    if (c != NULL) {
        memcpy(self->param_0C, c, 4);
    }
    if (d != NULL) {
        memcpy(self->param_10, d, 4);
    }
    if (e != NULL) {
        memcpy(self->param_14, e, 4);
    }
}

/* 0x80413A34 (0xB8): copies the five parameter words out to each given pointer. */
void getMediatorParams(NetworkWiiMediator* self, u32* a, u32* b, u32* c, u32* d, u32* e)
{
    if (a != NULL) {
        memcpy(a, self->param_04, 4);
    }
    if (b != NULL) {
        memcpy(b, self->param_08, 4);
    }
    if (c != NULL) {
        memcpy(c, self->param_0C, 4);
    }
    if (d != NULL) {
        memcpy(d, self->param_10, 4);
    }
    if (e != NULL) {
        memcpy(e, self->param_14, 4);
    }
}


/* 0x80413AEC (0x2C): whether the parental controls restrict messaging. */
s32 isMessageRestricted(NetworkWiiMediator* self)
{
    return SCCheckPCMessageRestriction() == 1;
}

/* 0x80413B18 (0xC8): whether the network interface's link is up; fills `error` when it is not. */
s32 checkMediatorLink(NetworkWiiMediator* self, struct NetworkErrorInfo* error)
{
    s32 linkUp;
    s32 length;
    s32 result;

    linkUp = 0;
    length = 4;
    if (self->flag_21 != 0) {
        if (error != NULL) {
            error->code_00 = 0x80000008;
            error->param1_04 = 93;
            error->param2_08 = 0;
        }
    } else {
        result = SOGetInterfaceOpt(NULL, 0xFFFE, 0x1005, &linkUp, &length);
        if (result < 0 || linkUp == 0) {
            if (error != NULL) {
                error->code_00 = 0x80000008;
                error->param1_04 = 0;
                error->param2_08 = result;
            }
        }
    }
    return linkUp == 1;
}

/* Makes the link check (0x80413B18) report the link as down (error 0x80000008, code 93) without asking SO. */
void enableMediatorLinkError(NetworkWiiMediator* self)
{
    self->flag_21 = 1;
}

/* Lets the link check ask SO again. */
void disableMediatorLinkError(NetworkWiiMediator* self)
{
    self->flag_21 = 0;
}

/* 0x80413BF8 (0x48): the console's country code, 0 when none is set. */
s32 getCountryCode(void)
{
    u8 country;

    if (SCGetCountryCode(&country) != 0 && country != 0 && country != 0xFF) {
        return country;
    }
    return 0;
}

/* 0x80413C40 (0x24): the console's language. */
s32 getLanguage(void)
{
    return SCGetLanguage();
}

}

/* retired Network/NetworkWiiMediator.c, carried across verbatim (100 %) */
void getReflectPageBuffer(char *self, char **subobject, unsigned int *limit)
{
    *subobject = self + 0x78D;
    *limit = 0x400;
}

void NetworkWiiMediator::reflectInit(NetworkWiiMediatorReflectFn callback, void* arg)
{
    if (getReflectService() == NULL) {
        new NetworkReflectService();
    }
    initReflectService(getReflectService(), callback, arg);
}
void NetworkWiiMediator::reflectStart()
{
    if (getReflectService() != NULL) {
        reflectServiceStart(getReflectService());
    }
}
void NetworkWiiMediator::reflectStop()
{
    if (getReflectService() != NULL) {
        reflectServiceStop(getReflectService());
    }
}
void NetworkWiiMediator::reflectFinal()
{
    if (getReflectService() == NULL) {
        return;
    }
    finalizeReflectService(getReflectService());
    delete getReflectService();
}
s32  NetworkWiiMediator::getOpeningProgress()
{
    NetworkWiiMediator* self = (NetworkWiiMediator*)this;
    if (self->flag_1C != 0) {
        self->flag_1E = self->flag_1C;
    }
    if (getPatInstance() != NULL) {
        u8 state = getPatOpeningState(getPatInstance());
        if (state != 0 && state != 90) {
            self->flag_1F = state;
        }
    }
    if (self->flag_1E == 6) {
        if (queryOpeningFlag208(self) == 0) {
            return 100;
        }
        u8 progress = 0;
        if (getNetworkPool() != NULL) {
            progress = getNetworkPoolProgress(getNetworkPool());
        }
        return progress + 90;
    }
    return self->flag_1F + self->flag_1E * 10;
}
s32  NetworkWiiMediator::getOpeningTermsVersion()
{
    if (getPatInstance() != NULL) {
        return getTermsVersion(getPatInstance());
    }
    return 0;
}
s32  NetworkWiiMediator::isOpeningMaintenanceTerms()
{
    if (getPatInstance() != NULL) {
        return ::isOpeningMaintenanceTerms(getPatInstance());
    }
    return 0;
}
s32  NetworkWiiMediator::isOpeningMaintenanceServer()
{
    if (getPatInstance() != NULL) {
        return ::isOpeningMaintenanceServer(getPatInstance());
    }
    return 0;
}
s32  NetworkWiiMediator::isOpeningAnnounce()
{
    if (getPatInstance() != NULL) {
        return ::isOpeningAnnounce(getPatInstance());
    }
    return 0;
}
char* NetworkWiiMediator::getAccountBan(char* out, u32 size)
{
    NetworkWiiMediator* self = (NetworkWiiMediator*)this;
    if (size != 0) {
        u32 length = (size < 1024) ? size - 1 : 1023;
        memcpy(out, self->reflect_page, length);
        out[length] = 0;
    }
    return (char*)self->reflect_page;
}
char* NetworkWiiMediator::getAccountWarning(char* out, u32 size)
{
    NetworkWiiMediator* self = (NetworkWiiMediator*)this;
    if (size != 0) {
        u32 length = (size < 1024) ? size - 1 : 1023;
        memcpy(out, self->reflect_page, length);
        out[length] = 0;
    }
    return (char*)self->reflect_page;
}
char* NetworkWiiMediator::getAccountWaitQueue(char* out, u32 size)
{
    NetworkWiiMediator* self = (NetworkWiiMediator*)this;
    if (size != 0) {
        u32 length = (size < 1024) ? size - 1 : 1023;
        memcpy(out, self->reflect_page, length);
        out[length] = 0;
    }
    return (char*)self->reflect_page;
}
void NetworkWiiMediator::getReflectPage(u8 page)
{
    if (getReflectService() != NULL) {
        setReflectServicePage(getReflectService(), (u32)page);
    }
}
void NetworkWiiMediator::agreeReflect()
{
    if (getReflectService() != NULL) {
        reflectServiceAgree(getReflectService());
    }
}

/* the unmangled helpers */
/* Returns the reflect event id's packet kind: the ids the sub-machine knows, each mapped to the
 * kind the reflect reply carries, and 48 for everything else. */
s32 dispatchReflectEvent()
{
    switch (getCountryCode()) {
    case 65:
        return 1;
    case 66:
        return 2;
    case 176:
        return 3;
    case 67:
        return 4;
    case 70:
        return 5;
    case 18:
        return 6;
    case 71:
        return 7;
    case 73:
        return 8;
    case 74:
        return 9;
    case 76:
        return 10;
    case 77:
        return 11;
    case 78:
        return 12;
    case 110:
        return 13;
    case 79:
        return 14;
    case 144:
        return 15;
    case 80:
        return 16;
    case 81:
        return 17;
    case 169:
        return 18;
    case 82:
        return 19;
    case 83:
        return 21;
    case 1:
        return 22;
    case 136:
        return 23;
    case 173:
        return 24;
    case 88:
        return 26;
    case 94:
        return 27;
    case 95:
        return 28;
    case 96:
        return 29;
    case 171:
        return 30;
    case 97:
        return 31;
    case 98:
        return 32;
    case 172:
        return 33;
    case 99:
        return 34;
    case 100:
        return 35;
    case 174:
        return 36;
    case 153:
        return 37;
    case 103:
        return 39;
    case 104:
        return 40;
    case 105:
        return 41;
    case 107:
        return 42;
    case 108:
        return 43;
    case 128:
        return 44;
    case 109:
        return 45;
    case 168:
        return 46;
    case 49:
        return 47;
    case 152:
        return 49;
    case 154:
        return 50;
    default:
        return 48;
    }
}
/* Maps the console language to the reflect mode byte the service is set to. */
s32 getReflectModeFromLanguage()
{
    switch (getLanguage()) {
    case 0:
        return 5;
    case 1:
        return 1;
    case 2:
        return 3;
    case 3:
        return 2;
    case 4:
        return 10;
    case 5:
        return 4;
    case 6:
        return 9;
    case 7:
        return 11;
    case 8:
        return 6;
    case 9:
        break;
    default:
        return 12;
    }
}


/* Copies the 262-byte block A in (nothing for a null source). */
void setMediatorBufferA(NetworkWiiMediator* self, const u8* src)
{
    if (src == NULL) {
        return;
    }
    memcpy(self->buffer_A, src, 262);
}
void getMediatorBufferA(NetworkWiiMediator* self, u8* dst)
{
    if (dst == NULL) {
        return;
    }
    memcpy(dst, self->buffer_A, 262);
}
void setMediatorBufferB(NetworkWiiMediator* self, const u8* src)
{
    if (src == NULL) {
        return;
    }
    memcpy(self->buffer_B, src, 262);
}
void getMediatorBufferB(NetworkWiiMediator* self, u8* dst)
{
    if (dst == NULL) {
        return;
    }
    memcpy(dst, self->buffer_B, 262);
}


void getMediatorNameBuffer(NetworkWiiMediator* self, u32* out1, u8* out2)
{
    *out1 = (u32)&self->name_buffer_68B;
    *out2 = self->flag_78B;
}
void setMediatorFlag78B(NetworkWiiMediator* self, u8 value)
{
    self->flag_78B = value;
}
void getMediatorField288(NetworkWiiMediator* self, u32* out)
{
    *out = (u32)&self->field_288;
}
void setMediatorFlag78C(NetworkWiiMediator* self, u8 value)
{
    self->flag_78C = value;
}
void getMediatorFlag78C(NetworkWiiMediator* self, u8* out)
{
    *out = self->flag_78C;
}
void resetMediatorState(NetworkWiiMediator* self)
{
    initializeNetworkMediator(self, 0);
}
/* Builds the Pat interface the opening reads through, spawns the GameSpy worker thread if it is not
 * running, then points the two Pat buffer slots at this mediator's term/maintenance blocks. */
void initializeNetworkMediator(NetworkWiiMediator* self, u32 value)
{
    if (getPatInstance() == NULL) {
        new PatInterface();
    }
    if (GameSpyInterfaceThread::getInstance() == NULL) {
        new GameSpyInterfaceThread();
    }
    setTermVersion(getPatInstance(), 0);
    setPatBuffer(getPatInstance(), 1, (char*)self->single_line_buffer, 1);
    setPatRange(getPatInstance(), 1, self->pat_terms_ptr, self->pat_terms_size);
    setPatRange(getPatInstance(), 2, self->pat_maintenance_ptr, self->pat_maintenance_size);
    self->field_24 = value;
}
void resetMediatorFlags(NetworkWiiMediator* self)
{
    self->flag_1C = 1;
    self->flag_1E = 0;
    self->flag_1F = 0;
    self->flag_68A = 0;
    self->flag_21 = 0;
}
void resetMediatorFlag1D(NetworkWiiMediator* self)
{
    self->flag_1D = 1;
    self->flag_1C = 0;
}
void loadPatInterfaceBuffers()
{
    if (getPatInstance() == NULL) {
        return;
    }
    setTermVersion(getPatInstance(), 0);
    getPatInstance()->setTermsBuffer(NULL, 0);
    getPatInstance()->setMaintenanceBuffer(NULL, 0);
    getPatInstance()->setAnnounceBuffer(NULL, 0);
    getPatInstance()->setNoChargeBuffer(NULL, 0);
    getPatInstance()->setPatchMessageBuffer(NULL, 0);
    setPatBuffer(getPatInstance(), 1, NULL, 0);
    setPatRange(getPatInstance(), 1, 0, 0);
    setPatRange(getPatInstance(), 2, 0, 0);
    getPatInstance()->clear();
    if (getPatInstance()->isReady() != 0) {
        return;
    }
    PatInterface* instance = getPatInstance();
    delete instance;
}
u32 getMediatorField24(NetworkWiiMediator* self) { return self->field_24; }
u8 getNetworkPoolProgress(NetworkPool* self) { return self->progress; }
u8 getPatOpeningState(PatInterface* self) { return self->opening_state; }
void updatePatInterface180(NetworkWiiMediator* self, u32 a, u32 b, u32 c)
{
    (void)self;
    if (getPatInstance() != NULL) {
        updatePatInterface(getPatInstance(), a, b, c);
    }
}
void updateTermVersion(NetworkWiiMediator* self, u32 value)
{
    (void)self;
    if (getPatInstance() != NULL) {
        setTermVersion(getPatInstance(), value);
    }
}
void updateOpeningState(NetworkWiiMediator* self, u32 slot, u32 address, u32 size)
{
    if (slot == 2) {
        if (getPatInstance() != NULL) {
            setPatRange(getPatInstance(), 2, address, size);
        }
        self->pat_maintenance_ptr = address;
        self->pat_maintenance_size = size;
        return;
    }
    if (getPatInstance() != NULL) {
        setPatRange(getPatInstance(), 1, address, size);
    }
    self->pat_terms_ptr = address;
    self->pat_terms_size = size;
}
u64 updateServerTime(NetworkWiiMediator* self)
{
    if (getPatInstance() != NULL) {
        u32 seconds = getServerTime(getPatInstance());
        u64 stamp = setServerTimeResult(self) + seconds;
        stamp = stamp * 1000000;
        return stamp + 0xDCDCC1A9170000ull;
    }
    return 0;
}
/* The timestamp the account is stamped with: the mediator's own, or the Pat singleton's when the
 * mediator has none yet.  The fallback lands in the *high* half of the 64-bit value, the way the
 * retail code builds it (`li r3,0` + `mr r4,<result>`). */
u64 setServerTimeResult(NetworkWiiMediator* self)
{
    (void)self;
    if (getPatInstance() != NULL) {
        u64 stamp = 0;
        if (getNetworkPool() != NULL) {
            stamp = getNetworkPoolTimestamp(getNetworkPool());
        }
        if (stamp != 0) {
            return stamp;
        }
        return (u64)getPatServerTime(getPatInstance());
    }
    return 0;
}
u64 getNetworkPoolTimestamp(NetworkPool* self)
{
    return self->timestamp;
}
void setMediatorState68A(NetworkWiiMediator* self, u8 value)
{
    if ((u32)value == 0 && getNetworkPool() != NULL) {
        setNetworkPoolTimestamp(getNetworkPool(), 0);
    }
    self->flag_68A = value;
}
void setNetworkPoolTimestamp(NetworkPool* self, u64 value)
{
    self->timestamp = value;
}
void getMediatorState68A(NetworkWiiMediator* self, u8* out)
{
    *out = self->flag_68A;
}
s32 queryOpeningFlag208(NetworkWiiMediator* self)
{
    (void)self;
    if (getPatInstance() != NULL) {
        return isSubState_8254_3(getPatInstance());
    }
    return 0;
}
s32 queryOpeningFlag250(NetworkWiiMediator* self)
{
    (void)self;
    if (getPatInstance() != NULL) {
        return isSubState_894F_4or6(getPatInstance());
    }
    return 0;
}
s32 queryOpeningFlag278(NetworkWiiMediator* self)
{
    (void)self;
    if (getPatInstance() != NULL) {
        return isSubState_894F_6(getPatInstance());
    }
    return 0;
}
s32 queryOpeningFlag290(NetworkWiiMediator* self)
{
    (void)self;
    if (getPatInstance() != NULL) {
        return isSubState_894F_5(getPatInstance());
    }
    return 0;
}
s32 queryOpeningFlag2A8(NetworkWiiMediator* self)
{
    (void)self;
    if (getPatInstance() != NULL) {
        return isSubState_894F_2(getPatInstance());
    }
    return 0;
}
s32 queryOpeningFlag2C0(NetworkWiiMediator* self)
{
    (void)self;
    if (getPatInstance() != NULL) {
        return isSubState_894F_3(getPatInstance());
    }
    return 0;
}
s32 getAccountQuery1(NetworkWiiMediator* self) { (void)self; return 0; }
s32 getAccountQuery2(NetworkWiiMediator* self) { (void)self; return 0; }
s32 getAccountQuery3(NetworkWiiMediator* self) { (void)self; return 0; }
s32 getAccountQuery4(NetworkWiiMediator* self) { (void)self; return 0; }
s32 getAccountQuery5(NetworkWiiMediator* self) { (void)self; return 0; }
char* getReflectPageText(char* self, char* out, u32 size)
{
    if (size != 0) {
        u32 length = (size < 1024) ? size - 1 : 1023;
        memcpy(out, self + 0x78D, length);
        out[length] = 0;
    }
    return self + 0x78D;
}
char* getAccountName(NetworkWiiMediator* self, char* out, u32 size)
{
    (void)self;
    if (getPatInstance() != NULL) {
        char* name = getPatAccountName(getPatInstance());
        if (name != 0) {
            if (size != 0) {
                u32 length = (strlen(name) < size - 1) ? strlen(name) : size - 1;
                memcpy(out, name, length);
                out[length] = 0;
            }
            return name;
        }
    }
    return 0;
}
s32 getWarningUInt(NetworkWiiMediator* self)
{
    (void)self;
    if (getPatInstance() != NULL) {
        return getWarningUInt2(getPatInstance());
    }
    return 0;
}
void getReflectPageRange(NetworkWiiMediator* self, u32* out1, u32* out2)
{
    *out1 = self->field_28;
    *out2 = self->field_2C;
}
void getReflectField30(NetworkWiiMediator* self, u32* out) { *out = self->field_30; }
void getReflectField34(NetworkWiiMediator* self, u32* out) { *out = self->field_34; }
void getReflectField38(NetworkWiiMediator* self, u32* out) { *out = self->field_38; }
void getReflectName3C(NetworkWiiMediator* self, char* out, u32 size)
{
    if (size != 0) {
        u32 length = (size < 32) ? size - 1 : 31;
        memcpy(out, (char*)&self->reflect_name_3C, length);
        out[length] = 0;
    }
}
void getMediaVersionString(NetworkWiiMediator* self, char* out, u32 size)
{
    (void)self;
    u32 length = 0;
    if (size != 0) {
        if (getPatInstance() != NULL) {
            char* text = getMediaVersion(getPatInstance());
            length = (strlen(text) < size) ? strlen(text) : size - 1;
            memcpy(out, text, length);
        }
        out[length] = 0;
    }
}
void getStr1String(NetworkWiiMediator* self, char* out, u32 size)
{
    (void)self;
    u32 length = 0;
    if (size != 0) {
        if (getPatInstance() != NULL) {
            char* text = getStr1(getPatInstance());
            length = (strlen(text) < size) ? strlen(text) : size - 1;
            memcpy(out, text, length);
        }
        out[length] = 0;
    }
}
void getReflectName5C(NetworkWiiMediator* self, char* out, u32 size)
{
    if (size != 0) {
        u32 length = (size < 32) ? size - 1 : 31;
        memcpy(out, (char*)&self->reflect_name_5C, length);
        out[length] = 0;
    }
}
void setReflectPageRange(NetworkWiiMediator* self, u32 address, u32 size)
{
    if (getPatInstance() != NULL) {
        setPatReflectPageRange(getPatInstance(), address, size);
    }
    self->field_28 = address;
    self->field_2C = size;
}
void setReflectField30(NetworkWiiMediator* self, u32 value)
{
    if (getPatInstance() != NULL) {
        setPatReflectField30(getPatInstance(), value);
    }
    self->field_30 = value;
}
void setReflectField34(NetworkWiiMediator* self, u32 value)
{
    if (getPatInstance() != NULL) {
        setPatReflectField34(getPatInstance(), value);
    }
    self->field_34 = value;
}
void setReflectField38(NetworkWiiMediator* self, u32 value)
{
    if (getPatInstance() != NULL) {
        setPatReflectField38(getPatInstance(), value);
    }
    self->field_38 = value;
}
void setReflectName3C(NetworkWiiMediator* self, char* name)
{
    if (getPatInstance() != NULL) {
        setPatReflectName3C(getPatInstance(), name);
    }
    u32 length = (strlen(name) < 31) ? strlen(name) : 31;
    memcpy((char*)&self->reflect_name_3C, name, length);
    ((char*)&self->reflect_name_3C)[length] = 0;
}
void setReflectName5C(NetworkWiiMediator* self, char* name)
{
    if (getPatInstance() != NULL) {
        setPatReflectName5C(getPatInstance(), name);
    }
    u32 length = (strlen(name) < 31) ? strlen(name) : 31;
    memcpy((char*)&self->reflect_name_5C, name, length);
    ((char*)&self->reflect_name_5C)[length] = 0;
}
void updatePatField854(NetworkWiiMediator* self, u32 value)
{
    (void)self;
    if (getPatInstance() != NULL) {
        setPatField854(getPatInstance(), value);
    }
}
void updatePatField860(NetworkWiiMediator* self, u32 value)
{
    (void)self;
    if (getPatInstance() != NULL) {
        setPatField860(getPatInstance(), (const char*)value);
    }
}
s32 isShiftJisLeadByte(NetworkWiiMediator* self, u8 value)
{
    s32 result = 0;

    (void)self;
    if ((value >= 129 && 159 >= value) || (value >= 224 && 239 >= value)) {
        result = 1;
    }
    return result;
}
s32 isNameSymbolChar(NetworkWiiMediator* self, char value)
{
    (void)self;
    u8 symbol = (u8)value;
    if (symbol != 0 && symbol < 144 &&
        (u8)(value - 0x30) > 9 &&
        (u8)(value - 0x41) > 25 &&
        (u8)(value - 0x61) > 25) {
        return 1;
    }
    return 0;
}
void parseReflectLines(NetworkWiiMediator* self, s32 source)
{
    char** table;
    s32 count;
    u32 length;
    char* text;

    switch (source) {
    default:
        return;
    case 0:
        text = (char*)self->pat_terms_ptr;
        table = self->line_table_a;
        count = 1024;
        length = self->pat_terms_size;
        break;
    case 1:
        text = (char*)self->single_line_buffer;
        table = self->line_table_c;
        count = 1;
        length = 1;
        break;
    case 2:
        text = (char*)self->pat_maintenance_ptr;
        table = self->line_table_b;
        count = 1024;
        length = self->pat_maintenance_size;
        break;
    }

    memset(table, 0, count * 4);
    text[length - 1] = 0;
    while (*text == '\r' || *text == '\n') {
        *text++ = 0;
    }
    if (*text == 0) {
        return;
    }
    for (s32 i = count; i > 0; i--) {
        *table = text++;
        while (*text != '\r' && *text != '\n' && *text != 0) {
            text++;
        }
        while (*text == '\r' || *text == '\n') {
            *text++ = 0;
        }
        if (*text == 0) {
            break;
        }
        table++;
    }
}
/* Decodes one reflect reply packet at `in` into `out` (the 0xC3 lead-byte escapes, the upper-case fold, the symbol
 * map); 1 for a decoded byte, 2 for a two-byte escape. */
s32 parseReflectPacket(NetworkWiiMediator* self, char* out, const char* in, u32 unused4,
                       u32 length, s32 allowSymbolMap)
{
    (void)self;
    (void)unused4;
    if (length > 1 && (u8)in[0] == 0xC3 && (u8)in[1] >= 0xA0 && (u8)in[1] <= 0xBF) {
        if ((u8)in[1] == 0xBF) {
            out[0] = (char)0xC5;
            out[1] = (char)0xB8;
            return 2;
        }
        if ((u8)in[1] != 0xB7) {
            out[0] = in[0];
            out[1] = (char)(in[1] - 32);
            return 2;
        }
    }
    s32 c = in[0];
    if ((u8)(c - 97) <= 25) {
        out[0] = (char)(c - 32);
    } else if (allowSymbolMap != 0) {
        switch ((char)c - 33) {
        case 31:
            out[0] = 'A';
            break;
        case 3:
            out[0] = 'S';
            break;
        case 20:
            out[0] = 'S';
            break;
        case 7:
            out[0] = 'C';
            break;
        case 27:
            out[0] = 'C';
            break;
        case 0:
            out[0] = 'I';
            break;
        case 16:
            out[0] = 'I';
            break;
        case 17:
            out[0] = 'Z';
            break;
        case 15:
            out[0] = 'O';
            break;
        default:
            out[0] = c;
            break;
        }
    } else {
        out[0] = c;
    }
    return 1;
}

s32 validateReflectName(NetworkWiiMediator* self, const char* name)
{
    const char* cursor;
    s32 count;
    count = 0;
    for (cursor = name; *cursor != 0; cursor++) {
        if (isNameSymbolChar(self, *cursor) != 0) {
            break;
        }
        count++;
    }
    return count;
}
/* Scans one reflected name: the characters a `*`-escape covers go to `skipCount` and the matched escape to `flags`
 * (which of the four name forms it is); returns the characters left over. */
s32 buildReflectPacket(NetworkWiiMediator* self, const char* text, s32* skipCount, s32* flags)
{
    (void)self;
    s32 count = 0;
    *skipCount = 0;
    *flags = 0;
    for (s32 i = 0; text[i] != 0; i++) {
        char c = text[i];
        if (c == '*') {
            if (i == 1) {
                if (text[i - 1] == '.') {
                    *flags |= 1;
                    *skipCount = *skipCount + 2;
                    count--;
                    continue;
                }
            } else if (i > 1) {
                if (text[i - 1] == '.' && text[i + 1] == 0) {
                    *flags |= 2;
                    count--;
                    break;
                }
            }
        } else if (c == '^') {
            if (i == 0) {
                *flags |= 4;
                *skipCount = *skipCount + 1;
                continue;
            }
        } else if (c == '$' && text[i + 1] == 0) {
            *flags |= 8;
            break;
        }
        count++;
    }
    switch (*flags) {
    case 9:
    case 1:
        *flags = 8;
        break;
    case 6:
    case 2:
        *flags = 4;
        break;
    case 12:
        *flags = 0;
        break;
    }
    return count;
}

/* ----------------------------------------------------------------------------------------- */
/* The opening part (0x804155D4..0x80417BC0), folded in from `Network/network_opening.cpp`.   */
/* ----------------------------------------------------------------------------------------- */


#pragma auto_inline off
#pragma pool_data off

extern "C" {

/* 0x804155D4 (0x9D8): masks with '*' every word of `text` that filter table `table` lists, a 256-byte window at a
 * time (the words' flags choose which side must end on a symbol), then folds each masked UTF-8 run to one '*' per
 * character; nonzero when a word matched. */
s32 filterReflectText(NetworkWiiMediator* self, char* text, s32 table)
{
    s32 firstSkip;
    s32 firstFlags;
    s32 skip;
    s32 flags;
    char normalized[0x100];
    char masked[0x100];
    u32 limit;
    char** words;
    s32 wordCount;
    u32 minLength;
    s32 symbolMap;
    s32 advance;
    u32 length;
    u32 n;
    s32 found;
    char* src;
    s32 pos;
    u32 chunk;
    s32 index;
    const char* word;
    u32 last;
    u32 maxLength;
    const char* filterWord;
    s32 wordIndex;
    s32 k;
    u32 textLength;
    s32 j;
    s32 removed;
    s32 end;
    s32 count;
    s32 base;
    s32 run;
    s32 extra;
    s32 dst;
    s32 consumed;
    u32 match;
    s32 rightOffset;

    found = 0;
    switch (table) {
    default:
        return 0;
    case 0:
        words = self->line_table_a;
        wordCount = 0x400;
        maxLength = 0;
        minLength = 1;
        symbolMap = 0;
        break;
    case 1:
        words = self->line_table_c;
        wordCount = 1;
        maxLength = 0;
        minLength = 1;
        symbolMap = 0;
        break;
    case 2:
        words = self->line_table_b;
        wordCount = 0x400;
        maxLength = 0;
        minLength = 1;
        symbolMap = 1;
        break;
    }

    for (index = 0; index < wordCount; index++) {
        word = words[index];
        firstSkip = 0;
        firstFlags = 0;
        if (word == NULL) {
            wordCount = index;
            break;
        }
        length = buildReflectPacket(self, word, &firstSkip, &firstFlags);
        if (maxLength < length) {
            maxLength = length;
        }
        if (minLength > length) {
            minLength = length;
        }
    }

    textLength = strlen(text);
    pos = 0;
    limit = 0x100 - maxLength;
    while (pos < textLength) {
        advance = 0;
        chunk = (textLength - pos < 0x100) ? textLength - pos : 0x100;
        if (chunk < minLength) {
            break;
        }
        for (k = 0; k < chunk;) {
            consumed = parseReflectPacket(self, &normalized[k], &text[pos + k], 0x100 - k, chunk - k, symbolMap);
            if (consumed > 0) {
                if (k <= limit) {
                    advance = k + consumed;
                }
                k += consumed;
            } else {
                chunk += consumed;
                break;
            }
        }
        src = &text[pos];
        memcpy(masked, src, chunk);

        for (wordIndex = 0; wordIndex < wordCount; wordIndex++) {
            filterWord = words[wordIndex];
            skip = 0;
            flags = 0;
            length = buildReflectPacket(self, filterWord, &skip, &flags);
            if (length == 0 || chunk < length) {
                continue;
            }
            last = chunk - length;
            if (flags & 4) {
                for (k = 0; k <= last;) {
                    for (match = 0; match < length; match++) {
                        if (normalized[k + match] != filterWord[skip + match]) {
                            break;
                        }
                    }
                    if (match >= length && (pos + k <= 0 || isNameSymbolChar(self, text[pos + k - 1]))) {
                        for (n = 0; n < length; n++) {
                            masked[k + n] = '*';
                        }
                        char* scan;
                        char* out;
                        s32 tailCount = n;
                        scan = src + k + tailCount;
                        out = masked + k + tailCount;
                        while (k + tailCount < chunk) {
                            if (isNameSymbolChar(self, *scan)) {
                                break;
                            }
                            *out = '*';
                            scan++;
                            out++;
                            tailCount++;
                        }
                        n = tailCount;
                        k = k + n + 1;
                        found = 1;
                    } else if (k < chunk) {
                        k = validateReflectName(self, &text[pos + k]) + k + 1;
                    }
                }
            } else if (flags & 8) {
                for (rightOffset = 0; rightOffset <= last; rightOffset++) {
                    for (match = 0; match < length; match++) {
                        if (normalized[rightOffset + match] != filterWord[skip + match]) {
                            break;
                        }
                    }
                    if (match >= length &&
                        (pos + rightOffset + length >= chunk || isNameSymbolChar(self, text[pos + rightOffset + length]))) {
                        for (j = pos + rightOffset - 1; j >= 0; j--) {
                            if (isNameSymbolChar(self, text[j])) {
                                break;
                            }
                            masked[j] = '*';
                        }
                        for (n = 0; n < length; n++) {
                            masked[rightOffset + n] = '*';
                        }
                        rightOffset += n;
                        found = 1;
                    }
                }
            } else if (flags & 3) {
                s32 offset;
                for (offset = 0; offset <= last; offset++) {
                    for (match = 0; match < length; match++) {
                        if (normalized[offset + match] != filterWord[skip + match]) {
                            break;
                        }
                    }
                    if (match >= length) {
                        for (j = pos + offset - 1; j >= 0; j--) {
                            if (isNameSymbolChar(self, text[j])) {
                                break;
                            }
                            masked[j] = '*';
                        }
                        for (n = 0; n < length; n++) {
                            masked[offset + n] = '*';
                        }
                        char* scan;
                        char* out;
                        s32 tailCount = n;
                        scan = src + offset + tailCount;
                        out = masked + offset + tailCount;
                        while (offset + tailCount < chunk) {
                            if (isNameSymbolChar(self, *scan)) {
                                break;
                            }
                            *out = '*';
                            scan++;
                            out++;
                            tailCount++;
                        }
                        n = tailCount;
                        offset += n;
                        found = 1;
                    }
                }
            } else {
                for (k = 0; k <= last;) {
                    for (match = 0; match < length; match++) {
                        if (normalized[k + match] != filterWord[skip + match]) {
                            break;
                        }
                    }
                    s32 absolute;
                    if (match >= length && ((absolute = pos + k) <= 0 || isNameSymbolChar(self, text[absolute - 1])) &&
                        (absolute + length >= chunk || isNameSymbolChar(self, text[absolute + length]))) {
                        for (n = 0; n < length; n++) {
                            masked[k + n] = '*';
                        }
                        k = k + n + 1;
                        found = 1;
                    } else if (k < chunk) {
                        k = validateReflectName(self, &text[pos + k]) + k + 1;
                    }
                }
            }
        }

        removed = 0;
        for (k = 0; k < chunk; k++) {
            if (masked[k] == '*') {
                count = 0;
                for (end = k; end < chunk && masked[end] == '*'; end++) {
                    if ((u8)text[pos + end - removed] < 0x80 || (u8)text[pos + end - removed] >= 0xC0) {
                        count++;
                    }
                }
                for (n = 0; n < count; n++) {
                    text[pos + k - removed + n] = '*';
                }
                run = end - k;
                extra = run - count;
                if (extra != 0) {
                    base = pos + k;
                    dst = base - removed;
                    memmove(text + count + dst, text + (dst + run), textLength - (run + base));
                    removed += extra;
                    text[textLength - removed] = 0;
                }
                k = end - 1;
            }
        }
        if (advance == 0) {
            break;
        }
        pos += advance;
    }
    return found;
}

/* 0x80415FAC (0x74): whether `record` holds a word of the first or the second filter table (each pass masks it). */
s32 postMediatorRecord(NetworkWiiMediator* self, u8* record)
{
    bool found = false;

    found |= filterReflectText(self, (char*)record, 0);
    found |= filterReflectText(self, (char*)record, 2);
    return found;
}

/* 0x80416020 (0x8): filters `text` against the single-line table. */
s32 filterReflectTextSingle(NetworkWiiMediator* self, char* text)
{
    return filterReflectText(self, text, 1);
}

/* 0x80416028 (0x80): creates the network pool when there is none and initialises it. */
/* untyped: caller-owned payload - the sink's argument */
void initNetworkPool(NetworkWiiMediator* self, NetworkPoolCallback callback, void* arg,
                     const NetworkPoolConfig* config)
{
    if (getNetworkPool() == NULL) {
        new NetworkPool();
    }
    getNetworkPool()->init(callback, arg, config);
}

/* 0x804160A8 (0x78): creates the network pool when there is none and initialises it with the timed handler flag. */
/* untyped: caller-owned payload - the sink's argument */
void initNetworkPoolTimed(NetworkWiiMediator* self, NetworkPoolCallback callback, void* arg,
                          const NetworkPoolConfig* config, s32 timed)
{
    if (getNetworkPool() == NULL) {
        new NetworkPool();
    }
    getNetworkPool()->init(callback, arg, config, timed);
}

}

/* Finalizes the network pool singleton, then deletes it. */
void NetworkWiiMediator::deleteNetworkPool()
{
    if (getNetworkPool() != NULL) {
        getNetworkPool()->destroySession();
        delete getNetworkPool();
    }
}

/* Starts the EC sequence on the pool singleton, refused while the opening runs. */
void NetworkWiiMediator::ECStart()
{
    if (flag_1C != 0) {
        ((sNetworkLibrary*)getNetworkLogger())
            ->logError("NetworkWiiMediator::ECStart() must not be called, during openingStart()\n");
        return;
    }
    if (getNetworkPool() != NULL) {
        getNetworkPool()->start();
    }
}

extern "C" {

/* 0x804161D0 (0x30): arms the network pool's cleanup. */
void stopNetworkPool(NetworkWiiMediator* self)
{
    if (getNetworkPool() != NULL) {
        getNetworkPool()->startCleanup();
    }
}

/* 0x80416200 (0x30): forwards to the pool's (empty) ticket sync. */
void syncNetworkPoolTickets(NetworkWiiMediator* self)
{
    if (getNetworkPool() != NULL) {
        getNetworkPool()->syncTickets();
    }
}

/* 0x80416230 (0x40): forwards to the pool's (empty) ticket delete. */
void deleteNetworkPoolTicket(NetworkWiiMediator* self, s32 itemId)
{
    if (getNetworkPool() != NULL) {
        getNetworkPool()->deleteTicket(itemId);
    }
}

/* 0x80416270 (0x40): starts the purchase of catalogue item `itemId`. */
void purchaseNetworkPoolItem(NetworkWiiMediator* self, s32 itemId)
{
    if (getNetworkPool() != NULL) {
        getNetworkPool()->purchase(itemId);
    }
}

/* 0x804162B0 (0x38): whether the pool's startup finished (0 without a pool). */
u8 isNetworkPoolConfigRead(NetworkWiiMediator* self)
{
    if (getNetworkPool() != NULL) {
        return getNetworkPool()->isConfigRead();
    }
    return 0;
}

/* 0x804162E8 (0x38): whether the shop is available (0 without a pool). */
s32 isNetworkPoolShopAvailable(NetworkWiiMediator* self)
{
    if (getNetworkPool() != NULL) {
        return getNetworkPool()->isShopAvailable();
    }
    return 0;
}

/* 0x80416320 (0x50): hands the pool the account's user id and password. */
void setConnectionPaths(NetworkInstance* connection, const char* userId, const char* password)
{
    if (getNetworkPool() != NULL) {
        getNetworkPool()->setAccount(userId, password);
    }
}

/* 0x80416370 (0x48): the pool's point balance (0 without a pool). */
s32 getNetworkPoolPointBalance(NetworkWiiMediator* self, struct NetworkErrorInfo* error)
{
    if (getNetworkPool() != NULL) {
        return getNetworkPool()->getPointBalance(error);
    }
    return 0;
}

/* 0x804163B8 (0x38): whether the parental controls restrict the shop (0 without a pool). */
s32 isNetworkPoolPurchaseRestricted(NetworkWiiMediator* self)
{
    if (getNetworkPool() != NULL) {
        return getNetworkPool()->isPurchaseRestricted();
    }
    return 0;
}

/* 0x804163F0 (0x48): whether the pool bypasses the parental-control check (0 without a pool). */
u8 isNetworkPoolRestrictionBypassed(NetworkWiiMediator* self, s32 kind)
{
    if (getNetworkPool() != NULL) {
        return getNetworkPool()->isRestrictionBypassed(kind);
    }
    return 0;
}

/* 0x80416438 (0x30): opens the Wii Shop Channel's help page through the pool. */
void launchNetworkPoolShopHelp(NetworkWiiMediator* self)
{
    if (getNetworkPool() != NULL) {
        getNetworkPool()->launchShopHelp();
    }
}

/* 0x80416468 (0x50): stores the pool's transfer total. */
void setNetworkPoolTransferTotal(NetworkWiiMediator* self, u64 total)
{
    if (getNetworkPool() != NULL) {
        getNetworkPool()->setTransferTotal(total);
    }
}

/* 0x804164B8 (0x30): clears the pool's transfer total and completes its progress. */
void finishNetworkPoolTransfer(NetworkWiiMediator* self)
{
    if (getNetworkPool() != NULL) {
        getNetworkPool()->finishTransfer();
    }
}

/* 0x804164E8 (0x50): forwards to the pool's (empty) transfer option. */
void setNetworkPoolTransferOption(NetworkWiiMediator* self, s32 option, s32 value)
{
    if (getNetworkPool() != NULL) {
        getNetworkPool()->setTransferOption(option, value);
    }
}

/* 0x80416538 (0x40): forwards to the pool's (empty) transfer mode. */
void setNetworkPoolTransferMode(NetworkWiiMediator* self, s32 mode)
{
    if (getNetworkPool() != NULL) {
        getNetworkPool()->selectTransferMode(mode);
    }
}

/* 0x80416578 (0x30): starts the pool's download operation. */
void startNetworkPoolDownload(NetworkWiiMediator* self)
{
    if (getNetworkPool() != NULL) {
        getNetworkPool()->startDownload();
    }
}

}

/* Copies the reflect name (at most 31 characters) into `out` and returns the mediator's own copy. */
char* NetworkWiiMediator::getReflectName(char* out, u32 size)
{
    if (size != 0) {
        u32 length = (size < 32) ? size - 1 : 31;

        memcpy(out, reflect_name_3C, length);
        out[length] = 0;
    }
    return (char*)reflect_name_3C;
}

char* getNASToken(NetworkWiiMediator* self)
{
    return self->svl_result.svltoken;
}

/* Keeps the nine DWC game-info words; the two names and the title are copied into the mediator's own
 * buffers and the words point at those copies. */
void setGameInfo2d1c(NetworkWiiMediator* self, u32* info)
{
    const char* text;
    const u16* title;
    u32 length;

    self->game_info[0] = info[0];
    self->game_info[1] = info[1];
    self->game_info[2] = info[2];
    self->game_info_name[0] = 0;
    text = (const char*)info[3];
    if (text != NULL) {
        length = (strlen(text) < 17) ? strlen(text) : 16;
        memcpy(self->game_info_name, text, length);
        self->game_info_name[length] = 0;
    }
    self->game_info[3] = (u32)self->game_info_name;
    self->game_info[4] = info[4];
    self->game_info[5] = info[5];
    self->game_info_secret[0] = 0;
    text = (const char*)info[6];
    if (text != NULL) {
        length = (strlen(text) < 17) ? strlen(text) : 16;
        memcpy(self->game_info_secret, text, length);
        self->game_info_secret[length] = 0;
    }
    self->game_info[6] = (u32)self->game_info_secret;
    self->game_info_title[0] = 0;
    title = (const u16*)info[7];
    if (title != NULL) {
        u32 count = 0;

        while (title[count] != 0) {
            count++;
        }
        count = (count < 26) ? count : 25;
        memcpy(self->game_info_title, title, count * 2);
        self->game_info_title[count] = 0;
    }
    self->game_info[7] = (u32)self->game_info_title;
    self->game_info[8] = info[8];
}

void getGameInfo2d1c(NetworkWiiMediator* self, u32* out)
{
    out[0] = self->game_info[0];
    out[1] = self->game_info[1];
    out[2] = self->game_info[2];
    out[3] = self->game_info[3];
    out[4] = self->game_info[4];
    out[5] = self->game_info[5];
    out[6] = self->game_info[6];
    out[7] = self->game_info[7];
    out[8] = self->game_info[8];
}

/* Hands the terms object its buffer, empties every transfer slot and sets mode 1, both flags clear and the
 * default level. */
/* untyped: byte range - the MEM2 buffer handed to the terms object */
void initMediatorTerms(NetworkWiiMediator* self, void* buffer, u32 size)
{
    s32 i;

    initPatTerms(getPatTerms(), buffer, size);
    self->closeTransferSlots();
    for (i = 0; i < 4; i++) {
        self->clearTransferQueue(i);
    }
    self->transfer_mode = 1;
    self->transfer_flag_6DD1 = 0;
    self->transfer_flag_6DD2 = 0;
    self->transfer_level = 1.0f;
}

/* Starts the terms check, when there is a terms object. */
void startTermsCheck(NetworkWiiMediator* self)
{
    if (getPatTerms() != NULL) {
        requestPatTermsCheck(getPatTerms());
    }
}

/* The terms object's ready state, 0 when there is none. */
u32 getMediatorTermsStatus(NetworkWiiMediator* self)
{
    if (getPatTerms() != NULL) {
        return isPatTermsReady(getPatTerms());
    }
    return 0;
}

/* Whether the terms object's ready byte is set. */
u32 isPatTermsReady(PatTerms* terms)
{
    return terms->ready_0x0D != 0;
}

/* Starts the terms update, when there is a terms object. */
void startTermsUpdate(NetworkWiiMediator* self)
{
    if (getPatTerms() != NULL) {
        requestPatTermsUpdate(getPatTerms());
    }
}

/* Cancels the terms update, when there is a terms object. */
void cancelTermsUpdate(NetworkWiiMediator* self)
{
    if (getPatTerms() != NULL) {
        cancelPatTermsUpdate(getPatTerms());
    }
}

/* Stores the transfer mode, dropping every slot's queue when it changes. */
#pragma peephole on
void setMediatorTransferMode(NetworkWiiMediator* self, u32 mode)
{
    s32 i;

    if (self->transfer_mode != mode) {
        for (i = 0; i < 4; i++) {
            self->clearTransferQueue(i);
        }
    }
    self->transfer_mode = mode;
}
#pragma peephole off

/* Whether the terms update finished: 0 while the transfer mode is 0 or there is no terms object. */
s32 isMediatorTermsUpdateFinished(NetworkWiiMediator* self)
{
    if (self->transfer_mode != 0 && getPatTerms() != NULL) {
        return isTermsUpdateFinished(getPatTerms());
    }
    return 0;
}

/* Whether the terms object reached its update-finished state (11). */
bool isTermsUpdateFinished(PatTerms* terms)
{
    return terms->state_0x0C == 11;
}

/* Forwards to the graded terms progress. */
s32 getTermsProgressLevel(NetworkWiiMediator* self)
{
    return getMediatorTermsProgressLevel(self);
}

/* Grades the terms progress count against the threshold table: the index of the first threshold it does not
 * exceed (16 past the sixteenth), 0 when there is no terms object. */
s32 getMediatorTermsProgressLevel(NetworkWiiMediator* self)
{
    if (getPatTerms() != NULL) {
        u16 progress = getPatTermsProgress(getPatTerms());
        u16 thresholds[17] = {
            83, 117, 165, 234, 330, 467, 659, 931, 1316, 1859, 2626, 3709, 5239, 7401, 10455, 14768, 20860
        };
        s32 level;

        for (level = 0; level < 16; level++) {
            if (progress <= thresholds[level]) {
                break;
            }
        }
        return level;
    }
    return 0;
}

/* The terms progress count, 0 when there is no terms object. */
u16 getMediatorTermsProgress(NetworkWiiMediator* self)
{
    if (getPatTerms() != NULL) {
        return getPatTermsProgress(getPatTerms());
    }
    return 0;
}

/* Stores the terms object's +0xE2 byte, when there is a terms object. */
void setMediatorTermsFlag(NetworkWiiMediator* self, u32 flag)
{
    if (getPatTerms() != NULL) {
        setPatTermsFlag(getPatTerms(), flag);
    }
}

#pragma peephole on
void setPatTermsFlag(PatTerms* terms, u32 flag)
{
    terms->flag_0xE2 = flag;
}
#pragma peephole off

/* The terms object's +0xE2 byte, 0 when there is no terms object. */
u32 getMediatorTermsFlag(NetworkWiiMediator* self)
{
    if (getPatTerms() != NULL) {
        return getPatTermsFlag(getPatTerms());
    }
    return 0;
}

u32 getPatTermsFlag(PatTerms* terms)
{
    return terms->flag_0xE2;
}

/* Activates slot `slot` with its mode and level (while the terms object is up) and empties its queue. */
void NetworkWiiMediator::openTransferSlot(s8 slot, bool mode, f32 level)
{
    NetworkWiiMediatorTransferSlot* entry;

    if (getMediatorTermsStatus(this) == 0) {
        return;
    }
    if (slot < 0 || 4 <= slot) {
        return;
    }
    entry = &transfer_slots[slot];
    if (entry->active == 0) {
        entry->active = 1;
        entry->mode = mode;
        entry->flag = 0;
        entry->level = level;
        clearTransferQueue(slot);
    }
}

void NetworkWiiMediator::closeTransferSlot(s8 slot)
{
    NetworkWiiMediatorTransferSlot* entry;

    if (slot < 0 || 4 <= slot) {
        return;
    }
    entry = &transfer_slots[slot];
    if (entry->active != 0) {
        entry->active = 0;
    }
}

void NetworkWiiMediator::closeTransferSlots()
{
    s32 i;

    for (i = 0; i < 4; i++) {
        closeTransferSlot(i);
    }
}

void NetworkWiiMediator::clearTransferQueue(s8 slot)
{
    memset(&transfer_queue[slot << 12], 0, 0x1000);
    transfer_queued[slot] = 0;
    transfer_activity[slot] = 0;
    transfer_timer[slot] = 0;
}

/* 0x80416DB0 (0x88): reads up to `size` bytes of voice samples from the terms object while the transfer mode is on
 * and the +0x6DD1 flag is clear; 0 otherwise. */
s32 NetworkWiiMediator::readVoice(u8* out, s32 size)
{
    if (transfer_mode != 0 && getPatTerms() != NULL) {
        if (getTransferFlag6DD1()) {
            return 0;
        }
        return readPatTermsVoice(getPatTerms(), out, size);
    }
    return 0;
}

/* Appends one record (a u16 length, then the bytes) to the slot's queue, restarting a full queue;
 * returns the bytes taken, or 0 for a bad slot or an empty record. */
s32 NetworkWiiMediator::pushTransferRecord(s8 slot, const u8* data, s32 size)
{
    u16 length;
    u8* queue;
    s32* queued;

    if (slot < 0 || 4 <= slot) {
        return 0;
    }
    if (size <= 0) {
        return 0;
    }
    queued = &transfer_queued[slot];
    if ((u32)(size + *queued) > 0x1000) {
        *queued = 0;
    }
    length = size;
    queue = &transfer_queue[slot << 12];
    memcpy(queue + *queued, &length, sizeof(length));
    memcpy(&queue[*queued + 2], data, size);
    *queued = size + *queued + 2;
    return size + 2;
}

/* Takes the oldest record of the slot's queue into `out` (when it fits in `max` bytes) and returns its
 * length; also ages the slot's activity, re-judging it every 15 polls. */
s32 NetworkWiiMediator::popTransferRecord(s8 slot, u8* out, s32 max, s32 flags)
{
    u16 length;
    s32* queued;
    s32 offset;
    s32 taken;

    if (slot < 0 || 4 <= slot) {
        return 0;
    }
    if (transfer_timer[slot] <= 0) {
        if ((transfer_activity[slot] & 0xF0) >= 0xB0) {
            transfer_activity[slot] = 1;
        } else {
            transfer_activity[slot] = 0;
        }
        transfer_timer[slot] = 15;
    }
    transfer_timer[slot]--;
    queued = &transfer_queued[slot];
    if (*queued > 2) {
        transfer_activity[slot] += 0x10;
    }
    if (*queued <= 2) {
        *queued = 0;
        return 0;
    }
    offset = slot << 12;
    memcpy(&length, &transfer_queue[offset], sizeof(length));
    if (max < length) {
        *queued = 0;
        return 0;
    }
    memcpy(out, &transfer_queue[offset] + 2, length);
    taken = length + 2;
    *queued -= taken;
    if (*queued > 0) {
        memmove(&transfer_queue[offset], &transfer_queue[offset] + taken, *queued);
    }
    return length;
}

/* 0x80417080 (0x58): writes `size` bytes of voice samples to the terms object; 0 without one. */
s32 NetworkWiiMediator::writeVoice(const s16* samples, s32 size)
{
    if (getPatTerms() != NULL) {
        return writePatTermsVoice(getPatTerms(), samples, size);
    }
    return 0;
}

/* 0x804170D8 (0xA8): DSP-ADPCM encodes `size` bytes of 8 kHz samples into `out`; returns the encoded size (8 bytes
 * per started 14-sample frame). */
s32 NetworkWiiMediator::encodeVoice(u8* out, const s16* samples, s32 size)
{
    u8 info[0x60];
    u8 work[0x2F0];
    s32 count;

    count = encodeAdpcmSamples(samples, size / 2, 8000, 0, 0, out, info, work);
    if (count % 14 != 0) {
        count = (count / 14 + 1) * 14;
    }
    return count * 8 / 14;
}

/* 0x80417180 (0x24): the encoded size of `size` bytes of samples; 0 for a negative size. */
s32 NetworkWiiMediator::getEncodedVoiceSize(s32 size)
{
    if (size < 0) {
        return 0;
    }
    return getBytesForAdpcmSamples(size / 2);
}

/* 0x804171A4 (0x88): whether `size` bytes of samples average below the silence floor (64 per sample). */
s32 NetworkWiiMediator::isVoiceSilent(const s16* samples, s32 size)
{
    const s16* sample;
    s32 count;
    s32 sum;
    s32 i;

    count = size / 2;
    sum = 0;
    i = 0;
    sample = samples;
    for (; i < count; i++) {
        sum += labs(*sample);
        sample++;
    }
    return sum <= count * 64;
}

/* 0x8041722C (0x68): runs the terms object's echo suppressor over `size` bytes; 0 without one. */
s32 NetworkWiiMediator::suppressVoiceEcho(const u8* in, u8* out, s32 size)
{
    if (getPatTerms() != NULL) {
        return suppressPatTermsEcho(getPatTerms(), in, out, size);
    }
    return 0;
}

/* 0x80417294 (0x38): whether the terms object's update finished; 0 without one. */
bool NetworkWiiMediator::isVoiceReady()
{
    if (getPatTerms() != NULL) {
        return isTermsUpdateFinished(getPatTerms());
    }
    return 0;
}

void setMediatorTransferFlag6DD1(NetworkWiiMediator* self, u8 flag)
{
    self->transfer_flag_6DD1 = flag;
}

BOOL NetworkWiiMediator::getTransferFlag6DD1()
{
    return transfer_flag_6DD1;
}

void setMediatorTransferFlag6DD2(NetworkWiiMediator* self, u8 flag)
{
    self->transfer_flag_6DD2 = flag;
}

u8 NetworkWiiMediator::getTransferFlag6DD2()
{
    return transfer_flag_6DD2;
}

void setMediatorTransferLevel(NetworkWiiMediator* self, f32 level)
{
    self->transfer_level = level;
}

f32 NetworkWiiMediator::getTransferLevel()
{
    return transfer_level;
}

/* Sets an active slot's mode; mode 0 drops its queue. */
void NetworkWiiMediator::setTransferSlotMode(s8 slot, bool mode)
{
    NetworkWiiMediatorTransferSlot* entry;

    if (slot < 0 || 4 <= slot) {
        return;
    }
    entry = &transfer_slots[slot];
    if (entry->active != 0) {
        entry->mode = mode;
        if (entry->mode == 0) {
            clearTransferQueue(slot);
        }
    }
}

BOOL NetworkWiiMediator::getTransferSlotMode(s8 slot)
{
    NetworkWiiMediatorTransferSlot* entry;

    if (slot < 0 || 4 <= slot) {
        return 0;
    }
    entry = &transfer_slots[slot];
    if (entry->active != 0) {
        return entry->mode;
    }
    return 0;
}

void NetworkWiiMediator::setTransferSlotFlag(s8 slot, u8 flag)
{
    NetworkWiiMediatorTransferSlot* entry;

    if (slot < 0 || 4 <= slot) {
        return;
    }
    entry = &transfer_slots[slot];
    if (entry->active != 0) {
        entry->flag = flag;
    }
}

u8 NetworkWiiMediator::getTransferSlotFlag(s8 slot)
{
    NetworkWiiMediatorTransferSlot* entry;

    if (slot < 0 || 4 <= slot) {
        return 0;
    }
    entry = &transfer_slots[slot];
    if (entry->active != 0) {
        return entry->flag;
    }
    return 0;
}

/* Whether an active slot's ready flag (the activity's low nibble) is set. */
BOOL NetworkWiiMediator::isTransferSlotReady(s8 slot)
{
    if (slot < 0 || 4 <= slot) {
        return FALSE;
    }
    if (transfer_slots[slot].active == 0) {
        return FALSE;
    }
    return (transfer_activity[slot] & 0xF) != 0;
}

/* One step of the opening: start the library, wait for the NAS token, open the Pat interface and log in, then parse
 * the reflect texts; a failure is reported to the session handlers and stops the sequence. */
void NetworkWiiMediator::openingStart()
{
    sNetworkLibraryError error;
    s32 result;

    if (flag_1C != 0) {
        if (getInstance_() == NULL || GameSpyInterfaceThread::getInstance() == NULL) {
            ((sNetworkLibrary*)getNetworkLogger())
                ->logError("NetworkWiiMediator::openingStart() maybe be called before openingInit()\n");
            flag_1C = 0;
        }
        if (getNetworkPool() != NULL && getNetworkPool()->isECStarted()) {
            ((sNetworkLibrary*)getNetworkLogger())
                ->logError("NetworkWiiMediator::openingStart() must be called before ECStart()\n");
            flag_1C = 0;
            error.facility = 0x80000007;
            error.step = 0;
            error.code = 0;
            reportPatError(getInstance_(), 1, error);
        }
    }
    switch (flag_1C) {
    case 1:
        if (library_started != 0) {
            error.facility = 0x80000007;
            error.step = 106;
            error.code = 0;
            reportPatError(getInstance_(), 1, error);
            break;
        }
        result = ((sNetworkLibrary*)getNetworkLogger())->start(0, &error);
        if (result < 0) {
            reportPatError(getInstance_(), 1, error);
            flag_1C = 0;
        } else if (result > 0) {
            library_started = 1;
            memset(&svl_result, 0, sizeof(svl_result));
            if (field_24 != 0) {
                snprintf(svl_result.svltoken, sizeof(svl_result.svltoken), "DEBUG AUTHENTICATION TOKEN");
                flag_1C += 2;
            } else {
                GameSpyInterfaceThread::getInstance()->setWaitHandle(&svl_result);
                flag_1C++;
            }
        }
        break;
    case 2:
        result = GameSpyInterfaceThread::getInstance()->runNasLogin();
        if (result < 0) {
            GameSpyInterfaceThread::getInstance()->getErrorStruct((NetworkErrorInfo*)&error);
            reportPatError(getInstance_(), 1, error);
            flag_1C = 0;
        } else if (result > 0) {
            flag_1C++;
        }
        break;
    case 3:
        openPatInterface(getInstance_());
        setCallback(getInstance_(), (void (*)())mediatorEventCallback, this, 1);
        setConnectServerType(getInstance_(), 2);
        event_flags = 0;
        resetNetworkState(getInstance_());
        flag_1C++;
        break;
    case 4:
        if (event_flags & 1) {
            getErrorInfo654c(getInstance_(), (u32*)&error);
            reportPatError(getInstance_(), 1, error);
            flag_1C = 0;
        } else if (event_flags & 2) {
            error.facility = 0x80000007;
            error.step = 0;
            error.code = errorRecordCode613c(getInstance_(), NULL);
            reportPatError(getInstance_(), 1, error);
            flag_1C = 0;
        } else if ((u8)getNetworkBinaryState(getInstance_()) != 0) {
            flag_1C++;
        }
        break;
    case 5:
        if (event_flags & 1) {
            getErrorInfo654c(getInstance_(), (u32*)&error);
            reportPatError(getInstance_(), 1, error);
            flag_1C = 0;
        } else if (event_flags & 2) {
            error.facility = 0x80000007;
            error.step = 0;
            error.code = errorRecordCode613c(getInstance_(), NULL);
            reportPatError(getInstance_(), 1, error);
            flag_1C = 0;
        } else if (handleNetworkState1(getInstance_()) != 0 || (event_flags & 0x10)) {
            flag_1C++;
        } else if ((u8)getNetworkBinaryState(getInstance_()) == 0) {
            flag_1C--;
        }
        break;
    case 6:
        parseReflectLines(this, 0);
        parseReflectLines(this, 1);
        parseReflectLines(this, 2);
        notifyPatEvent(getInstance_(), 1, 0, NULL);
        flag_1C = 0;
        break;
    }
}

BOOL NetworkPool::isECStarted()
{
    return ec_started;
}

/* One step of the closing: shut the Pat session down, release the Pat interface, then stop the library. */
void NetworkWiiMediator::openingStop()
{
    s32 result;

    if (flag_1D != 0 && getInstance_() == NULL) {
        ((sNetworkLibrary*)getNetworkLogger())
            ->logError("Maybe, NetworkWiiMediator::openingStop() is called after openingFinal()\n");
        flag_1D = 0;
    }
    switch (flag_1D) {
    case 1:
        if (isCallback(getInstance_(), 1) == 0) {
            flag_1D = 5;
            break;
        }
        if (hasMultipleRefs60d4(getInstance_()) != 0) {
            flag_1D = 4;
            break;
        }
        if ((u8)getNetworkBinaryState(getInstance_()) == 0) {
            flag_1D = 4;
            break;
        }
        event_flags = 0;
        sendReqShut(getInstance_(), 1);
        flag_1D++;
        break;
    case 2:
        if ((event_flags & 1) || (event_flags & 2) || (event_flags & 0x10)) {
            event_flags = 0;
            resetNetworkState3(getInstance_());
            flag_1D++;
        }
        break;
    case 3:
        if (event_flags & 8) {
            flag_1D++;
        }
        break;
    case 4:
        resetCallback(getInstance_(), 1);
        decrement60d4(getInstance_());
        flag_1D++;
        break;
    case 5:
        result = 1;
        if (library_started != 0) {
            result = ((sNetworkLibrary*)getNetworkLogger())->stop();
        }
        if (result > 0) {
            notifyPatEvent(getInstance_(), 2, 0, NULL);
            library_started = 0;
            flag_1D = 0;
        }
        break;
    }
}

/* Folds a Pat interface event into the event flags the opening and closing steps poll. */
void NetworkWiiMediator::applyEvent(s32 code, s32 a, s32 b, s32 c, const GameSpyEventMsg* msg)
{
    switch (code) {
    case 0x8000:
    case 0x8007:
        event_flags |= 1;
        break;
    case 0x8002:
        event_flags |= 2;
        break;
    case 0x8004:
        if (b != 0) {
            event_flags |= 1;
        }
        break;
    case 0x8005:
        event_flags |= 8;
        break;
    case 0x8006:
        event_flags |= 0x10;
        break;
    }
}
