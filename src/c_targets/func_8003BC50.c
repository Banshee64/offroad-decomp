/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern s32 gNumParticles;
extern u32 *gRandomParticleTemplates[];
extern s32 RandUpToA(s32);
extern u32 *ObjAlloc(u32 *);
extern u32 *ParticleInitWheelAlt(u32 *, u32 *, u32 *, s32, u32);
/* If the object's wheel part `slot` has either top flag bit set and fewer
 * than 90 particles exist, spawn one of four random particle templates there
 * (ParticleInitWheelAlt). */
void ParticleSpawnRandom(u32 *object, s32 slot)
{
    if (object[slot * 26 + 70] & 0xC0000000) {
        u32 *owner = (u32 *)(unsigned long)object[4];
        if (gNumParticles < 90) {
            s32 choice = RandUpToA(4);
            u32 *created;
            if (choice >= 4) choice = 3;
            {
                u32 *template = gRandomParticleTemplates[choice];
                created = ObjAlloc(template);
            }
            if (created) ParticleInitWheelAlt(created, object, owner, slot, 32);
        }
    }
}
