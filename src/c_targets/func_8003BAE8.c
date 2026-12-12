/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gNumParticles;
extern u16 gObjSerial;
extern u32 *gSurfaceParticleTemplates[];
extern u32 gSurfaceParticleFlags[];
extern u32 gSurface9TemplateA[], gSurface9TemplateB[];
extern s32 ParticleSpawnTemplate(u32 *, u32 *, u32, u32 *);
extern u32 *ObjAlloc(u32);
extern u32 *ParticleInitWheel(u32 *, u32 *, u32 *, s32, u32);
/* Successful creation returns the variant table, not the allocated object. */
u32 *ParticleSpawnSurface(u32 *model, u32 slot)
{
    u32 offset = slot * 104 + 280;
    u32 *part = (u32 *)((u8 *)model + offset);
    u32 *owner;
    u32 *variants;
    u32 *object;

    if (!(part[0] & 0xC0000000)) {
        return 0;
    }
    owner = (u32 *)(unsigned long)model[4];
    if ((model[0] & 2) && part[18] == 9) {
        if (!ParticleSpawnTemplate(model, owner, slot, gSurface9TemplateA)) {
            return 0;
        }
        if (!ParticleSpawnTemplate(model, owner, slot, gSurface9TemplateB)) {
            return 0;
        }
    }
    if ((s32)gNumParticles >= 90) {
        return 0;
    }
    variants = gSurfaceParticleTemplates[part[18]];
    if (variants) {
        object = ObjAlloc(variants[gObjSerial & 3]);
        if (object) {
            ParticleInitWheel(object, model, owner, slot, gSurfaceParticleFlags[part[18]]);
        } else {
            variants = 0;
        }
    }
    return variants;
}
