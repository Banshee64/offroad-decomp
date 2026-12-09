/* kmc-flags: -g */
#include "offroad_types.h"
extern float RandSignedA(void);

/* Random integer in [-n, n] from RandSignedA (a value in [-1, 1)). */
s32 RandRangeA(s32 n)
{
    float range = 2.0f * n + 0.99999f;

    return (s32)(range * ((RandSignedA() + 1.0f) * 0.5f)) - n;
}
