/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern float func_80046888(void);
s32 func_80046964(u32 limit)
{
    double converted = (double)limit;
    float fraction = 0.99999f;
    float extent, sample;
    s32 result;
    extent = (float)converted + fraction;
    sample = func_80046888();
    result = (s32)__builtin_fabsf(extent * sample);
    return result;
}
