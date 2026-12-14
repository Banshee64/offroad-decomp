/* kmc-flags: -g */
/* Store player index's racer nitroCount as tuning value 0, then decay
   values 1-4: each loses 13% plus a random amount up to 17.8%, floored at 0. */
#include "offroad_dma_matching.h"
#include "offroad_racer.h"
extern u32 gPlayerRacers[];
extern Racer gRacers[];
extern s32 gPlayerTuning[][6];
extern s32 RandUpTo(u32);
void RacerDecayTuning(u32 index)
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
    values = gPlayerTuning[index];
    values[0] = gRacers[gPlayerRacers[index]].nitroCount;
    value = values + 1;
    for (; i < 5; i++) {
        s32 amount = (s32)((float)*value * scale + bias);
        s32 random;
        s32 current, fixed, remaining;
        random = RandUpTo((u32)amount);
        current = *value;
        fixed = (s32)((float)current * fraction);
        remaining = (s32)((u32)current - ((u32)random + (u32)fixed));
        *value = remaining;
        if (remaining < 0) *value = 0;
        value++;
    }
}
