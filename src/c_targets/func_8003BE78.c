/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gParticlePaletteTable, gParticleImageBase, gParticlePaletteBase, gSurfaceParticlePaletteOffs[], gSurfaceParticleMode[], gParticleDetachFlag;
extern u32 *ParticleAlloc(u32 *, u32 *, u32);
extern void ObjLink(u32 *);
extern float AngleSinCosLerp(s32, float *);
/* Set up a wheel particle: bind it to the surface's particle palette and the
 * particle image, attach it to the owner's wheel slot (or link it free when
 * the owner has gParticleDetachFlag), and give it a velocity along the
 * model's heading (scaled by -10.56 or -28.8, lift 0 / 5.94 / 9.68 by object
 * flags 1 / 2 / neither). */
u32 *ParticleInitWheel(u32 *object, u32 *model, u32 *owner, s32 slot, u32 flags)
{
    u32 offset = slot * 104 + 280;
    u32 *part = (u32 *)((u8 *)model + offset);
    u32 *entry = ParticleAlloc(object, owner, flags);
    u32 mode;

    object[18] = gParticlePaletteTable;
    {
        u32 index = part[18];
        u32 image = gParticleImageBase;
        u32 palette = gParticlePaletteBase;
        u32 base = gSurfaceParticlePaletteOffs[index];

        object[20] = image;
        object[19] = palette + base;
    }
    mode = gSurfaceParticleMode[part[18]];
    object[23] = mode;
    if (mode != 255) {
        object[23] = mode | 0x60000000;
    }
    entry[2] = (u32)(unsigned long)part;
    entry[3] = 0;
    entry[4] = 0;
    entry[5] = 0;
    entry[9] = 0;
    if (owner[5] & gParticleDetachFlag) {
        object[6] |= 4;
        ObjLink(object);
    } else {
        u32 offset = slot * 20 + 128;

        object[4] = (u32)(unsigned long)owner + offset;
    }
    ((float *)entry)[6] = AngleSinCosLerp(model[62], &((float *)entry)[8]);
    if (object[6] & 1) {
        ((float *)entry)[6] *= -10.56f;
        ((float *)entry)[8] *= -10.56f;
        entry[7] = 0;
    } else if (object[6] & 2) {
        ((float *)entry)[6] *= -28.8f;
        ((float *)entry)[8] *= -28.8f;
        ((float *)entry)[7] = 5.94f;
    } else {
        ((float *)entry)[6] *= -28.8f;
        ((float *)entry)[8] *= -28.8f;
        ((float *)entry)[7] = 9.68f;
    }
    return entry;
}
