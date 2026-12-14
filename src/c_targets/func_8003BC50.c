/* kmc-flags: -g */
#include "offroad_object.h"
extern s32 gNumParticles;
extern u32 *gRandomParticleTemplates[];
extern s32 RandUpToA(s32);
extern ParticleSprite *ObjAlloc(u32 *);
extern Particle *ParticleInitWheelAlt(ParticleSprite *, Racer *, RacerBody *, s32, u32);
/* If the racer's wheel `slot` has either top flag bit set and fewer than 90
 * particles exist, spawn one of four random particle templates there
 * (ParticleInitWheelAlt). The wheel is addressed as racer->wheel + slot:
 * retail adds the scaled index first, which racer->wheel[slot] reverses. */
void ParticleSpawnRandom(Racer *racer, s32 slot)
{
    if ((racer->wheel + slot)->flags & 0xC0000000) {
        RacerBody *owner = racer->body;
        if (gNumParticles < 90) {
            s32 choice = RandUpToA(4);
            ParticleSprite *created;
            if (choice >= 4) choice = 3;
            {
                u32 *template = gRandomParticleTemplates[choice];
                created = ObjAlloc(template);
            }
            if (created) ParticleInitWheelAlt(created, racer, owner, slot, 32);
        }
    }
}
