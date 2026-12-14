/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern s32 gNumParticles;
extern u32 *ObjAlloc(u32 *);
extern u32 *ParticleInitWheel(u32 *, u32 *, u32 *, s32, u32);
/* Spawn a particle from template at the object's wheel part `slot`
 * (ParticleInitWheel), unless 90 particles already exist. Returns it or 0. */
u32 *ParticleSpawnTemplate(u32 *object, u32 *owner, s32 slot, u32 *template)
{
    u32 *created;
    if (gNumParticles >= 90) return 0;
    created = ObjAlloc(template);
    if (created) ParticleInitWheel(created, object, owner, slot, 1);
    return created;
}
