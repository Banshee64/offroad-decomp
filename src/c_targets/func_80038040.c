/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 D_801DF530[], D_801E3180[], D_80103B78, D_80105FA4;
extern u32 D_80097088, D_80096970, D_80096A34, D_80106720;
extern u32 D_800D4330[], *D_800928E4, D_800D52A8;
extern u32 func_80040DE8(u32 *, u32 *);
void func_80038040(void)
{
    u32 * asset = D_801DF530;
    u32 * output = &D_80103B78;
    u32 loaded;
    u32 * pool;
    s32 offset;
    u32 next;
    loaded = func_80040DE8(asset, output);
    asset = D_801E3180;
    output = &D_80105FA4;
    D_80097088 = loaded;
    loaded = func_80040DE8(asset, output);
    pool = D_800D4330;
    next = (u32)(unsigned long)pool + 0xF78;
    offset = 0xF50;
    D_80096970 = loaded;
    D_80096A34 = 0;
    D_80106720 = 0;
    D_800928E4 = pool;
    do {
        *(u32 *)((unsigned long)D_800D4330 + offset) = next;
        offset -= 0x28;
        next -= 0x28;
    } while (offset >= 0);
    D_800D52A8 = 0;
}
