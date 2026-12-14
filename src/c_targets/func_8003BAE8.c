/* kmc-flags: -g */
#include "offroad_object.h"
extern u32 gNumParticles;
extern u16 gObjSerial;
extern u32 *gSurfaceParticleTemplates[];
extern u32 gSurfaceParticleFlags[];
extern u32 gSurface9TemplateA[], gSurface9TemplateB[];
extern ParticleSprite *ParticleSpawnTemplate(Racer *, RacerBody *, s32, u32 *);
extern ParticleSprite *ObjAlloc(u32);
extern Particle *ParticleInitWheel(ParticleSprite *, Racer *, RacerBody *, s32, u32);
/* Successful creation returns the variant table, not the allocated object. */
u32 *ParticleSpawnSurface(Racer *racer, u32 slot)
{
    RacerWheel *wheel = &racer->wheel[slot];
    RacerBody *owner;
    u32 *variants;
    ParticleSprite *object;

    if (!(wheel->flags & 0xC0000000)) {
        return 0;
    }
    owner = racer->body;
    if ((racer->flags & 2) && wheel->surface == 9) {
        if (!ParticleSpawnTemplate(racer, owner, slot, gSurface9TemplateA)) {
            return 0;
        }
        if (!ParticleSpawnTemplate(racer, owner, slot, gSurface9TemplateB)) {
            return 0;
        }
    }
    if ((s32)gNumParticles >= 90) {
        return 0;
    }
    variants = gSurfaceParticleTemplates[wheel->surface];
    if (variants) {
        object = ObjAlloc(variants[gObjSerial & 3]);
        if (object) {
            ParticleInitWheel(object, racer, owner, slot, gSurfaceParticleFlags[wheel->surface]);
        } else {
            variants = 0;
        }
    }
    return variants;
}
