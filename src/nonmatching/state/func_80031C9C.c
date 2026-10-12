/* Blend baseline difficulty with a squared progress factor and apply five values. */
#include "offroad_dma_matching.h"
extern float D_800903E0, D_80087590[];
extern u32 D_80088280[];
extern void func_80031B08(u32 *, u32 *);
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
void func_80031C9C(u32 *object, u32 *values, float progress)
{
    float base = D_800903E0;
    float weighted = (base * base) * 0.7f;
    float squared = progress * progress;
    float blend = weighted + squared * (base - weighted);
    u32 *out = D_80088280;
    float *weights = D_80087590;
    u32 i;
    for (i = 0; i < 5; i++) {
        u32 initial = (s32)(blend * *weights);
        u32 source;
        *out = initial;
        source = *values;
        if (initial < (u32)(s32)(squared * (float)source + 0.5f)) {
            *out = (s32)(squared * (float)source + 0.5f);
        }
        out++;
        values++;
        weights++;
    }
    func_80031B08(object, D_80088280);
    if ((s32)object[0x2C8 / 4] < 2) object[0x2C8 / 4] = 2;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
