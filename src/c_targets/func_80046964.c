/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_racer.h"
extern float RandSigned(void);
/* Random integer in [0, limit] from |RandSigned() * (limit + 0.99999)|. */
s32 RandUpTo(u32 limit)
{
    double converted = (double)limit;
    float fraction = 0.99999f;
    float extent, sample;
    s32 result;
    extent = (float)converted + fraction;
    sample = RandSigned();
    result = (s32)__builtin_fabsf(extent * sample);
    return result;
}
