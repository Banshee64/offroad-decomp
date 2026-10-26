/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern s32 D_80096A34;
extern u32 D_801EC970[], D_800971BC, D_800903EC, D_80102118;
extern u32 *func_80044510(u32 *);
extern u32 *func_8003BDAC(u32 *, u32 *, u32);
extern void func_800448E8(u32 *);
u32 *func_8003C1D4(u32 *owner, float *velocity)
{
    u32 * object;
    u32 * entry;
    u32 * result;
    if (D_80096A34 < 100) {
        u32 *template = D_801EC970;
        float bias, first, last;
        object = func_80044510(template);
        entry = func_8003BDAC(object, owner, 12);
        object[18] = D_800971BC;
        object[19] = D_800903EC;
        object[20] = D_80102118;
        func_800448E8(object);
        first = velocity[0];
        bias = 9.68f;
        ((float *)entry)[6] = first;
        ((float *)entry)[7] = velocity[1] + bias;
        last = velocity[2];
        result = object;
        ((float *)entry)[8] = last;
    } else result = 0;
    return result;
}
