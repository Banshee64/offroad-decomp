/* kmc-flags: -g */
/* Reduce four live per-entry tuning values after publishing the selected count. */
#include "offroad_dma_matching.h"
extern u32 D_800D5310[];
extern u32 D_80103BF0[];
extern s32 D_8012C498[][6];
extern s32 func_80046964(u32);
void func_80031DE4(u32 index)
{
    s32 * values;
    s32 *value;
    u32 i;
    float scale;
    float bias;
    float fraction;
    scale = 0.17776f;
    bias = 0.001f;
    i = 1;
    fraction = 0.13f;
    values = D_8012C498[index];
    values[0] = D_80103BF0[D_800D5310[index] * (0x2F4 / 4) + 0x2C8 / 4];
    value = values + 1;
    for (; i < 5; i++) {
        s32 amount = (s32)((float)*value * scale + bias);
        s32 random;
        s32 current, fixed, remaining;
        random = func_80046964((u32)amount);
        current = *value;
        fixed = (s32)((float)current * fraction);
        remaining = (s32)((u32)current - ((u32)random + (u32)fixed));
        *value = remaining;
        if (remaining < 0) *value = 0;
        value++;
    }
}
