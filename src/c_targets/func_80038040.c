/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_draw.h"
extern SheetDesc gParticleSheetDesc, gParticleSheet2Desc;
extern u32 gParticle2ImageBase;
extern u32 gParticle2PaletteBase;
extern Particle gParticlePool[], *gParticleFree, *gParticleList;
/* Unpack the two particle sheets (palette and image bases), clear the
 * particle counters and thread the particle pool (0x28-byte entries) into
 * the free list. Retail walks the pool by byte offset (an index or pointer
 * walk compiles differently). */
void ParticleInit(void)
{
    SheetDesc * asset = &gParticleSheetDesc;
    u32 * output = &gParticleImageBase;
    u32 loaded;
    Particle *pool;
    s32 offset;
    Particle *next;
    loaded = AssetDescUnpack(asset, output);
    asset = &gParticleSheet2Desc;
    output = &gParticle2ImageBase;
    gParticlePaletteBase = loaded;
    loaded = AssetDescUnpack(asset, output);
    pool = gParticlePool;
    next = pool + 99;
    offset = 0xF50;
    gParticle2PaletteBase = loaded;
    gNumParticles = 0;
    gParticleList = 0;
    gParticleFree = pool;
    do {
        ((Particle *)((u8 *)gParticlePool + offset))->next = next;
        offset -= 0x28;
        next--;
    } while (offset >= 0);
    gParticlePool[99].next = 0;
}
