/* kmc-flags: -g */
#include "offroad_object.h"
extern u32 gParticlePaletteTable, gParticleImageBase, gParticlePaletteBase, gSurfaceParticlePaletteOffs[], gSurfaceParticleMode[], gParticleDetachFlag;
extern Particle *ParticleAlloc(ParticleSprite *, RacerBody *, u32);
extern void ObjLink(ParticleSprite *);
extern float AngleSinCosLerp(s32, float *);
/* Set up a wheel particle: bind it to the surface's particle palette and the
 * particle image, attach it to the owner's wheel slot (or link it free when
 * the owner has gParticleDetachFlag), and give it a velocity along the
 * racer's heading (scaled by -10.56 or -28.8, lift 0 / 5.94 / 9.68 by sprite
 * flags 1 / 2 / neither). */
Particle *ParticleInitWheel(ParticleSprite *object, Racer *racer, RacerBody *owner, s32 slot, u32 flags)
{
    RacerWheel *wheel = &racer->wheel[slot];
    Particle *entry = ParticleAlloc(object, owner, flags);
    u32 mode;

    object->paletteTable = gParticlePaletteTable;
    {
        u32 index = wheel->surface;
        u32 image = gParticleImageBase;
        u32 palette = gParticlePaletteBase;
        u32 base = gSurfaceParticlePaletteOffs[index];

        object->imageBase = image;
        object->paletteBase = palette + base;
    }
    mode = gSurfaceParticleMode[wheel->surface];
    object->alpha = mode;
    if (mode != 255) {
        object->alpha = mode | 0x60000000;
    }
    entry->wheel = wheel;
    entry->x = 0;
    entry->y = 0;
    entry->z = 0;
    entry->age = 0;
    if (owner->flags & gParticleDetachFlag) {
        object->tag |= 4;
        ObjLink(object);
    } else {
        object->wheel = &owner->wheel[slot];
    }
    entry->vx = AngleSinCosLerp(racer->heading, &entry->vz);
    if (object->tag & 1) {
        entry->vx *= -10.56f;
        entry->vz *= -10.56f;
        entry->vy = 0;
    } else if (object->tag & 2) {
        entry->vx *= -28.8f;
        entry->vz *= -28.8f;
        entry->vy = 5.94f;
    } else {
        entry->vx *= -28.8f;
        entry->vz *= -28.8f;
        entry->vy = 9.68f;
    }
    return entry;
}
