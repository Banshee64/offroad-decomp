/* kmc-flags: -g */
#include "offroad_types.h"
extern float func_80046888(void);

/* Random integer in [-n, n] from func_80046888 (a value in [-1, 1)). */
s32 func_800468D8(s32 n)
{
    float range = 2.0f * n + 0.99999f;

    return (s32)(range * ((func_80046888() + 1.0f) * 0.5f)) - n;
}
