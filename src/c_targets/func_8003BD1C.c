/* kmc-flags: -g */
#include "offroad_object.h"
extern s32 gNumParticles;
extern ParticleSprite *ObjAlloc(u32 *);
extern Particle *ParticleInitWheel(ParticleSprite *, Racer *, RacerBody *, s32, u32);
/* Spawn a particle from template at the racer's wheel `slot`
 * (ParticleInitWheel), unless 90 particles already exist. Returns it or 0. */
ParticleSprite *ParticleSpawnTemplate(Racer *racer, RacerBody *owner, s32 slot, u32 *template)
{
    ParticleSprite *created;
    if (gNumParticles >= 90) return 0;
    created = ObjAlloc(template);
    if (created) ParticleInitWheel(created, racer, owner, slot, 1);
    return created;
}
