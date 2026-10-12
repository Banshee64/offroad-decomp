#include "offroad_dma_matching.h"
extern u32 D_80096A34;
extern u16 D_80102208;
extern u32 *D_8006E9E8[];
extern u32 D_8006EAC8[];
extern u32 D_801EC758[], D_801EC7AC[];
extern s32 func_8003BD1C(u32 *, u32 *, u32, u32 *);
extern u32 *func_80044510(u32);
extern u32 *func_8003BE78(u32 *, u32 *, u32 *, s32, u32);
/* Successful creation returns the variant table, not the allocated object. */
u32 *func_8003BAE8(u32 *model, u32 slot)
{
    DMA_LOCAL(u32, offset, "$2") = slot * 104 + 280;
    DMA_LOCAL(u32 *, part, "$19");
    u32 *owner;
    u32 *variants;
    u32 *object;
    SCHEDULER_RESULT(u32 *, result);
    part = (u32 *)((unsigned char *)model + offset);
    if (!(part[0] & 0xC0000000)) { result = 0; goto done; }
    owner = (u32 *)(unsigned long)model[4];
    if ((model[0] & 2) && part[18] == 9) {
        if (!func_8003BD1C(model, owner, slot, D_801EC758)) goto failed;
        if (!func_8003BD1C(model, owner, slot, D_801EC7AC)) {
            result = 0; goto done;
        }
    }
    if ((s32)D_80096A34 >= 90) {
failed:
        result = 0; DMA_KEEP(result); goto done;
    }
    variants = D_8006E9E8[part[18]];
    result = variants;
    DMA_KEEP(result);
    if (!variants) goto done;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set nomove");
#endif
    object = func_80044510(variants[D_80102208 & 3]);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile(".set move");
#endif
    if (object) {
        func_8003BE78(object, model, owner, slot, D_8006EAC8[part[18]]);
    } else variants = 0;
    result = variants;
done:
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
