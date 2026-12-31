/*
 * ef/ef_animcurve.cpp - the effect library's key-frame animation curves: the tick resolvers, the `u8` (u16.16
 *   fixed-point) and `f32` interpolation kernels (type 0 linear, 1 cubic with bits 2/3 picking 0.0f or 1.5f inner
 *   terms, 2 hold, else `NW4R_ASSERT(0)`), the divider walk, the key searches, the random generator (`seed *
 *   0x343FD + 0x269EC3`) and name hash, the two 0x100-byte channel tables' getters, the resource splitter, the
 *   u8 / f32 / signed-f32 / pattern / child-creation curve evaluators, and the creation queue's constructor pair.
 * RANGE. .text 0x8009CDBC-0x800A3044 (26 functions, defined in retail order); extab 0x80009A98-0x80009B40,
 *   extabindex 0x80022BC0-0x80022CBC (21 records: the five leaf bodies have none), .data 0x80591C68-0x805922C0
 *   (the channel tables, then three copies of the `__FILE__` string "ef_animcurve.cpp" at 0x80591E68, 0x80592260
 *   and 0x805922AC), .sdata2 0x80795FB8-0x80795FF0.
 * FLAGS. `cflags_main`; file-wide `#pragma peephole off` (retail keeps `clrlwi`/`extrwi` + `cmpwi` unfused) and
 *   `#pragma fp_contract off` (retail keeps `fmuls` + `fadds`/`fsubs` apart); file-wide `#pragma pool_data off`
 *   and `#pragma dont_inline on` (see SHAPES); `#pragma optimization_level 1` around `ef_anim_latch_tex_type`
 *   (it keeps retail's first store; see RESIDUALS).
 * NAMES. GUESS (from the bodies): `ef_anim_resolve_tick`, `ef_anim_resolve_key_index`, `ef_anim_interp_u8`,
 *   GUESS: `ef_anim_advance_dividers`, `ef_anim_find_bracket_keys`, `ef_anim_split_resource`, `ef_anim_table_lo`,
 *   GUESS: `ef_anim_table_hi`, `ef_anim_interp_f32`, `ef_anim_key_copy`, `ef_anim_key_search`,
 *   GUESS: `ef_anim_fire_child_key`, `ef_anim_copy_u8_channels`, `ef_anim_key_tick`, `ef_anim_copy_f32_channels`,
 *   GUESS: `__ct__13CreationQueueFv`, `__ct__18CreationQueueEntryFv`, the byte tables `ef_anim_table_lo_bytes`/
 *   GUESS: `ef_anim_table_hi_bytes`, the `ef_anim_*_str` strings by their text and the `ef_anim_f32_*` constants
 *   GUESS: by their values.  The parameter names are the source's own, from the pointer
 *   messages (`header`, `tick`, `tickF32`, `resDiv`, `final`, `mCmdList`, `target`, `key`, `divL`, `divH`, `pHead`,
 *   `random`, `randomTable`, `nameTable`, `pp`, `ptrFixed`, `ptrBase`). GUESS: the record names (`EfAnimCurveKey`,
 *   `EfAnimChildKey`, `EfAnimRandomRange`, ...) and the particle owner chain's field names (`mManager`,
 *   `mManagerEM`, `mManagerEF`, `mManagerES`, after nw4r::ef's spelling) come from the offsets these bodies read.
 *   GUESS: `ef_anim_curve_u8` (0x8009DEB0), `ef_anim_curve_f32` (0x8009F85C), `ef_anim_curve_rotate` (0x800A02F8):
 *   the u8, f32 and signed-f32 curve evaluators.
 *   GUESS: `ef_anim_curve_texture` (0x800A0D04), `ef_anim_curve_child` (0x800A1CA8): the texture-pattern and
 *   child-creation curve evaluators.
 *   GUESS: `ef_anim_latch_tex_type` (0x800A14A4), `ef_anim_tex_ramp` (0x800A1504): the texture key type's latch
 *   and the pattern ramp.
 *   GUESS: `ef_anim_rand_next` (0x8009EEDC): the random generator's LCG step.
 *   GUESS: `ef_anim_name_hash` (0x8009EEF4): hashes the seed, the curve's id, the key and the division.
 * RESIDUALS. 4 partial rows, every one written:
 *  - `ef_anim_latch_tex_type`: one register: the final `or` writes r6 (the local's register) where retail writes
 *    r0 (`self->mKeyTypeBits = b | ...` writes r0 but adds a `clrlwi`, also as `(u8)(...)`, `& 0xFF` or with a `u8`
 *    local for the shifted type; `&=` then `|=` on the field costs 8 B; level 2-4 drop the first store);
 *  - ef_anim_curve_u8: declaring the final channel bit before the first hash restores the mode
 *    and exact-key source registers. The step and seed registers still swap, and the two random
 *    hashes and final channel bit differ. 34 words differ at 2468 bytes.
 *  - `ef_anim_curve_rotate`: subtracting keyLo before dividing in place puts t in f31 and the
 *    conversion constant in f30. The key span holds both records and their index,
 *    restoring the r4 index and r3 address. The subtraction writes f31 instead of f2 at +0x470 and
 *    the division reads it at +0x490. Two words differ.
 *  - ef_anim_curve_f32: splitting the subtraction and division restores t in f31 and the
 *    conversion constant in f30 as in ef_anim_curve_rotate. The subtraction still writes f31
 *    instead of f2 at +0x470, read by the division at +0x490. These are the only two differing words.
 *    EfAnimKeySpan restores the r4 index and r3 record in both interpolators. Keeping the exact
 *    random index narrow and widening the interpolated indices to u32 restores the saved registers
 *    when the upper random index is declared before rstride.
 *   flipcheck: `.data` and `.sdata2` are byte-identical; `.text` differs only in the rows above, and the
 *   `.sdata2` layout reads as different because the map names the pool words (`ef_anim_f32_*`) where our
 *   literals are anonymous `@` constants of the same bytes at the same offsets.
 * SHAPES. ef_anim_resolve_key_index shares one u32 count between the two timing branches.
 *   Declaring it before the output resets gives flags r3 and the tick count r4.
 * SHAPES. `ef_anim_curve_rotate` reads each random record's sign byte through a `const u8* sign` local (the inline
 *   `*((const u8*)range + pairBytes)` swaps the `lbzx` operands).
 * SHAPES. `ef_anim_name_hash` sums `d*K + c*K + (a*K + b*K) + 0x4BF53` in that grouping (retail's add order).
 * SHAPES. The data is the unit's own: the two divisor tables are defined first (`.data` +0x0/+0x100), the strings
 *   are literals (first-use order, `#pragma pool_data off`) and every float is a literal (the `.sdata2` pool in
 *   first-use order).  `ef_anim_find_bracket_keys` and `ef_anim_key_search` are `inline` under a file-wide
 *   `#pragma dont_inline on`: their weak copies stay in retail's place and their strings are the `@STRING@` tail
 *   (one "ef_animcurve.cpp" copy each).
 *   The kernels take the curve type last (retail evaluates it after the three floats); their cubic branches are
 *   one expression after the two constants (named products colour the floats differently). The key searches read
 *   their u16 keys `stride` bytes apart; the exact-key flag is a `bool` stored through a `bool*` (no `clrlwi` before
 *   its stores); a random record's u16 index is read into a `u32` local (the u16 one takes another register).
 *   `__ct__13CreationQueueFv` walks the queue entries with a bottom-tested loop.
 * SHAPES. The three curve evaluators read a key's flags through its data pointer (`EF_ANIM_KEY_OF(src)`, retail's
 *   `lbz -0xA(data)`) rather than through the record pointer, declare `rstride` uninitialised ahead of a `u32`
 *   `mask` (both pin retail's callee-saved order), add the random block's 4-byte header before the scaled index
 *   (`random + 4 + r * rstride`), and declare a random pair's `scale` before its `base` (the f2/f1 load order).
 *   `ef_anim_tex_ramp` holds its slot in a `u16` (the `s32` one is narrowed into a scratch register first).
 *   `ef_anim_interp_u8` declares `c0` then `c1` and sets them with if/else statements (the ternaries colour
 *   `t`/`c1` f7/f5); `ef_anim_latch_tex_type` (level 1) keeps the value of the `&=` in a `u8` local and `|=`s it.
 *   `ef_anim_resolve_tick` spells `mode - 1` at both uses (a named `last` takes r5 and pushes the tick count and
 *   flags one register up).
 */

#include "types.h"
#include "mh3_pad.h" /* the owner header (rule 2) */
#include "nw4r/math.h"
#include "ef/ef_torus.h" /* ef_fabsf (rule 2) */
#include "ef/ef_particlemanager.h"
#include "ef/ef_animcurve.h" /* the unit's own header */
#include "ef/ef_creationqueue.h" /* CreationQueue and its two `Add` members (rule 2) */
#include "nw4r/db_assert.h" /* nw4r::db::Panic and NW4R_ASSERT (rule 2) */
#include "MSL/mathf.h" /* fabsf (rule 2) */

#pragma peephole off
#pragma fp_contract off
#pragma pool_data off
#pragma dont_inline on


/* The divisor table `ef_anim_table_lo` indexes (`.data`, ahead of the strings). */
u8 ef_anim_table_lo_bytes[0x100] = {
    0x00, 0x01, 0x01, 0x02, 0x01, 0x02, 0x02, 0x03, 0x01, 0x02, 0x02, 0x03, 0x02, 0x03, 0x03, 0x04,
    0x01, 0x02, 0x02, 0x03, 0x02, 0x03, 0x03, 0x04, 0x02, 0x03, 0x03, 0x04, 0x03, 0x04, 0x04, 0x05,
    0x01, 0x02, 0x02, 0x03, 0x02, 0x03, 0x03, 0x04, 0x02, 0x03, 0x03, 0x04, 0x03, 0x04, 0x04, 0x05,
    0x02, 0x03, 0x03, 0x04, 0x03, 0x04, 0x04, 0x05, 0x03, 0x04, 0x04, 0x05, 0x04, 0x05, 0x05, 0x06,
    0x01, 0x02, 0x02, 0x03, 0x02, 0x03, 0x03, 0x04, 0x02, 0x03, 0x03, 0x04, 0x03, 0x04, 0x04, 0x05,
    0x02, 0x03, 0x03, 0x04, 0x03, 0x04, 0x04, 0x05, 0x03, 0x04, 0x04, 0x05, 0x04, 0x05, 0x05, 0x06,
    0x02, 0x03, 0x03, 0x04, 0x03, 0x04, 0x04, 0x05, 0x03, 0x04, 0x04, 0x05, 0x04, 0x05, 0x05, 0x06,
    0x03, 0x04, 0x04, 0x05, 0x04, 0x05, 0x05, 0x06, 0x04, 0x05, 0x05, 0x06, 0x05, 0x06, 0x06, 0x07,
    0x01, 0x02, 0x02, 0x03, 0x02, 0x03, 0x03, 0x04, 0x02, 0x03, 0x03, 0x04, 0x03, 0x04, 0x04, 0x05,
    0x02, 0x03, 0x03, 0x04, 0x03, 0x04, 0x04, 0x05, 0x03, 0x04, 0x04, 0x05, 0x04, 0x05, 0x05, 0x06,
    0x02, 0x03, 0x03, 0x04, 0x03, 0x04, 0x04, 0x05, 0x03, 0x04, 0x04, 0x05, 0x04, 0x05, 0x05, 0x06,
    0x03, 0x04, 0x04, 0x05, 0x04, 0x05, 0x05, 0x06, 0x04, 0x05, 0x05, 0x06, 0x05, 0x06, 0x06, 0x07,
    0x02, 0x03, 0x03, 0x04, 0x03, 0x04, 0x04, 0x05, 0x03, 0x04, 0x04, 0x05, 0x04, 0x05, 0x05, 0x06,
    0x03, 0x04, 0x04, 0x05, 0x04, 0x05, 0x05, 0x06, 0x04, 0x05, 0x05, 0x06, 0x05, 0x06, 0x06, 0x07,
    0x03, 0x04, 0x04, 0x05, 0x04, 0x05, 0x05, 0x06, 0x04, 0x05, 0x05, 0x06, 0x05, 0x06, 0x06, 0x07,
    0x04, 0x05, 0x05, 0x06, 0x05, 0x06, 0x06, 0x07, 0x05, 0x06, 0x06, 0x07, 0x06, 0x07, 0x07, 0x08,
};

