/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_racer.h"
extern float RandSignedA(void);
/* Random integer in [0, limit] from |RandSignedA() * (limit + 0.99999)|. */
s32 RandUpToA(u32 limit)
{
    double converted = (double)limit;
    float fraction = 0.99999f;
    float extent, sample;
    s32 result;
    extent = (float)converted + fraction;
    sample = RandSignedA();
    result = (s32)__builtin_fabsf(extent * sample);
    return result;
}
