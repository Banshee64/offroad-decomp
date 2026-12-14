/* kmc-flags: -g */
#include "offroad_object.h"
extern u32 gParticle2PaletteTable[], gParticle2ImageBase, gParticle2PaletteBase, gSurfaceParticleAltPaletteOffs[], gParticleDetachFlag;
extern Particle *ParticleAlloc(ParticleSprite *, RacerBody *, u32);
extern void ObjLink(ParticleSprite *);
extern float AngleSinCosLerp(s32, float *);
/* Alternate wheel particle setup: like ParticleInitWheel but with the second
 * particle sheet and its surface palette offsets, no mode word, and a flat
 * velocity of -28.8 along the racer's heading. */
Particle *ParticleInitWheelAlt(ParticleSprite *object, Racer *racer, RacerBody *owner, s32 slot, u32 flags)
{
    RacerWheel *wheel;
    Particle *entry;
    float sine;
    wheel = &racer->wheel[slot];
    entry = ParticleAlloc(object, owner, flags);
    object->paletteTable = (s32)gParticle2PaletteTable;
    {
        u32 index = wheel->surface;
        u32 image = gParticle2ImageBase;
        u32 palette = gParticle2PaletteBase;
        u32 offset = gSurfaceParticleAltPaletteOffs[index];
        object->imageBase = image;
        object->paletteBase = palette + offset;
    }
    entry->wheel = wheel;
    entry->x = 0; entry->y = 0; entry->z = 0; entry->age = 0;
    if (owner->flags & gParticleDetachFlag) {
        object->tag |= 4;
        ObjLink(object);
    } else {
        object->wheel = &owner->wheel[slot];
    }
    sine = AngleSinCosLerp(racer->heading, &entry->vz);
    entry->vy = 0;
    entry->vx = sine * -28.8f;
    entry->vz *= -28.8f;
    return entry;
}
