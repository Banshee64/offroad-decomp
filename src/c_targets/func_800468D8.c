/* kmc-flags: -g */
#include "offroad_types.h"
extern float RandSigned(void);

/* Random integer in [-n, n] from RandSigned (a value in [-1, 1)). */
s32 RandRange(s32 n)
{
    float range = 2.0f * n + 0.99999f;

    return (s32)(range * ((RandSigned() + 1.0f) * 0.5f)) - n;
}
