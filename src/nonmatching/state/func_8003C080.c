#include "offroad_dma_matching.h"
extern u32 D_801E1118[], D_80105FA4, D_80096970, D_8006EA90[], D_8007F9B0;
extern u32 *func_8003BDAC(u32 *, u32 *, u32);
extern void func_800448E8(u32 *);
extern float func_8004239C(s32, float *);
u32 *func_8003C080(u32 *object, u32 *model, u32 *owner, s32 slot, u32 flags)
{
    DMA_LOCAL(u32 *, part, "$16");
    u32 *entry;
    DMA_LOCAL(float, a, "$f0");
    DMA_LOCAL(float, b, "$f4");
    SCHEDULER_RESULT(u32 *, result);
    DMA_LOCAL(u32 *, argument, "$5") = owner;
    part = model + (slot * 26 + 70);
    DMA_KEEP(part);
    entry = func_8003BDAC(object, argument, flags);
    object[18] = (u32)(unsigned long)D_801E1118;
    {
        u32 index = part[18];
        u32 palette = D_80105FA4;
        u32 image = D_80096970;
        u32 offset = D_8006EA90[index];
        object[20] = palette;
        object[19] = image + offset;
    }
    entry[2] = (u32)(unsigned long)part;
    entry[3] = 0; entry[4] = 0; entry[5] = 0; entry[9] = 0;
    if (owner[5] & D_8007F9B0) {
        object[6] |= 4;
        func_800448E8(object);
    } else {
        u32 offset = slot * 20 + 128;
        DMA_KEEP(offset);
        object[4] = (u32)(unsigned long)owner + offset;
    }
    a = func_8004239C(model[62], &((float *)entry)[8]);
    a *= -28.8f;
    b = ((float *)entry)[8] * -28.8f;
    result = entry;
    DMA_KEEP(result);
    result[7] = 0;
    ((float *)result)[6] = a;
    ((float *)result)[8] = b;
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
