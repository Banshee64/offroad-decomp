/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
#include "offroad_racer.h"

/* Wrap *value into (-2^32, 2^32) (reset beyond +-2^33), then return it as an
   even integer, or -1 when half of it exceeds 2^31. */
s32 MathAngleFromFloat(float *value)
{
    float raw = *value;
    float half;

    if (raw > 8589934592.0f) {
        *value = 0.0f;
    } else if (raw < -8589934592.0f) {
        *value = 0.0f;
    } else if (raw > 4294967296.0f) {
        *value = raw - 4294967296.0f;
    } else if (raw < -4294967296.0f) {
        *value = raw + 4294967296.0f;
    }
    half = *value / 2.0f;
    if (half > 2147483648.0f) {
        return -1;
    }
    return (s32)half * 2;
}
