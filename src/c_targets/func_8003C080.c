/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 D_801E1118[], D_80105FA4, D_80096970, D_8006EA90[], D_8007F9B0;
extern u32 *func_8003BDAC(u32 *, u32 *, u32);
extern void func_800448E8(u32 *);
extern float func_8004239C(s32, float *);
u32 *func_8003C080(u32 *object, u32 *model, u32 *owner, s32 slot, u32 flags)
{
    u32 * part;
    u32 *entry;
    float a;
    part = model + (slot * 26 + 70);
    entry = func_8003BDAC(object, owner, flags);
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
        object[4] = (u32)(unsigned long)owner + offset;
    }
    a = func_8004239C(model[62], &((float *)entry)[8]);
    entry[7] = 0;
    ((float *)entry)[6] = a * -28.8f;
    ((float *)entry)[8] *= -28.8f;
    return entry;
}
