/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern s32 gNumParticles;
extern u32 gRacerHitParticleTemplate[], gFxSheetData, gFxPaletteBase, gFxImageBase;
extern u32 *ObjAlloc(u32 *);
extern u32 *ParticleAlloc(u32 *, u32 *, u32);
extern void ObjLink(u32 *);
/* Spawn a racer-hit particle (fewer than 100 particles) on the FX sheet,
 * linked free, with velocity (vx, vy + 9.68, vz). Returns it or 0. */
u32 *ParticleSpawnAt(u32 *owner, float *velocity)
{
    u32 * object;
    u32 * entry;
    u32 * result;
    if (gNumParticles < 100) {
        u32 *template = gRacerHitParticleTemplate;
        float bias, first, last;
        object = ObjAlloc(template);
        entry = ParticleAlloc(object, owner, 12);
        object[18] = gFxSheetData;
        object[19] = gFxPaletteBase;
        object[20] = gFxImageBase;
        ObjLink(object);
        first = velocity[0];
        bias = 9.68f;
        ((float *)entry)[6] = first;
        ((float *)entry)[7] = velocity[1] + bias;
        last = velocity[2];
        result = object;
        ((float *)entry)[8] = last;
    } else result = 0;
    return result;
}
