/* kmc-flags: -g */
#include "offroad_object.h"
extern s32 gNumParticles;
extern u32 gRacerHitParticleTemplate[], gFxSheetData, gFxPaletteBase, gFxImageBase;
extern ParticleSprite *ObjAlloc(u32 *);
extern Particle *ParticleAlloc(ParticleSprite *, RacerBody *, u32);
extern void ObjLink(ParticleSprite *);
/* Spawn a racer-hit particle (fewer than 100 particles) on the FX sheet,
 * linked free, with velocity (vx, vy + 9.68, vz). Returns it or 0. */
ParticleSprite *ParticleSpawnAt(RacerBody *owner, RacerVec3 *velocity)
{
    ParticleSprite *object;
    Particle *entry;
    ParticleSprite *result;
    if (gNumParticles < 100) {
        u32 *template = gRacerHitParticleTemplate;
        float bias, first, last;
        object = ObjAlloc(template);
        entry = ParticleAlloc(object, owner, 12);
        object->paletteTable = gFxSheetData;
        object->paletteBase = gFxPaletteBase;
        object->imageBase = gFxImageBase;
        ObjLink(object);
        first = velocity->x;
        bias = 9.68f;
        entry->vx = first;
        entry->vy = velocity->y + bias;
        last = velocity->z;
        result = object;
        entry->vz = last;
    } else result = 0;
    return result;
}
