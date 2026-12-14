/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 gParticleSheetDesc[], gParticleSheet2Desc[], gParticleImageBase, gParticle2ImageBase;
extern u32 gParticlePaletteBase, gParticle2PaletteBase, gNumParticles, gParticleList;
extern u32 gParticlePool[], *gParticleFree, D_800D52A8;
extern u32 AssetDescUnpack(u32 *, u32 *);
/* Unpack the two particle sheets (palette and image bases), clear the
 * particle counters and thread the particle pool (0x28-byte entries) into
 * the free list. */
void ParticleInit(void)
{
    u32 * asset = gParticleSheetDesc;
    u32 * output = &gParticleImageBase;
    u32 loaded;
    u32 * pool;
    s32 offset;
    u32 next;
    loaded = AssetDescUnpack(asset, output);
    asset = gParticleSheet2Desc;
    output = &gParticle2ImageBase;
    gParticlePaletteBase = loaded;
    loaded = AssetDescUnpack(asset, output);
    pool = gParticlePool;
    next = (u32)(unsigned long)pool + 0xF78;
    offset = 0xF50;
    gParticle2PaletteBase = loaded;
    gNumParticles = 0;
    gParticleList = 0;
    gParticleFree = pool;
    do {
        *(u32 *)((unsigned long)gParticlePool + offset) = next;
        offset -= 0x28;
        next -= 0x28;
    } while (offset >= 0);
    D_800D52A8 = 0;
}