/* The divisor table `ef_anim_table_hi` indexes. */
u8 ef_anim_table_hi_bytes[0x100] = {
    0x00, 0x01, 0x02, 0x02, 0x04, 0x04, 0x04, 0x04, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08,
    0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10,
    0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
    0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
    0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40,
    0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40,
    0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40,
    0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40,
    0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
    0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
    0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
    0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
    0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
    0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
    0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
    0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
};


/* The pointer guard every ef entry point carries: the RVL address-range chain (seven windows, the
 * first `if` carrying two tests - the compiler materialises six BOOLs). */
#define NW4R_VALID_PTR(p)                                                                          \
    (((u32)(p) & 0xFF000000) == 0x80000000 || ((u32)(p) & 0xFF800000) == 0x81000000 ||             \
     ((u32)(p) & 0xF8000000) == 0x90000000 || ((u32)(p) & 0xFF000000) == 0xC0000000 ||             \
     ((u32)(p) & 0xFF800000) == 0xC1000000 || ((u32)(p) & 0xF8000000) == 0xD0000000 ||             \
     ((u32)(p) & 0xFFFFC000) == 0xE0000000)

#define NW4R_POINTER_ASSERT(p, line, msg, file)                                                    \
    (NW4R_VALID_PTR(p) ? (void)0 : nw4r::db::Panic(file, line, msg, (p)))

/* The header record the curve readers hold: a flags byte, a divisor count and a key count.  The
 * `key` record ef_anim_advance_dividers walks is the same shape but read through its own `+0x00` count. */
struct EfAnimHeader {
    /* +0x00 */ u8 pad_0x00;
    /* +0x01 */ u8 mTarget;            /* the channel the curve drives: 'h', 'l', 'p', ... */
    /* +0x02 */ u8 pad_0x02[0x2];
    /* +0x04 */ u8 mFlags;
    /* +0x05 */ u8 mDivCount;
    /* +0x06 */ u16 mNameId;           /* the curve's id, hashed with the seed for its random keys */
    /* +0x08 */ u16 mTickCount;
    /* +0x0A */ u8 pad_0x0A[0x2];
    /* +0x0C */ u32 mKeyBytes;         /* the key block's size: the random block follows it */
    /* +0x10 */ u32 mRandomBytes;      /* the random block's size: the random table follows it */
    /* +0x14 */ u32 mRandomTableBytes; /* the random table's size: the name table follows it */
    /* +0x18 */ u8 pad_0x18[0x8];
}; /* size: 0x20 (the key block starts right after it) */

/* A value curve's key block header: its leading u16 key count (the records follow at +0x4). */
struct EfAnimKeyRange {
    /* +0x00 */ u16 mKeyCount;
}; /* size: 0x2 (lower bound: +0x00 is the highest offset read) */


/* A resolved key: a 4-bit value, a 2-bit type and the index of its word in the curve's name table. */
struct EfAnimKey {
    /* +0x00 */ u8 mValue;
    /* +0x01 */ u8 mType;
    /* +0x02 */ u16 mTick;
}; /* size: 0x4 */

/* One record of a pattern curve's key block: its tick, its flags (non-zero: random; bit 1 picks the
 * random table over the random block) and either the key itself or the random entry's index. */
struct EfAnimKeyEntry {
    /* +0x00 */ u16 mTick;
    /* +0x02 */ u8 mFlags;
    /* +0x03 */ u8 pad_0x03[0x9];
    /* +0x0C */ union {
        EfAnimKey mKey;
        u16 mRandomIndex;
    } mValue;
}; /* size: 0x10 */

struct EfAnimKeyBlock {
    /* +0x00 */ u16 mCount;
    /* +0x02 */ u8 pad_0x02[0x2];
    /* +0x04 */ EfAnimKeyEntry mEntry[1];
}; /* size: 0x14 (a variable-length block: mCount records) */

/* One record of the random block: a base key and the mode that randomises its type bits. */
struct EfAnimRandomEntry {
    /* +0x00 */ EfAnimKey mKey;
    /* +0x04 */ u8 mMode;
    /* +0x05 */ u8 pad_0x05[0x3];
}; /* size: 0x8 */

struct EfAnimRandomBlock {
    /* +0x00 */ u8 pad_0x00[0x4];
    /* +0x04 */ EfAnimRandomEntry mEntry[1];
}; /* size: 0xC (a variable-length block) */

/* The random table: a key count and the keys a random draw picks from. */
struct EfAnimRandomTable {
    /* +0x00 */ u16 mCount;
    /* +0x02 */ u8 pad_0x02[0x2];
    /* +0x04 */ EfAnimKey mKey[1];
}; /* size: 0x8 (a variable-length block: mCount keys) */

/* The name table: the words a key's mTick indexes (texture names, for the pattern curves). */
struct EfAnimNameTable {
    /* +0x00 */ u8 pad_0x00[0x4];
    /* +0x04 */ u32 mName[1];
}; /* size: 0x8 (a variable-length block) */

/* One record of a value curve's key block: its tick, its flags (non-zero: random; bit 1 picks the random
 * table over the random block), one interpolation type per channel, then either one f32 per selected
 * channel or the random entry's index (the record is 0xC + 4 * channels bytes long). */
struct EfAnimCurveKey {
    /* +0x00 */ u16 mTick;
    /* +0x02 */ u8 mFlags;
    /* +0x03 */ u8 pad_0x03;
    /* +0x04 */ u8 mType[8];
    /* +0x0C */ union {
        f32 mValue[1];
        u8 mByte[1];
        u16 mRandomIndex;
    } mData;
}; /* size: 0x10 (a variable-length record: 0xC + 4 * channels, or 0xC + channels rounded to 2 for a u8
    * curve) */

/* Adjacent records for an interpolated tick. */
struct EfAnimKeySpan {
    /* +0x0 */ const EfAnimCurveKey* lower;
    /* +0x4 */ const EfAnimCurveKey* upper;
    /* +0x8 */ u32 index;
}; /* size: 0xC */

/* A random byte: `mBase + mRange * (s16)(hash >> 16) / 32768`, clamped to [0, 255] (the u8 curves' random
 * records hold one pair per channel). */
struct EfAnimRandomByte {
    /* +0x00 */ u8 mBase;
    /* +0x01 */ u8 mRange;
}; /* size: 0x2 */

/* A random value: `mBase + mRange * (hash >> 16)` (the random records hold one pair per channel). */
struct EfAnimRandomRange {
    /* +0x00 */ f32 mBase;
    /* +0x04 */ f32 mRange;
}; /* size: 0x8 */

/* The owner chain a particle reaches its effect system's creation queue through: particle manager ->
 * emitter -> effect -> effect system (the queue sits at +0x10; `ef/ef_effect.cpp` executes it). */
struct EfAnimEffectSystem {
    /* +0x00 */ u8 pad_0x00[0x10];
    /* +0x10 */ CreationQueue mCreationQueue;
}; /* size: 0xC014 (lower bound: the queue is the last member read) */

struct EfAnimEffect {
    /* +0x00 */ u8 pad_0x00[0x20];
    /* +0x20 */ EfAnimEffectSystem* mManagerES;
}; /* size: 0x24 (lower bound) */

struct EfAnimEmitter {
    /* +0x00 */ u8 pad_0x00[0xBC];
    /* +0xBC */ EfAnimEffect* mManagerEF;
}; /* size: 0xC0 (lower bound) */

struct EfAnimParticleManager {
    /* +0x00 */ u8 pad_0x00[0x20];
    /* +0x20 */ EfAnimEmitter* mManagerEM;
}; /* size: 0x24 (lower bound) */

/* The particle fields the curve commands touch: three channel words, the channels' key values as
 * nibbles and their key types as bit pairs, the owning particle manager, the remaining life a child
 * creation inherits, the one-shot latch and the ramp phase. */
struct EfAnimParticle {
    /* +0x00 */ u8 pad_0x00[0x88];
    /* +0x88 */ u32 mChannel[3];
    /* +0x94 */ u16 mKeyValueBits;
    /* +0x96 */ u8 mKeyTypeBits;
    /* +0x97 */ u8 pad_0x97[0xC8 - 0x97];
    /* +0xC8 */ EfAnimParticleManager* mManager;
    /* +0xCC */ u8 pad_0xCC[0xE2 - 0xCC];
    /* +0xE2 */ u16 mLife;
    /* +0xE4 */ u8 mLatched;
    /* +0xE5 */ u8 mPhase;
}; /* size: 0xE6 (lower bound: +0xE5 is the highest offset read) */

/* A child-creation key's payload: the setting a queued creation copies and the name-table index of the
 * resource it creates. */
struct EfAnimChildSetting {
    /* +0x00 */ Setting mSetting;
    /* +0x0A */ u16 mNameIndex;
}; /* size: 0xC */

/* One record of a child-creation curve's key block: its tick, its flags (non-zero: random; bit 1 picks
 * the random table) and either the payload or the random entry's index. */
struct EfAnimChildKey {
    /* +0x00 */ u16 mTick;
    /* +0x02 */ u8 mFlags;
    /* +0x03 */ u8 pad_0x03[0x9];
    /* +0x0C */ union {
        EfAnimChildSetting mSetting;
        u16 mRandomIndex;
    } mData;
}; /* size: 0x18 */

struct EfAnimChildKeyBlock {
    /* +0x00 */ u16 mCount;
    /* +0x02 */ u8 pad_0x02[0x2];
    /* +0x04 */ EfAnimChildKey mEntry[1];
}; /* size: 0x1C (a variable-length block: mCount records) */

/* The child-creation random table: a payload count and the payloads a random draw picks from. */
struct EfAnimChildTable {
    /* +0x00 */ u16 mCount;
    /* +0x02 */ u8 pad_0x02[0x2];
    /* +0x04 */ EfAnimChildSetting mEntry[1];
}; /* size: 0x10 (a variable-length block: mCount payloads) */

/* The name hash's word, folded byte by byte. */
union EfAnimHash {
    u32 mWord;
    u8 mByte[4];
}; /* size: 0x4 */

/* The ramp record ef_anim_tex_ramp reads: its two curve endpoints as bytes, plus the flags byte whose bit 2
 * picks the wrap rule. */
