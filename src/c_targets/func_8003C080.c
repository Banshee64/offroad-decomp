/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 gParticle2PaletteTable[], gParticle2ImageBase, gParticle2PaletteBase, gSurfaceParticleAltPaletteOffs[], gParticleDetachFlag;
extern u32 *ParticleAlloc(u32 *, u32 *, u32);
extern void ObjLink(u32 *);
extern float AngleSinCosLerp(s32, float *);
/* Alternate wheel particle setup: like ParticleInitWheel but with the second
 * particle sheet and its surface palette offsets, no mode word, and a flat
 * velocity of -28.8 along the model's heading. */
u32 *ParticleInitWheelAlt(u32 *object, u32 *model, u32 *owner, s32 slot, u32 flags)
{
    u32 * part;
    u32 *entry;
    float sine;
    part = model + (slot * 26 + 70);
    entry = ParticleAlloc(object, owner, flags);
    object[18] = (u32)(unsigned long)gParticle2PaletteTable;
    {
        u32 index = part[18];
        u32 image = gParticle2ImageBase;
        u32 palette = gParticle2PaletteBase;
        u32 offset = gSurfaceParticleAltPaletteOffs[index];
        object[20] = image;
        object[19] = palette + offset;
    }
    entry[2] = (u32)(unsigned long)part;
    entry[3] = 0; entry[4] = 0; entry[5] = 0; entry[9] = 0;
    if (owner[5] & gParticleDetachFlag) {
        object[6] |= 4;
        ObjLink(object);
    } else {
        u32 offset = slot * 20 + 128;
        object[4] = (u32)(unsigned long)owner + offset;
    }
    sine = AngleSinCosLerp(model[62], &((float *)entry)[8]);
    entry[7] = 0;
    ((float *)entry)[6] = sine * -28.8f;
    ((float *)entry)[8] *= -28.8f;
    return entry;
}
