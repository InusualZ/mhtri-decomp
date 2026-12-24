/*
 * ef/ef_draworder.h - the draw-order list classes: the abstract `DrawOrderBase` (its table and its implicit
 *   constructor come out of `ef/ef_effectsystem.cpp`, which builds the instance) and `DrawOrder`, whose three
 *   virtuals are `ef/ef_draworder.cpp`'s (`Add__Q34nw4r2ef9DrawOrderFPQ34nw4r2ef6EffectP15ParticleManager`, `Remove__Q34nw4r2ef9DrawOrderFPQ34nw4r2ef6EffectP15ParticleManager`, `Draw__Q34nw4r2ef9DrawOrderFPQ34nw4r2ef6EffectPCQ34nw4r2ef8DrawInfo`; its table is emitted there).
 */
#ifndef MHTRI_EF_EF_DRAWORDER_H
#define MHTRI_EF_EF_DRAWORDER_H

#include "types.h"

struct ParticleManager;
namespace nw4r {
namespace ef {
struct DrawInfo;
} // namespace ef
} // namespace nw4r
typedef nw4r::ef::DrawInfo EfDrawInfo;

namespace nw4r {
namespace ef {

struct Effect;

/* The draw-order interface: puts a particle manager on the effect's draw list, takes it off, and draws the list. */
class DrawOrderBase {
public:
    /* +0x00: the vtable pointer */
    virtual void Add(Effect* effect, ParticleManager* pm) = 0;
    virtual void Remove(Effect* effect, ParticleManager* pm) = 0;
    virtual void Draw(Effect* effect, const EfDrawInfo* info) = 0;
}; /* size: 0x4 */

/* The ordered draw list (by each manager's draw order). */
class DrawOrder : public DrawOrderBase {
public:
    virtual void Add(Effect* effect, ParticleManager* pm);
    virtual void Remove(Effect* effect, ParticleManager* pm);
    virtual void Draw(Effect* effect, const EfDrawInfo* info);
}; /* size: 0x4 */

} // namespace ef
} // namespace nw4r

#endif /* MHTRI_EF_EF_DRAWORDER_H */