struct EfAnimRamp {
    /* +0x00 */ u8 mEnd;
    /* +0x01 */ u8 mStart;
    /* +0x02 */ u8 pad_0x02;
    /* +0x03 */ u8 mFlags;
}; /* size: 0x4 */

/* The key searches walk a table of records `stride` bytes apart whose leading u16 is the key. */
#define EF_ANIM_KEY_AT(base, stride, i) (*(const u16*)((const u8*)(base) + (i) * (stride)))

/* The key record a curve key's data pointer lies in (`data` points at the record's `mData`). */
#define EF_ANIM_KEY_OF(data)                                                                       \
    ((const EfAnimCurveKey*)((const u8*)(data) - (u32) & ((const EfAnimCurveKey*)0)->mData))

/* Fires one child-creation key of ef_anim_curve_child's curve. */
#define EF_ANIM_FIRE(entry)                                                                        \
    ef_anim_fire_child_key((entry), seed, header, (const EfAnimNameTable*)nameTable,                          \
                (const EfAnimChildTable*)randomTable, pp, divA)

extern "C" {

/* 0x80463F04 - the range helper the fractional key lookup measures its distance with. */

/* The unit's functions, in retail order (each is defined below in the same order). */
void ef_anim_resolve_tick(u32 mode, const EfAnimHeader* header, u32 step, u16* tick, f32* tickF32,
                 u32* resDiv);
void ef_anim_resolve_key_index(u32 mode, const EfAnimHeader* header, u32 step, u16* tick, f32* tickF32,
                 u32* resDiv, u8* final);
void ef_anim_curve_u8(const u8* mCmdList, u8* target, u32 step, u16 seed, u32 mode);
u8 ef_anim_interp_u8(u32 tick, u8 start, u8 end, u8 type);
void ef_anim_advance_dividers(const EfAnimHeader* header, const EfAnimKeyRange* key, u32 lo, u32* divL,
                 u32* divH);
u32 ef_anim_rand_next(u32 seed);
u32 ef_anim_name_hash(u16 a, u16 b, u16 c, u32 d);
void ef_anim_find_bracket_keys(u32* out, bool* flag, u16* outLo, u16* outHi, s32 target, f32 frac,
                 const u16* ptrBase, u32 stride, s32 lo, s32 hi);
void ef_anim_split_resource(const u8* pHead, const EfAnimHeader** header, const u8** key, const u8** random,
                 const u8** randomTable, const u8** nameTable);
u8 ef_anim_table_lo(u32 index);
u8 ef_anim_table_hi(u32 index);
void ef_anim_curve_f32(const u8* mCmdList, f32* target, u32 step, u16 seed, u32 mode);
f32 ef_anim_interp_f32(f32 t, f32 a, f32 b, u8 type);
void ef_anim_curve_rotate(const u8* mCmdList, f32* target, u32 step, u16 seed, u32 mode);
void ef_anim_curve_texture(const u8* mCmdList, EfAnimParticle* pp, u32 step, u16 seed, u32 mode,
                 const u8** nameTableOut, u32** target, EfAnimDivider* divider);
void ef_anim_key_copy(EfAnimKey* dst, const EfAnimKey* src);
void ef_anim_key_search(s32* out, s32 target, const u16* ptrBase, u32 stride, s32 lo, s32 hi, int flag);
void ef_anim_latch_tex_type(EfAnimParticle* self, const EfAnimDivider* arg);
void ef_anim_tex_ramp(EfAnimParticle* self, const EfAnimDivider* divider, const EfAnimRamp* ramp,
                 struct EfPmManager* manager, const EfAnimNameTable* nameTable, u32* target);
void ef_anim_fire_child_key(const EfAnimChildKey* ptrFixed, u16 seed, const EfAnimHeader* header,
                 const EfAnimNameTable* nameTable, const EfAnimChildTable* randomTable, EfAnimParticle* pp,
                 u32 div);
void ef_anim_curve_child(const u8* mCmdList, EfAnimParticle* pp, u32 step, u16 seed, u32 mode);
void ef_anim_copy_u8_channels(const u8* mCmdList, u8* target, u32 step, u32 mode);
void ef_anim_key_tick(const EfAnimHeader* header, u32 step, u16* tick, u32 mode);
void ef_anim_copy_f32_channels(const u8* mCmdList, f32* target, u32 step, u32 mode);

/* 0x8009CDBC - resolves the key tick, fractional tick and divisor of position `step` in a curve `mode`
 * steps long (`header` holds the tick count, flags and divisor count); a tick count <= 1 gives tick 0. */
void ef_anim_resolve_tick(u32 mode, const EfAnimHeader* header, u32 step, u16* tick, f32* tickF32,
                 u32* resDiv) {
    NW4R_POINTER_ASSERT(header, 0x87, "NW4R:Pointer Error\nheader(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(tick, 0x88, "NW4R:Pointer Error\ntick(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(tickF32, 0x89, "NW4R:Pointer Error\ntickF32(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(resDiv, 0x8A, "NW4R:Pointer Error\nresDiv(=%p) is not valid pointer.", "ef_animcurve.cpp");

    *resDiv = 0;
    u16 count = header->mTickCount;
    if (count <= 1) {
        *tick = 0;
        *tickF32 = 0.0f;
        *resDiv = step;
        return;
    }

    u8 flags = header->mFlags;
    if ((flags & 0x20) == 0 && header->mDivCount <= 1) {
        if ((flags & 0x80) == 0) {
            if (step >= count - 1) {
                *tick = count - 1;
            } else {
                *tick = step;
            }
            *tickF32 = *tick;
            return;
        }
        if (mode == 1) {
            *tickF32 = count - 1;
        } else {
            f32 t = (f32)step * ((f32)(count - 1) / (f32)(mode - 1));
            *tickF32 = t;
            if (t > (f32)(header->mTickCount - 1)) {
                *tickF32 = header->mTickCount - 1;
            }
        }
        *tick = *tickF32;
        return;
    }

    if ((flags & 0x80) == 0) {
        u32 div = step / (count - 1);
        *resDiv = div;
        u8 flags2 = header->mFlags;
        if ((flags2 & 0x40) == 0) {
            if ((flags2 & 0x20) == 0 && div >= header->mDivCount) {
                *tick = header->mTickCount - 1;
                *resDiv = (u8)(header->mDivCount - 1);
            } else {
                *tick = step - div * (header->mTickCount - 1);
            }
        } else if ((flags2 & 0x20) == 0 && div >= header->mDivCount) {
            if (header->mDivCount % 2 == 0) {
                *tick = 0;
            } else {
                *tick = header->mTickCount - 1;
            }
            *resDiv = (u8)(header->mDivCount - 1);
        } else if ((div & 1) == 0) {
            *tick = step - div * (header->mTickCount - 1);
        } else {
            *tick = (header->mTickCount - 1) * (div + 1) - step;
        }
        *tickF32 = *tick;
        return;
    }

    if (step >= mode - 1) {
        if ((flags & 0x40) == 0 || header->mDivCount % 2 != 0) {
            *tick = count - 1;
        } else {
            *tick = 0;
        }
        *tickF32 = *tick;
        *resDiv = (u8)(header->mDivCount - 1);
        return;
    }

    s32 span = count - 1;
    f32 rate = (f32)header->mDivCount * ((f32)span / (f32)(mode - 1));
    u32 div = (u32)((f32)step * rate / (f32)span);
    *resDiv = div;
    s32 span2 = header->mTickCount - 1;
    f32 frac = (f32)step * rate - (f32)(div * span2);
    if ((header->mFlags & 0x40) == 0) {
        *tickF32 = frac;
    } else if ((div & 1) == 0) {
        *tickF32 = frac;
    } else {
        *tickF32 = (f32)span2 - frac;
    }
    *tick = *tickF32;
}

/* 0x8009D5C0 (0x8F0): the key-index twin of ef_anim_resolve_tick: resolves the key slot, its float copy and the
 * division of position `step` in a curve `mode` steps long; `*final` is set when a ping-pong curve ends on
 * its first key. */
void ef_anim_resolve_key_index(u32 mode, const EfAnimHeader* header, u32 step, u16* tick, f32* tickF32,
                 u32* resDiv, u8* final) {
    NW4R_POINTER_ASSERT(header, 0x12A, "NW4R:Pointer Error\nheader(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(tick, 0x12B, "NW4R:Pointer Error\ntick(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(tickF32, 0x12C, "NW4R:Pointer Error\ntickF32(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(resDiv, 0x12D, "NW4R:Pointer Error\nresDiv(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(final, 0x12E, "NW4R:Pointer Error\nfinal(=%p) is not valid pointer.", "ef_animcurve.cpp");

    u32 count;
    *resDiv = 0;
    *final = 0;

    u8 flags = header->mFlags;
    u32 bit5 = flags & 0x20;

    if (bit5 == 0 && header->mDivCount <= 1) {
        if ((flags & 0x80) == 0) {
            if (step >= header->mTickCount) {
                *tick = header->mTickCount;
            } else {
                *tick = (u16)step;
            }
        } else {
            *tick = (u16)(header->mTickCount * step / mode);
        }
    } else if ((flags & 0x80) == 0) {
        count = header->mTickCount;
        if (count <= 1 || (flags & 0x40) == 0) {
            u32 div = step / count;
            if (bit5 == 0 && div >= header->mDivCount) {
                *tick = count;
                *resDiv = (u8)(header->mDivCount - 1);
            } else {
                *tick = (u16)(step - div * count);
                *resDiv = div;
            }
        } else {
            u32 div = step / (count - 1);
            *resDiv = div;
            if ((header->mFlags & 0x20) == 0 && div >= header->mDivCount) {
                if (header->mDivCount % 2 == 0) {
                    if (div == header->mDivCount && step - div * (header->mTickCount - 1) == 0) {
                        *final = 1;
                    }
                    *tick = 0;
                } else {
                    *tick = (u16)(header->mTickCount - 1);
                }
                *resDiv = (u8)(header->mDivCount - 1);
            } else if ((div & 1) == 0) {
                *tick = (u16)(step - div * (header->mTickCount - 1));
            } else {
                *tick = (u16)((header->mTickCount - 1) * (div + 1) - step);
            }
        }
    } else if (step >= mode) {
        if ((flags & 0x40) == 0 || header->mDivCount % 2 != 0) {
            *tick = header->mTickCount;
        } else {
            *tick = 0;
        }
        *resDiv = (u8)(header->mDivCount - 1);
    } else {
        count = header->mTickCount;
        if (count <= 1 || (flags & 0x40) == 0) {
            f32 rate = (f32)header->mDivCount * ((f32)count / (f32)mode);
            u32 div = (u32)((f32)step * rate / (f32)count);
            *resDiv = div;
            *tick = (f32)step * rate - (f32)(div * header->mTickCount);
        } else {
            s32 span = count - 1;
            f32 rate = (1.0f + (f32)span * (f32)header->mDivCount) / (f32)mode;
            u32 pos = (u32)((f32)step * rate);
            u32 div = pos / span;
            *resDiv = div;
            if (div >= header->mDivCount) {
                if (header->mDivCount % 2 == 0) {
                    if (step == mode - 1) {
                        *final = 1;
                    }
                    *tick = 0;
                } else {
                    *tick = (u16)(header->mTickCount - 1);
                }
                *resDiv = (u8)(header->mDivCount - 1);
            } else if ((div & 1) == 0) {
                *tick = (u16)(pos - div * (header->mTickCount - 1));
            } else {
                *tick = (u16)((header->mTickCount - 1) * (div + 1) - pos);
            }
        }
    }
    *tickF32 = (f32)*tick;
}

/* 0x8009DEB0 (0x9A4): the u8 twin of ef_anim_curve_f32: a baked curve (0xAB) is a table copy, otherwise an exact
 * key is copied (or drawn from its random byte range) and a key span is interpolated in u16.16 fixed point
 * with each channel's kernel type. */
void ef_anim_curve_u8(const u8* mCmdList, u8* target, u32 step, u16 seed, u32 mode) {
    NW4R_POINTER_ASSERT(mCmdList, 0x31C, "NW4R:Pointer Error\nmCmdList(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(target, 0x31D, "NW4R:Pointer Error\ntarget(=%p) is not valid pointer.", "ef_animcurve.cpp");

    if (mCmdList[0] == 0xAB) {
        ef_anim_copy_u8_channels(mCmdList, target, step, mode);
        return;
    }

    u32 rstride;
    u32 mask = mCmdList[3];
    const EfAnimHeader* header;
    const u8* key;
    const u8* random;
    const u8* randomTable;
    const u8* nameTable;
    f32 tickF32;
    u32 divL;
    u32 divH;
    EfAnimKeySpan span;
    u32 idx;
    u16 tick;
    u16 keyLo;
    u16 keyHi;
    bool exact;

    u8 end = ef_anim_table_hi(mask);
    u32 count = ef_anim_table_lo(mask);
    if (count == 0) {
        return;
    }

    u32 stride = (count + 0xD) & ~1;
    ef_anim_split_resource(mCmdList, &header, &key, &random, &randomTable, &nameTable);
    rstride = count * 2;
    ef_anim_resolve_tick(mode, header, step, &tick, &tickF32, &divL);
    divH = divL;

    const u8* keys = key + 4;
    ef_anim_find_bracket_keys(&idx, &exact, &keyLo, &keyHi, tick, tickF32, (const u16*)keys, stride, 0,
                ((const EfAnimKeyRange*)key)->mKeyCount - 1);

    if (exact) {
        const u8* src = ((const EfAnimCurveKey*)(keys + idx * stride))->mData.mByte;
        if (EF_ANIM_KEY_OF(src)->mFlags == 0) {
            for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
                if ((mask & bit) != 0) {
                    *target = *src++;
                }
                target++;
            }
            return;
        }

        u32 r = EF_ANIM_KEY_OF(src)->mData.mRandomIndex;
        u32 hash = ef_anim_name_hash(seed, header->mNameId, r, divL);
        const EfAnimRandomByte* range;
        if ((EF_ANIM_KEY_OF(src)->mFlags & 2) == 0) {
            range = (const EfAnimRandomByte*)(random + 4 + r * rstride);
        } else {
            range = (const EfAnimRandomByte*)(randomTable + 4 +
                                              rstride * ((hash >> 16) % *(const u16*)randomTable));
            hash = ef_anim_rand_next(hash);
        }
        for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
            if ((mask & bit) != 0) {
                u8 base = range->mBase;
                u8 scale = range->mRange;
                range++;
                s32 v = base + scale * (s16)(hash >> 16) / 32768;
                if (v < 0) {
                    v = 0;
                }
                if (v > 0xFF) {
                    v = 0xFF;
                }
                *target = v;
            }
            if ((header->mFlags & 4) == 0) {
                hash = ef_anim_rand_next(hash);
            }
            target++;
        }
        return;
    }

    ef_anim_advance_dividers(header, (const EfAnimKeyRange*)key, idx, &divL, &divH);
    u32 t = (u32)(65536.0f * (tickF32 - (f32)keyLo)) / (keyHi - keyLo);
    span.index = idx;
    span.lower = (const EfAnimCurveKey*)(keys + span.index * stride);
    const u8* srcA = span.lower->mData.mByte;
    span.upper = (const EfAnimCurveKey*)(keys + (span.index + 1) * stride);
    const u8* srcB = span.upper->mData.mByte;
    const u8* type = span.lower->mType;
    BOOL randA = EF_ANIM_KEY_OF(srcA)->mFlags != 0;
    BOOL randB = EF_ANIM_KEY_OF(srcB)->mFlags != 0;

    if (!randA && !randB) {
        for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
            if ((mask & bit) != 0) {
                *target = ef_anim_interp_u8(t, *srcA, *srcB, *type);
                srcA++;
                srcB++;
            }
            type++;
            target++;
        }
        return;
    }

    if (randA && !randB) {
        u16 rA = EF_ANIM_KEY_OF(srcA)->mData.mRandomIndex;
        u32 hashA = ef_anim_name_hash(seed, header->mNameId, rA, divL);
        const EfAnimRandomByte* rangeA;
        if ((EF_ANIM_KEY_OF(srcA)->mFlags & 2) == 0) {
            rangeA = (const EfAnimRandomByte*)(random + 4 + rA * rstride);
        } else {
            rangeA = (const EfAnimRandomByte*)(randomTable + 4 +
                                              rstride * ((hashA >> 16) % *(const u16*)randomTable));
            hashA = ef_anim_rand_next(hashA);
        }
        for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
            if ((mask & bit) != 0) {
                u8 baseA = rangeA->mBase;
                u8 scaleA = rangeA->mRange;
                rangeA++;
                s32 vA = baseA + scaleA * (s16)(hashA >> 16) / 32768;
                if (vA < 0) {
                    vA = 0;
                }
                if (vA > 0xFF) {
                    vA = 0xFF;
                }
                *target = ef_anim_interp_u8(t, vA, *srcB, *type);
                srcB++;
            }
            if ((header->mFlags & 4) == 0) {
                hashA = ef_anim_rand_next(hashA);
            }
            type++;
            target++;
        }
        return;
    }

    if (!randA && randB) {
        u16 rB = EF_ANIM_KEY_OF(srcB)->mData.mRandomIndex;
        u32 hashB = ef_anim_name_hash(seed, header->mNameId, rB, divH);
        const EfAnimRandomByte* rangeB;
        if ((EF_ANIM_KEY_OF(srcB)->mFlags & 2) == 0) {
            rangeB = (const EfAnimRandomByte*)(random + 4 + rB * rstride);
        } else {
            rangeB = (const EfAnimRandomByte*)(randomTable + 4 +
                                              rstride * ((hashB >> 16) % *(const u16*)randomTable));
            hashB = ef_anim_rand_next(hashB);
        }
        for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
            if ((mask & bit) != 0) {
                u8 baseB = rangeB->mBase;
                u8 scaleB = rangeB->mRange;
                rangeB++;
                s32 vB = baseB + scaleB * (s16)(hashB >> 16) / 32768;
                if (vB < 0) {
                    vB = 0;
                }
                if (vB > 0xFF) {
                    vB = 0xFF;
                }
                *target = ef_anim_interp_u8(t, *srcA, vB, *type);
                srcA++;
            }
            if ((header->mFlags & 4) == 0) {
                hashB = ef_anim_rand_next(hashB);
            }
            type++;
            target++;
        }
        return;
    }

    u16 rA = EF_ANIM_KEY_OF(srcA)->mData.mRandomIndex;
    u16 bit;
    u32 hashA = ef_anim_name_hash(seed, header->mNameId, rA, divL);
    const EfAnimRandomByte* rangeA;
    if ((EF_ANIM_KEY_OF(srcA)->mFlags & 2) == 0) {
        rangeA = (const EfAnimRandomByte*)(random + 4 + rA * rstride);
    } else {
        rangeA = (const EfAnimRandomByte*)(randomTable + 4 +
                                          rstride * ((hashA >> 16) % *(const u16*)randomTable));
        hashA = ef_anim_rand_next(hashA);
    }
    u32 rB = EF_ANIM_KEY_OF(srcB)->mData.mRandomIndex;
    u32 hashB = ef_anim_name_hash(seed, header->mNameId, rB, divH);
    const EfAnimRandomByte* rangeB;
    if ((EF_ANIM_KEY_OF(srcB)->mFlags & 2) == 0) {
        rangeB = (const EfAnimRandomByte*)(random + 4 + rB * rstride);
    } else {
        rangeB = (const EfAnimRandomByte*)(randomTable + 4 +
                                          rstride * ((hashB >> 16) % *(const u16*)randomTable));
        hashB = ef_anim_rand_next(hashB);
    }
    for (bit = 1; bit <= end; bit = (u16)(bit << 1)) {
        if ((mask & bit) != 0) {
            u8 baseA = rangeA->mBase;
            u8 scaleA = rangeA->mRange;
            rangeA++;
            s32 vA = baseA + scaleA * (s16)(hashA >> 16) / 32768;
            if (vA < 0) {
                vA = 0;
            }
            if (vA > 0xFF) {
                vA = 0xFF;
            }
            if ((header->mFlags & 4) == 0) {
                hashA = ef_anim_rand_next(hashA);
            }
            u8 baseB = rangeB->mBase;
            u8 scaleB = rangeB->mRange;
            rangeB++;
            s32 vB = baseB + scaleB * (s16)(hashB >> 16) / 32768;
            if (vB < 0) {
                vB = 0;
            }
            if (vB > 0xFF) {
                vB = 0xFF;
            }
            if ((header->mFlags & 4) == 0) {
                hashB = ef_anim_rand_next(hashB);
            }
            *target = ef_anim_interp_u8(t, vA, vB, *type);
        } else if ((header->mFlags & 4) == 0) {
            hashA = ef_anim_rand_next(hashA);
            hashB = ef_anim_rand_next(hashB);
        }
        type++;
        target++;
    }
}

/* 0x8009E854 - the u16.16 fixed-point `u8` interpolation kernel: `tick` is t * 65536, the result is
 * clamped to [0, 255]. */
u8 ef_anim_interp_u8(u32 tick, u8 start, u8 end, u8 type) {
    u8 s = start;
    u8 e = end;

    if (s == e) {
        return start;
    }
    switch (type & 3) {
    case 0:
        return (u8)(s + ((tick * (e - s)) >> 16));
    case 1: {
        f32 t = (f32)tick / 65536.0f;
        if (type == 1) {
            return (f32)s + t * (t * ((3.0f - 2.0f * t) * (f32)(int)(e - s)));
        } else {
            f32 c0;
            f32 c1;
            if (((type >> 2) & 1) == 0) {
                c1 = 0.0f;
            } else {
                c1 = 1.5f;
            }
            if (((type >> 3) & 1) == 0) {
                c0 = 0.0f;
            } else {
                c0 = 1.5f;
            }
            f32 r = (f32)s + t * (f32)(int)(e - s) * (c0 + (t * (t * (c0 + c1 - 2.0f)) + t * (3.0f + (-2.0f * c0 - c1))));
            if (r < 0.0f) {
                return 0;
            }
            if (r > 255.0f) {
                return 0xFF;
            }
            return r;
        }
    }
    case 2:
        return start;
    default:
        NW4R_ASSERT(0, "ef_animcurve.cpp", 0x2C7, "NW4R:Failed assertion 0");
        return 0;
    }
}

/* 0x8009EA4C - advances the two divider counters one key step (header flag bit 6 enables it; `divH` moves
 * only at the last key or with bit 5, `divL` also when the step starts at division 0). */
void ef_anim_advance_dividers(const EfAnimHeader* header, const EfAnimKeyRange* key, u32 lo, u32* divL,
                 u32* divH) {
    NW4R_POINTER_ASSERT(header, 0x301, "NW4R:Pointer Error\nheader(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(key, 0x302, "NW4R:Pointer Error\nkey(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(divL, 0x303, "NW4R:Pointer Error\ndivL(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(divH, 0x304, "NW4R:Pointer Error\ndivH(=%p) is not valid pointer.", "ef_animcurve.cpp");

    *divH = *divL;

    u8 flags = header->mFlags;
    if ((flags & 0x40) == 0) {
        return;
    }
    u32 bit5 = flags & 0x20;
    if (bit5 == 0 && header->mDivCount <= 1) {
        return;
    }
    u32 v = *divL;
    if ((v & 1) == 0 && (s32)(lo + 1) >= (s32)(key->mKeyCount - 1)) {
        if (bit5 != 0 || v < (u32)(header->mDivCount - 1)) {
            (*divH)++;
        }
    }

    u32 w = *divL;
    if ((w & 1) != 0 && lo == 0 && w != 0) {
        (*divL)++;
    }
}

/* 0x8009EEDC - one step of the curve random generator's LCG. */
u32 ef_anim_rand_next(u32 seed) {
    return seed * 0x343FD + 0x269EC3;
}

/* 0x8009EEF4 - the four-word name hash the sequence name table is keyed by. */
u32 ef_anim_name_hash(u16 a, u16 b, u16 c, u32 d) {
    EfAnimHash h;
    h.mWord = (u32)d * 0x7B929 + (u32)c * 0x371097E7 + ((u32)a * 0x3F81F635 + (u32)b * 0x30A74193) + 0x4BF53;
    h.mByte[2] ^= h.mByte[3];
    h.mByte[1] ^= h.mByte[2];
    h.mByte[0] ^= h.mByte[1];
    return h.mWord;
}

/* 0x8009EF88 - binary-searches ef_anim_key_search's u16 key table for both bracketing keys (`outLo`/`outHi`);
 * `*flag` says whether `frac` lands exactly on the found key. */
inline void ef_anim_find_bracket_keys(u32* out, bool* flag, u16* outLo, u16* outHi, s32 target, f32 frac,
                 const u16* ptrBase, u32 stride, s32 lo, s32 hi) {
    NW4R_POINTER_ASSERT(ptrBase, 0x1F1, "NW4R:Pointer Error\nptrBase(=%p) is not valid pointer.", "ef_animcurve.cpp");

    s32 mid = (lo + hi) / 2;
    bool atTarget = fabsf((f32)target - frac) < 1.1920929e-07f;

    u16 keyLo = EF_ANIM_KEY_AT(ptrBase, stride, lo);
    *outLo = keyLo;
    if (target < keyLo) {
        *out = lo;
        *flag = 1;
        return;
    }
    if (target == keyLo) {
        *out = lo;
        if (lo == hi) {
            *flag = 1;
            return;
        }
        *flag = atTarget;
        if (atTarget == 0) {
            *outHi = EF_ANIM_KEY_AT(ptrBase, stride, lo + 1);
        }
        return;
    }

    u16 keyHi = EF_ANIM_KEY_AT(ptrBase, stride, hi);
    *outHi = keyHi;
    if (keyHi <= target) {
        *out = hi;
        *flag = 1;
        return;
    }

    s32 key = EF_ANIM_KEY_AT(ptrBase, stride, mid);
    while (lo < mid) {
        if (target == key) {
            *out = mid;
            *flag = atTarget;
            if (atTarget != 0) {
                return;
            }
            *outLo = key;
            *outHi = EF_ANIM_KEY_AT(ptrBase, stride, *out + 1);
            return;
        } else if (key < target) {
            lo = mid;
            *outLo = key;
        } else {
            hi = mid;
            *outHi = key;
        }
        mid = (lo + hi) / 2;
        key = EF_ANIM_KEY_AT(ptrBase, stride, mid);
    }
    *out = lo;
    *flag = 0;
}

/* 0x8009F22C (0x608): splits a curve resource into its header, key block, random block, random table and
 * name table; each block starts where the previous one's size (from the header) ends. */
void ef_anim_split_resource(const u8* pHead, const EfAnimHeader** header, const u8** key, const u8** random,
                 const u8** randomTable, const u8** nameTable) {
    NW4R_POINTER_ASSERT(pHead, 0x70, "NW4R:Pointer Error\npHead(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(header, 0x71, "NW4R:Pointer Error\nheader(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(key, 0x72, "NW4R:Pointer Error\nkey(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(random, 0x73, "NW4R:Pointer Error\nrandom(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(randomTable, 0x74, "NW4R:Pointer Error\nrandomTable(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(nameTable, 0x75, "NW4R:Pointer Error\nnameTable(=%p) is not valid pointer.", "ef_animcurve.cpp");

    *header = (const EfAnimHeader*)pHead;
    *key = pHead + sizeof(EfAnimHeader);
    *random = *key + (*header)->mKeyBytes;
    *randomTable = *random + (*header)->mRandomBytes;
    *nameTable = *randomTable + (*header)->mRandomTableBytes;
}

/* 0x8009F834 - the low 0x100-byte table lookup. */
u8 ef_anim_table_lo(u32 index) {
    return ef_anim_table_lo_bytes[index & 0xFF];
}

/* 0x8009F848 - the high 0x100-byte table lookup. */
u8 ef_anim_table_hi(u32 index) {
    return ef_anim_table_hi_bytes[index & 0xFF];
}

/* 0x8009F85C (0x968): evaluates an f32 curve at `step` into the channels its mask selects: a baked curve
 * (0xAB) is a table copy, otherwise an exact key is copied (or drawn from its random range) and a key
 * span is interpolated with each channel's kernel type, either end possibly random. */
void ef_anim_curve_f32(const u8* mCmdList, f32* target, u32 step, u16 seed, u32 mode) {
    NW4R_POINTER_ASSERT(mCmdList, 0x418, "NW4R:Pointer Error\nmCmdList(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(target, 0x419, "NW4R:Pointer Error\ntarget(=%p) is not valid pointer.", "ef_animcurve.cpp");

    if (mCmdList[0] == 0xAB) {
        ef_anim_copy_f32_channels(mCmdList, target, step, mode);
        return;
    }

    u32 rB;
    u32 rstride;
    u32 mask = mCmdList[3];
    const EfAnimHeader* header;
    const u8* key;
    const u8* random;
    const u8* randomTable;
    const u8* nameTable;
    f32 tickF32;
    u32 divL;
    u32 divH;
    EfAnimKeySpan span;
    u32 idx;
    u16 tick;
    u16 keyLo;
    u16 keyHi;
    bool exact;

    ef_anim_split_resource(mCmdList, &header, &key, &random, &randomTable, &nameTable);
    ef_anim_resolve_tick(mode, header, step, &tick, &tickF32, &divL);
    divH = divL;

    u8 end = ef_anim_table_hi(mask);
    u8 count = ef_anim_table_lo(mask);
    if (count == 0) {
        return;
    }

    u32 stride = count * 4 + 0xC;
    rstride = count * 8;
    const u8* keys = key + 4;
    ef_anim_find_bracket_keys(&idx, &exact, &keyLo, &keyHi, tick, tickF32, (const u16*)keys, stride, 0,
                ((const EfAnimKeyRange*)key)->mKeyCount - 1);

    if (exact) {
        const f32* src = ((const EfAnimCurveKey*)(keys + idx * stride))->mData.mValue;
        if (EF_ANIM_KEY_OF(src)->mFlags == 0) {
            for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
                if ((mask & bit) != 0) {
                    *target = *src++;
                }
                target++;
            }
            return;
        }

        u16 r = EF_ANIM_KEY_OF(src)->mData.mRandomIndex;
        u32 hash = ef_anim_name_hash(seed, header->mNameId, r, divL);
        const EfAnimRandomRange* range;
        if ((EF_ANIM_KEY_OF(src)->mFlags & 2) == 0) {
            range = (const EfAnimRandomRange*)(random + 4 + r * rstride);
        } else {
            range = (const EfAnimRandomRange*)(randomTable + 4 +
                                               rstride * ((hash >> 16) % *(const u16*)randomTable));
            hash = ef_anim_rand_next(hash);
        }
        for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
            if ((mask & bit) != 0) {
                f32 scale;
                f32 base = range->mBase;
                scale = range->mRange;
                range++;
                *target = base + scale * (f32)(hash >> 16);
                if ((header->mFlags & 4) == 0) {
                    hash = ef_anim_rand_next(hash);
                }
            }
            target++;
        }
        return;
    }

    ef_anim_advance_dividers(header, (const EfAnimKeyRange*)key, idx, &divL, &divH);
    f32 t = tickF32 - (f32)keyLo;
    t /= (f32)(keyHi - keyLo);
    span.index = idx;
    span.lower = (const EfAnimCurveKey*)(keys + span.index * stride);
    const f32* srcA = span.lower->mData.mValue;
    span.upper = (const EfAnimCurveKey*)(keys + (span.index + 1) * stride);
    const f32* srcB = span.upper->mData.mValue;
    const u8* type = span.lower->mType;
    BOOL randA = EF_ANIM_KEY_OF(srcA)->mFlags != 0;
    BOOL randB = EF_ANIM_KEY_OF(srcB)->mFlags != 0;

    if (!randA && !randB) {
        for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
            if ((mask & bit) != 0) {
                *target = ef_anim_interp_f32(t, *srcA, *srcB, *type);
                srcA++;
                srcB++;
            }
            type++;
            target++;
        }
        return;
    }

    if (randA && !randB) {
        u32 r = EF_ANIM_KEY_OF(srcA)->mData.mRandomIndex;
        u32 hash = ef_anim_name_hash(seed, header->mNameId, r, divL);
        const EfAnimRandomRange* range;
        if ((EF_ANIM_KEY_OF(srcA)->mFlags & 2) == 0) {
            range = (const EfAnimRandomRange*)(random + 4 + r * rstride);
        } else {
            range = (const EfAnimRandomRange*)(randomTable + 4 +
                                               rstride * ((hash >> 16) % *(const u16*)randomTable));
            hash = ef_anim_rand_next(hash);
        }
        for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
            if ((mask & bit) != 0) {
                f32 scale;
                f32 base = range->mBase;
                scale = range->mRange;
                range++;
                f32 a = base + scale * (f32)(hash >> 16);
                if ((header->mFlags & 4) == 0) {
                    hash = ef_anim_rand_next(hash);
                }
                *target = ef_anim_interp_f32(t, a, *srcB, *type);
                srcB++;
            }
            type++;
            target++;
        }
        return;
    }

    if (!randA && randB) {
        u32 r = EF_ANIM_KEY_OF(srcB)->mData.mRandomIndex;
        u32 hash = ef_anim_name_hash(seed, header->mNameId, r, divH);
        const EfAnimRandomRange* range;
        if ((EF_ANIM_KEY_OF(srcB)->mFlags & 2) == 0) {
            range = (const EfAnimRandomRange*)(random + 4 + r * rstride);
        } else {
            range = (const EfAnimRandomRange*)(randomTable + 4 +
                                               rstride * ((hash >> 16) % *(const u16*)randomTable));
            hash = ef_anim_rand_next(hash);
        }
        for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
            if ((mask & bit) != 0) {
                f32 scale;
                f32 base = range->mBase;
                scale = range->mRange;
                range++;
                f32 b = base + scale * (f32)(hash >> 16);
                if ((header->mFlags & 4) == 0) {
                    hash = ef_anim_rand_next(hash);
                }
                *target = ef_anim_interp_f32(t, *srcA, b, *type);
                srcA++;
            }
            type++;
            target++;
        }
        return;
    }

    u32 rA = EF_ANIM_KEY_OF(srcA)->mData.mRandomIndex;
    u32 hashA = ef_anim_name_hash(seed, header->mNameId, rA, divL);
    const EfAnimRandomRange* rangeA;
    if ((EF_ANIM_KEY_OF(srcA)->mFlags & 2) == 0) {
        rangeA = (const EfAnimRandomRange*)(random + 4 + rA * rstride);
    } else {
        rangeA = (const EfAnimRandomRange*)(randomTable + 4 +
                                            rstride * ((hashA >> 16) % *(const u16*)randomTable));
        hashA = ef_anim_rand_next(hashA);
    }
    rB = EF_ANIM_KEY_OF(srcB)->mData.mRandomIndex;
    u32 hashB = ef_anim_name_hash(seed, header->mNameId, rB, divH);
    const EfAnimRandomRange* rangeB;
    if ((EF_ANIM_KEY_OF(srcB)->mFlags & 2) == 0) {
        rangeB = (const EfAnimRandomRange*)(random + 4 + rB * rstride);
    } else {
        rangeB = (const EfAnimRandomRange*)(randomTable + 4 +
                                            rstride * ((hashB >> 16) % *(const u16*)randomTable));
        hashB = ef_anim_rand_next(hashB);
    }
    for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
        if ((mask & bit) != 0) {
            f32 scaleA;
            f32 baseA = rangeA->mBase;
            scaleA = rangeA->mRange;
            rangeA++;
            f32 a = baseA + scaleA * (f32)(hashA >> 16);
            if ((header->mFlags & 4) == 0) {
                hashA = ef_anim_rand_next(hashA);
            }
            f32 scaleB;
            f32 baseB = rangeB->mBase;
            scaleB = rangeB->mRange;
            rangeB++;
            f32 b = baseB + scaleB * (f32)(hashB >> 16);
            if ((header->mFlags & 4) == 0) {
                hashB = ef_anim_rand_next(hashB);
            }
            *target = ef_anim_interp_f32(t, a, b, *type);
        }
        type++;
        target++;
    }
}

/* 0x800A01C4 - the f32 interpolation kernel: curve type `type` (bits 0-1) between `a` and `b` at
 * `t` in [0, 1].  Type 1's two inner control terms are switched by bits 2 and 3. */
f32 ef_anim_interp_f32(f32 t, f32 a, f32 b, u8 type) {
    if (a == b) {
        return a;
    }
    switch (type & 3) {
    case 0:
        return a + t * (b - a);
    case 1:
        if (type == 1) {
            f32 w = 3.0f - 2.0f * t;
            return a + t * (t * (w * (b - a)));
        } else {
            f32 c0 = ((type >> 3) & 1) == 0 ? 0.0f : 1.5f;
            f32 c1 = ((type >> 2) & 1) == 0 ? 0.0f : 1.5f;
            return a + t * (b - a) * (c0 + (t * (t * (c0 + c1 - 2.0f)) + t * (3.0f + (-2.0f * c0 - c1))));
        }
    case 2:
        return a;
    default:
        NW4R_ASSERT(0, "ef_animcurve.cpp", 0x2F9, "NW4R:Failed assertion 0");
        return 0.0f;
    }
}

/* 0x800A02F8 (0xA0C): the signed twin of ef_anim_curve_f32: a random record carries a sign byte after its
 * pairs, and a set byte negates the drawn values on a coin flip of the hash. */
void ef_anim_curve_rotate(const u8* mCmdList, f32* target, u32 step, u16 seed, u32 mode) {
    NW4R_POINTER_ASSERT(mCmdList, 0x51A, "NW4R:Pointer Error\nmCmdList(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(target, 0x51B, "NW4R:Pointer Error\ntarget(=%p) is not valid pointer.", "ef_animcurve.cpp");

    u32 rstride;
    u32 mask = mCmdList[3];
    const EfAnimHeader* header;
    const u8* key;
    const u8* random;
    const u8* randomTable;
    const u8* nameTable;
    f32 tickF32;
    u32 divL;
    u32 divH;
    EfAnimKeySpan span;
    u32 idx;
    u16 tick;
    u16 keyLo;
    u16 keyHi;
    bool exact;

    ef_anim_split_resource(mCmdList, &header, &key, &random, &randomTable, &nameTable);
    ef_anim_resolve_tick(mode, header, step, &tick, &tickF32, &divL);
    divH = divL;

    u8 end = ef_anim_table_hi(mask);
    u8 count = ef_anim_table_lo(mask);
    if (count == 0) {
        return;
    }

    u32 stride = count * 4 + 0xC;
    u32 pairBytes = count * 8;
    rstride = pairBytes + 4;
    const u8* keys = key + 4;
    ef_anim_find_bracket_keys(&idx, &exact, &keyLo, &keyHi, tick, tickF32, (const u16*)keys, stride, 0,
                ((const EfAnimKeyRange*)key)->mKeyCount - 1);

    if (exact) {
        const f32* src = ((const EfAnimCurveKey*)(keys + idx * stride))->mData.mValue;
        if (EF_ANIM_KEY_OF(src)->mFlags == 0) {
            for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
                if ((mask & bit) != 0) {
                    *target = *src++;
                }
                target++;
            }
            return;
        }

        u32 r = *(const u16*)src;
        u32 hash = ef_anim_name_hash(seed, header->mNameId, r, divL);
        const EfAnimRandomRange* range;
        if ((EF_ANIM_KEY_OF(src)->mFlags & 2) == 0) {
            range = (const EfAnimRandomRange*)(random + 4 + r * rstride);
        } else {
            range = (const EfAnimRandomRange*)(randomTable + 4 +
                                               rstride * ((hash >> 16) % *(const u16*)randomTable));
            hash = ef_anim_rand_next(hash);
        }
        BOOL negate = FALSE;
        const u8* sign = (const u8*)range + pairBytes;
        if (*sign != 0) {
            if ((hash & 0x10000) == 0) {
                negate = TRUE;
            }
            hash = ef_anim_rand_next(hash);
        }
        for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
            if ((mask & bit) != 0) {
                f32 scale;
                f32 base = range->mBase;
                scale = range->mRange;
                range++;
                f32 v = base + scale * (f32)(hash >> 16);
                if (negate) {
                    v = -v;
                }
                *target = v;
            }
            target++;
            if ((header->mFlags & 4) == 0) {
                hash = ef_anim_rand_next(hash);
            }
        }
        return;
    }

    ef_anim_advance_dividers(header, (const EfAnimKeyRange*)key, idx, &divL, &divH);
    f32 t = tickF32 - (f32)keyLo;
    t /= (f32)(keyHi - keyLo);
    span.index = idx;
    span.lower = (const EfAnimCurveKey*)(keys + span.index * stride);
    const f32* srcA = span.lower->mData.mValue;
    span.upper = (const EfAnimCurveKey*)(keys + (span.index + 1) * stride);
    const f32* srcB = span.upper->mData.mValue;
    const u8* type = span.lower->mType;
    BOOL randA = EF_ANIM_KEY_OF(srcA)->mFlags != 0;
    BOOL randB = EF_ANIM_KEY_OF(srcB)->mFlags != 0;

    if (!randA && !randB) {
        for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
            if ((mask & bit) != 0) {
                *target = ef_anim_interp_f32(t, *srcA, *srcB, *type);
                srcA++;
                srcB++;
            }
            type++;
            target++;
        }
        return;
    }

    if (randA && !randB) {
        u16 rA = *(const u16*)srcA;
        u32 hashA = ef_anim_name_hash(seed, header->mNameId, rA, divL);
        const EfAnimRandomRange* rangeA;
        if ((EF_ANIM_KEY_OF(srcA)->mFlags & 2) == 0) {
            rangeA = (const EfAnimRandomRange*)(random + 4 + rA * rstride);
        } else {
            rangeA = (const EfAnimRandomRange*)(randomTable + 4 +
                                               rstride * ((hashA >> 16) % *(const u16*)randomTable));
            hashA = ef_anim_rand_next(hashA);
        }
        BOOL negateA = FALSE;
        const u8* signA = (const u8*)rangeA + pairBytes;
        if (*signA != 0) {
            if ((hashA & 0x10000) == 0) {
                negateA = TRUE;
            }
            hashA = ef_anim_rand_next(hashA);
        }
        for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
            if ((mask & bit) != 0) {
                f32 scaleA;
                f32 baseA = rangeA->mBase;
                scaleA = rangeA->mRange;
                rangeA++;
                f32 vA = baseA + scaleA * (f32)(hashA >> 16);
                if (negateA) {
                    vA = -vA;
                }
                *target = ef_anim_interp_f32(t, vA, *srcB, *type);
                srcB++;
            }
            type++;
            target++;
            if ((header->mFlags & 4) == 0) {
                hashA = ef_anim_rand_next(hashA);
            }
        }
        return;
    }

    if (!randA && randB) {
        u16 rB = *(const u16*)srcB;
        u32 hashB = ef_anim_name_hash(seed, header->mNameId, rB, divH);
        const EfAnimRandomRange* rangeB;
        if ((EF_ANIM_KEY_OF(srcB)->mFlags & 2) == 0) {
            rangeB = (const EfAnimRandomRange*)(random + 4 + rB * rstride);
        } else {
            rangeB = (const EfAnimRandomRange*)(randomTable + 4 +
                                               rstride * ((hashB >> 16) % *(const u16*)randomTable));
            hashB = ef_anim_rand_next(hashB);
        }
        BOOL negateB = FALSE;
        const u8* signB = (const u8*)rangeB + pairBytes;
        if (*signB != 0) {
            if ((hashB & 0x10000) == 0) {
                negateB = TRUE;
            }
            hashB = ef_anim_rand_next(hashB);
        }
        for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
            if ((mask & bit) != 0) {
                f32 scaleB;
                f32 baseB = rangeB->mBase;
                scaleB = rangeB->mRange;
                rangeB++;
                f32 vB = baseB + scaleB * (f32)(hashB >> 16);
                if (negateB) {
                    vB = -vB;
                }
                *target = ef_anim_interp_f32(t, *srcA, vB, *type);
                srcA++;
            }
            type++;
            target++;
            if ((header->mFlags & 4) == 0) {
                hashB = ef_anim_rand_next(hashB);
            }
        }
        return;
    }

    u16 rA = *(const u16*)srcA;
    u32 hashA = ef_anim_name_hash(seed, header->mNameId, rA, divL);
    const EfAnimRandomRange* rangeA;
    if ((EF_ANIM_KEY_OF(srcA)->mFlags & 2) == 0) {
        rangeA = (const EfAnimRandomRange*)(random + 4 + rA * rstride);
    } else {
        rangeA = (const EfAnimRandomRange*)(randomTable + 4 +
                                           rstride * ((hashA >> 16) % *(const u16*)randomTable));
        hashA = ef_anim_rand_next(hashA);
    }
    u16 rB = *(const u16*)srcB;
    u32 hashB = ef_anim_name_hash(seed, header->mNameId, rB, divH);
    const EfAnimRandomRange* rangeB;
    if ((EF_ANIM_KEY_OF(srcB)->mFlags & 2) == 0) {
        rangeB = (const EfAnimRandomRange*)(random + 4 + rB * rstride);
    } else {
        rangeB = (const EfAnimRandomRange*)(randomTable + 4 +
                                           rstride * ((hashB >> 16) % *(const u16*)randomTable));
        hashB = ef_anim_rand_next(hashB);
    }
    BOOL negateA = FALSE;
    const u8* signA = (const u8*)rangeA + pairBytes;
    if (*signA != 0) {
        if ((hashA & 0x10000) == 0) {
            negateA = TRUE;
        }
        hashA = ef_anim_rand_next(hashA);
    }
    BOOL negateB = FALSE;
    const u8* signB = (const u8*)rangeB + pairBytes;
    if (*signB != 0) {
        if ((hashB & 0x10000) == 0) {
            negateB = TRUE;
        }
        hashB = ef_anim_rand_next(hashB);
    }
    for (u16 bit = 1; bit <= end; bit = (u16)(bit << 1)) {
        if ((mask & bit) != 0) {
            f32 scaleA;
            f32 baseA = rangeA->mBase;
            scaleA = rangeA->mRange;
            rangeA++;
            f32 vA = baseA + scaleA * (f32)(hashA >> 16);
            if (negateA) {
                vA = -vA;
            }
            f32 scaleB;
            f32 baseB = rangeB->mBase;
            scaleB = rangeB->mRange;
            rangeB++;
            f32 vB = baseB + scaleB * (f32)(hashB >> 16);
            if (negateB) {
                vB = -vB;
            }
            *target = ef_anim_interp_f32(t, vA, vB, *type);
        }
        type++;
        target++;
        if ((header->mFlags & 4) == 0) {
            hashA = ef_anim_rand_next(hashA);
            hashB = ef_anim_rand_next(hashB);
        }
    }
}

/* 0x800A0D04 (0x58C): evaluates a pattern curve ('h'/'l'/'p' channel) at `step`: finds the key, resolves a
 * random key through the seed hash, writes the key's name word to the particle's channel and records the
 * key's value and type bits. */
void ef_anim_curve_texture(const u8* mCmdList, EfAnimParticle* pp, u32 step, u16 seed, u32 mode,
                 const u8** nameTableOut, u32** target, EfAnimDivider* divider) {
    NW4R_POINTER_ASSERT(mCmdList, 0x669, "NW4R:Pointer Error\nmCmdList(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(pp, 0x66A, "NW4R:Pointer Error\npp(=%p) is not valid pointer.", "ef_animcurve.cpp");

    const EfAnimHeader* header;
    const u8* key;
    const u8* random;
    const u8* randomTable;
    const u8* nameTable;
    f32 tickF32;
    u32 resDiv;
    s32 idx;
    EfAnimKey k;
    u16 tick;
    u8 final;
    u32 ch;
    u32* channel;

    ef_anim_split_resource(mCmdList, &header, &key, &random, &randomTable, &nameTable);
    ef_anim_resolve_key_index(mode, header, step, &tick, &tickF32, &resDiv, &final);

    switch (header->mTarget) {
    case 'h':
        channel = &pp->mChannel[0];
        ch = 0;
        break;
    case 'l':
        channel = &pp->mChannel[1];
        ch = 1;
        break;
    case 'p':
        channel = &pp->mChannel[2];
        ch = 2;
        break;
    default:
        return;
    }

    const EfAnimKeyEntry* entries = ((const EfAnimKeyBlock*)key)->mEntry;
    ef_anim_key_search(&idx, tick, &entries->mTick, sizeof(EfAnimKeyEntry), 0,
                ((const EfAnimKeyBlock*)key)->mCount - 1, 0);
    divider->mKeyCount = ((const EfAnimKeyBlock*)key)->mCount - 1;

    const EfAnimKeyEntry* entry = &entries[idx];
    if (entry->mFlags == 0) {
        ef_anim_key_copy(&k, &entry->mValue.mKey);
    } else {
        u32 r = entry->mValue.mRandomIndex;
        u32 hash = ef_anim_name_hash(seed, header->mNameId, r, resDiv);
        if ((entry->mFlags & 2) == 0) {
            const EfAnimRandomEntry* re = &((const EfAnimRandomBlock*)random)->mEntry[r];
            ef_anim_key_copy(&k, &re->mKey);
            switch (re->mMode) {
            case 1:
                k.mType = (k.mType & 2) | ((hash >> 16) & 1);
                break;
            case 2:
                k.mType = (k.mType & 1) | ((hash >> 16) & 2);
                break;
            case 3:
                k.mType = (hash >> 16) & 3;
                break;
            }
        } else {
            const EfAnimRandomTable* table = (const EfAnimRandomTable*)randomTable;
            ef_anim_key_copy(&k, &table->mKey[(hash >> 16) % table->mCount]);
        }
    }

    *channel = ((const EfAnimNameTable*)nameTable)->mName[k.mTick];
    NW4R_POINTER_ASSERT(channel, 0x6DC, "NW4R:Pointer Error\ntarget(=%p) is not valid pointer.", "ef_animcurve.cpp");

    pp->mKeyValueBits &= (u16)~(0xF << (ch * 4));
    pp->mKeyValueBits |= (u16)((k.mValue & 0xF) << (ch * 4));
    pp->mKeyTypeBits &= (u8)~(3 << (ch * 2));
    pp->mKeyTypeBits |= (u8)((k.mType & 3) << (ch * 2));

    *target = channel;
    *nameTableOut = nameTable;
    divider->mSlotBase = k.mTick;
    divider->mType = k.mType;
    divider->mChannel = ch;
}

/* 0x800A1290 - copies a 4-byte key record (u8, u8, u16). */
void ef_anim_key_copy(EfAnimKey* dst, const EfAnimKey* src) {
    dst->mValue = src->mValue;
    dst->mType = src->mType;
    dst->mTick = src->mTick;
}

/* 0x800A12AC - binary-searches a table of u16 keys (stride `stride` u16s) for `target` and return the
 * lower bracketing index in `*out`.  `flag` decides which side an exact hit narrows. */
inline void ef_anim_key_search(s32* out, s32 target, const u16* ptrBase, u32 stride, s32 lo, s32 hi, int flag) {
    NW4R_POINTER_ASSERT(ptrBase, 0x24C, "NW4R:Pointer Error\nptrBase(=%p) is not valid pointer.", "ef_animcurve.cpp");

    s32 mid = (lo + hi) / 2;

    if (target < EF_ANIM_KEY_AT(ptrBase, stride, lo) || (target == EF_ANIM_KEY_AT(ptrBase, stride, lo) && flag != 0)) {
        *out = lo;
        return;
    }
    if (EF_ANIM_KEY_AT(ptrBase, stride, hi) < target || (target == EF_ANIM_KEY_AT(ptrBase, stride, hi) && flag == 0)) {
        *out = hi;
        return;
    }
    s32 key = EF_ANIM_KEY_AT(ptrBase, stride, mid);
    while (lo < mid) {
        if (target == key) {
            if (flag != 0) {
                hi = mid;
            } else {
                lo = mid;
            }
        } else if (key < target) {
            lo = mid;
        } else {
            hi = mid;
        }
        mid = (lo + hi) / 2;
        key = EF_ANIM_KEY_AT(ptrBase, stride, mid);
    }
    *out = lo;
}

/* 0x800A14A4 - latches the one-shot flag and, the first time, folds the key type of `arg`'s channel into
 * the particle's key-type bit pairs. */
#pragma push
#pragma optimization_level 1
void ef_anim_latch_tex_type(EfAnimParticle* self, const EfAnimDivider* arg) {
    if (self->mLatched == 0) {
        u8 b = (u8)(self->mKeyTypeBits &= (u8)~(3 << (arg->mChannel * 2)));
        b |= (u8)((arg->mType & 3) << (arg->mChannel * 2));
        self->mKeyTypeBits = b;
    }
    self->mLatched = 1;
}
#pragma pop

/* 0x800A1504 - resolves a key's slot (`mPhase` folded into the divider's range) and returns the table word
 * at slot + 1 through `target`; ramp flag bit 2 picks calling the ramp helper or wrapping at the last key. */
void ef_anim_tex_ramp(EfAnimParticle* self, const EfAnimDivider* divider, const EfAnimRamp* ramp,
                 struct EfPmManager* manager, const EfAnimNameTable* nameTable, u32* target) {
    s32 span = ramp->mEnd - ramp->mStart;
    u16 idx = (u16)(divider->mSlotBase + self->mPhase % span);
    idx += ramp->mStart;

    if ((ramp->mFlags & 4) != 0) {
        if (idx == divider->mKeyCount - 1) {
            ef_pm_retire_particle(manager, (struct EfPmParticle*)self);
        }
    } else if (idx >= divider->mKeyCount - 1) {
        idx -= (u16)(divider->mKeyCount - 1);
    }

    *target = nameTable->mName[idx];
    NW4R_POINTER_ASSERT(target, 0x70D, "NW4R:Pointer Error\ntarget(=%p) is not valid pointer.", "ef_animcurve.cpp");
}

/* 0x800A16C4 (0x5E4): fires one child-creation key: resolves its payload (inline, or drawn from the random
 * table through the seed hash) and queues the named resource's creation on the particle's effect system;
 * the setting's kind picks the queue entry type. */
void ef_anim_fire_child_key(const EfAnimChildKey* ptrFixed, u16 seed, const EfAnimHeader* header,
                 const EfAnimNameTable* nameTable, const EfAnimChildTable* randomTable, EfAnimParticle* pp,
                 u32 div) {
    NW4R_POINTER_ASSERT(ptrFixed, 0x71E, "NW4R:Pointer Error\nptrFixed(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(header, 0x71F, "NW4R:Pointer Error\nheader(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(nameTable, 0x720, "NW4R:Pointer Error\nnameTable(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(randomTable, 0x721, "NW4R:Pointer Error\nrandomTable(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(pp, 0x722, "NW4R:Pointer Error\npp(=%p) is not valid pointer.", "ef_animcurve.cpp");

    const EfAnimChildSetting* setting;
    if (ptrFixed->mFlags == 0) {
        setting = &ptrFixed->mData.mSetting;
    } else {
        u32 hash = ef_anim_name_hash(seed, header->mNameId, ptrFixed->mData.mRandomIndex, div);
        if ((ptrFixed->mFlags & 2) == 0) {
            NW4R_ASSERT(0, "ef_animcurve.cpp", 0x744, "NW4R:Failed assertion 0");
        } else {
            if (randomTable->mCount == 0) {
                return;
            }
            setting = &randomTable->mEntry[(hash >> 16) % randomTable->mCount];
        }
    }

    EffectHandle* resource = (EffectHandle*)nameTable->mName[setting->mNameIndex];
    if (resource == 0) {
        return;
    }
    if (setting->mSetting.mArg4 == 0) {
        ef_creation_queue_add_type0(&pp->mManager->mManagerEM->mManagerEF->mManagerES->mCreationQueue,
                                    &setting->mSetting, (EffectManager*)pp, resource, pp->mLife, 0, 0);
    } else {
        ef_creation_queue_add_type1(&pp->mManager->mManagerEM->mManagerEF->mManagerES->mCreationQueue,
                                    &setting->mSetting, (EffectManager*)pp, resource, pp->mLife, 0, 0);
    }
}

/* 0x800A1CA8 (0x85C): fires every child-creation key the curve passes between `step` and `step + 1`: within
 * one division the keys between the two ticks, otherwise the rest of the first division, every key of
 * the divisions in between and the start of the last one; a ping-pong curve (flag bit 6) walks the odd
 * divisions backwards and skips the turning keys. */
void ef_anim_curve_child(const u8* mCmdList, EfAnimParticle* pp, u32 step, u16 seed, u32 mode) {
    NW4R_POINTER_ASSERT(mCmdList, 0x768, "NW4R:Pointer Error\nmCmdList(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(pp, 0x769, "NW4R:Pointer Error\npp(=%p) is not valid pointer.", "ef_animcurve.cpp");

    const EfAnimHeader* header;
    const u8* key;
    const u8* random;
    const u8* randomTable;
    const u8* nameTable;
    f32 tickF32;
    u32 divA;
    u32 divB;
    s32 idx;
    u16 tickA;
    u16 tickB;
    u8 finalA;
    u8 finalB;
    const EfAnimChildKey* entry;

    ef_anim_split_resource(mCmdList, &header, &key, &random, &randomTable, &nameTable);
    ef_anim_resolve_key_index(mode, header, step, &tickA, &tickF32, &divA, &finalA);
    ef_anim_resolve_key_index(mode, header, step + 1, &tickB, &tickF32, &divB, &finalB);

    const EfAnimChildKey* keys = ((const EfAnimChildKeyBlock*)key)->mEntry;
    u32 div;
    if (divA == divB) {
        if (tickA == tickB) {
            if (finalA == 0) {
                return;
            }
            divB = divA + 1;
            tickB = 1;
        }
        if (tickA < tickB) {
            ef_anim_key_search(&idx, tickA, &keys->mTick, sizeof(EfAnimChildKey), 0,
                        ((const EfAnimChildKeyBlock*)key)->mCount - 1, 1);
            for (entry = &keys[idx]; idx < ((const EfAnimChildKeyBlock*)key)->mCount; entry++, idx++) {
                if (entry->mTick >= tickA) {
                    if (tickB <= entry->mTick) {
                        return;
                    }
                    EF_ANIM_FIRE(entry);
                }
            }
        } else {
            ef_anim_key_search(&idx, tickA, &keys->mTick, sizeof(EfAnimChildKey), 0,
                        ((const EfAnimChildKeyBlock*)key)->mCount - 1, 0);
            for (entry = &keys[idx]; idx >= 0; entry--, idx--) {
                if (tickA >= entry->mTick) {
                    if (entry->mTick <= tickB) {
                        return;
                    }
                    EF_ANIM_FIRE(entry);
                }
            }
        }
        return;
    }

    NW4R_ASSERT(divA < divB, "ef_animcurve.cpp", 0x7D7, "NW4R:Failed assertion div < nextDiv");

    if ((header->mFlags & 0x40) != 0) {
        if ((divA & 1) == 0) {
            ef_anim_key_search(&idx, tickA, &keys->mTick, sizeof(EfAnimChildKey), 0,
                        ((const EfAnimChildKeyBlock*)key)->mCount - 1, 1);
            for (entry = &keys[idx]; idx < ((const EfAnimChildKeyBlock*)key)->mCount; entry++, idx++) {
                if (entry->mTick >= tickA) {
                    if (entry->mTick == header->mTickCount - 1) {
                        break;
                    }
                    EF_ANIM_FIRE(entry);
                }
            }
        } else {
            ef_anim_key_search(&idx, tickA, &keys->mTick, sizeof(EfAnimChildKey), 0,
                        ((const EfAnimChildKeyBlock*)key)->mCount - 1, 0);
            for (entry = &keys[idx]; idx >= 0; entry--, idx--) {
                if (tickA >= entry->mTick) {
                    if (entry->mTick == 0) {
                        break;
                    }
                    EF_ANIM_FIRE(entry);
                }
            }
        }

        for (div = divA + 1; div < divB; div++) {
            if ((divA & 1) == 0) {
                idx = 0;
                for (entry = keys; idx < ((const EfAnimChildKeyBlock*)key)->mCount; entry++, idx++) {
                    if (entry->mTick == header->mTickCount - 1) {
                        break;
                    }
                    EF_ANIM_FIRE(entry);
                }
            } else {
                idx = ((const EfAnimChildKeyBlock*)key)->mCount - 1;
                for (entry = &keys[idx]; idx >= 0; entry--, idx--) {
                    if (entry->mTick == 0) {
                        break;
                    }
                    EF_ANIM_FIRE(entry);
                }
            }
        }

        if ((divB & 1) == 0) {
            idx = 0;
            for (entry = keys; idx < ((const EfAnimChildKeyBlock*)key)->mCount; entry++, idx++) {
                if (tickB <= entry->mTick) {
                    return;
                }
                EF_ANIM_FIRE(entry);
            }
        } else {
            idx = ((const EfAnimChildKeyBlock*)key)->mCount - 1;
            for (entry = &keys[idx]; idx >= 0; entry--, idx--) {
                if (tickB >= entry->mTick) {
                    return;
                }
                EF_ANIM_FIRE(entry);
            }
        }
        return;
    }

    ef_anim_key_search(&idx, tickA, &keys->mTick, sizeof(EfAnimChildKey), 0,
                ((const EfAnimChildKeyBlock*)key)->mCount - 1, 1);
    for (entry = &keys[idx]; idx < ((const EfAnimChildKeyBlock*)key)->mCount; entry++, idx++) {
        if (entry->mTick >= tickA) {
            EF_ANIM_FIRE(entry);
        }
    }
    for (div = divA + 1; div < divB; div++) {
        idx = 0;
        for (entry = keys; idx < ((const EfAnimChildKeyBlock*)key)->mCount; entry++, idx++) {
            EF_ANIM_FIRE(entry);
        }
    }
    idx = 0;
    for (entry = keys; idx < ((const EfAnimChildKeyBlock*)key)->mCount; entry++, idx++) {
        if (tickB <= entry->mTick) {
            return;
        }
        EF_ANIM_FIRE(entry);
    }
}

/* 0x800A2504 - copies the `u8` channels the key's mask selects out of one key record. */
void ef_anim_copy_u8_channels(const u8* mCmdList, u8* target, u32 step, u32 mode) {
    NW4R_POINTER_ASSERT(mCmdList, 0x92C, "NW4R:Pointer Error\nmCmdList(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(target, 0x92D, "NW4R:Pointer Error\ntarget(=%p) is not valid pointer.", "ef_animcurve.cpp");

    u8 mask = mCmdList[3];
    u8 end = ef_anim_table_hi(mask);
    u32 count = ef_anim_table_lo(mask);

    if (count != 0) {
        const EfAnimHeader* header;
        const u8* key;
        const u8* random;
        const u8* randomTable;
        const u8* nameTable;
        u16 idx;

        ef_anim_split_resource(mCmdList, &header, &key, &random, &randomTable, &nameTable);
        ef_anim_key_tick(header, step, &idx, mode);

        const u8* src = (const u8*)key + count * idx;
        u16 bit;
        for (bit = 1; bit <= end; bit = (u16)(bit << 1)) {
            if ((mask & bit) != 0) {
                *target = *src++;
            }
            target++;
        }
    }
}

/* 0x800A27B4 - the same tick resolution as ef_anim_resolve_tick without the divisor/fraction outputs: the
 * `mode` argument is the curve's step count and the only result is the key tick. */
void ef_anim_key_tick(const EfAnimHeader* header, u32 step, u16* tick, u32 mode) {
    NW4R_POINTER_ASSERT(header, 0x8AB, "NW4R:Pointer Error\nheader(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(tick, 0x8AC, "NW4R:Pointer Error\ntick(=%p) is not valid pointer.", "ef_animcurve.cpp");

    u16 count = header->mTickCount;
    if (count <= 1) {
        *tick = 0;
        return;
    }

    u8 flags = header->mFlags;
    u32 bit5 = flags & 0x20;
    if (bit5 == 0 && header->mDivCount <= 1) {
        if ((flags & 0x80) == 0) {
            if (step >= count - 1) {
                *tick = count - 1;
                return;
            }
            *tick = step;
            return;
        }
        if (mode == 1) {
            *tick = count - 1;
            return;
        }
        s32 last = count - 1;
        f32 t = (f32)step * ((f32)last / (f32)(mode - 1));
        if (t > (f32)last) {
            t = (f32)last;
        }
        *tick = t;
        return;
    }

    if ((flags & 0x80) == 0) {
        u32 span = count - 1;
        u32 div = step / span;
        if ((flags & 0x40) == 0) {
            if (bit5 == 0 && div >= header->mDivCount) {
                *tick = span;
                return;
            }
            *tick = step - div * span;
            return;
        }
        if (bit5 == 0 && div >= header->mDivCount) {
            if (header->mDivCount % 2 == 0) {
                *tick = 0;
                return;
            }
            *tick = span;
            return;
        }
        if ((div & 1) == 0) {
            *tick = step - div * span;
            return;
        }
        *tick = span * (div + 1) - step;
        return;
    }

    u32 last = mode - 1;
    if (step >= last) {
        if ((flags & 0x40) == 0 || header->mDivCount % 2 != 0) {
            *tick = count - 1;
            return;
        }
        *tick = 0;
        return;
    }

    s32 span = count - 1;
    f32 rate = (f32)header->mDivCount * ((f32)span / (f32)last);
    u32 div = (u32)((f32)step * rate / (f32)span);
    f32 frac = (f32)step * rate - (f32)(div * span);
    if ((flags & 0x40) == 0) {
        *tick = frac;
        return;
    }
    if ((div & 1) == 0) {
        *tick = frac;
        return;
    }
    *tick = (f32)span - frac;
}

/* 0x800A2CF0 - the f32 twin of ef_anim_copy_u8_channels: same mask walk, one f32 per selected channel. */
void ef_anim_copy_f32_channels(const u8* mCmdList, f32* target, u32 step, u32 mode) {
    NW4R_POINTER_ASSERT(mCmdList, 0x950, "NW4R:Pointer Error\nmCmdList(=%p) is not valid pointer.", "ef_animcurve.cpp");
    NW4R_POINTER_ASSERT(target, 0x951, "NW4R:Pointer Error\ntarget(=%p) is not valid pointer.", "ef_animcurve.cpp");

    u8 mask = mCmdList[3];
    u8 end = ef_anim_table_hi(mask);
    u32 count = ef_anim_table_lo(mask);

    if (count != 0) {
        const EfAnimHeader* header;
        const u8* key;
        const u8* random;
        const u8* randomTable;
        const u8* nameTable;
        u16 idx;

        ef_anim_split_resource(mCmdList, &header, &key, &random, &randomTable, &nameTable);
        ef_anim_key_tick(header, step, &idx, mode);

        const f32* src = (const f32*)key + count * idx;
        u16 bit;
        for (bit = 1; bit <= end; bit = (u16)(bit << 1)) {
            if ((mask & bit) != 0) {
                *target = *src++;
            }
            target++;
        }
    }
}

} /* extern "C" */

/* 0x800A2FA4 (0x64): constructs every queue entry, then empties the queue. */
CreationQueue::CreationQueue() {
    mCount = 0;
}

/* 0x800A3008 (0x3C): constructs the entry's two vectors. */
CreationQueueEntry::CreationQueueEntry() {
}
