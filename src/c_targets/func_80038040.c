/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 D_801DF530[], D_801E3180[], D_80103B78, D_80105FA4;
extern u32 D_80097088, D_80096970, gNumParticles, gParticleList;
extern u32 gParticlePool[], *gParticleFree, D_800D52A8;
extern u32 AssetDescUnpack(u32 *, u32 *);
void ParticleInit(void)
{
    u32 * asset = D_801DF530;
    u32 * output = &D_80103B78;
    u32 loaded;
    u32 * pool;
    s32 offset;
    u32 next;
    loaded = AssetDescUnpack(asset, output);
    asset = D_801E3180;
    output = &D_80105FA4;
    D_80097088 = loaded;
    loaded = AssetDescUnpack(asset, output);
    pool = gParticlePool;
    next = (u32)(unsigned long)pool + 0xF78;
    offset = 0xF50;
    D_80096970 = loaded;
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
