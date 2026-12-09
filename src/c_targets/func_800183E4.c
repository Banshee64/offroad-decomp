/* kmc-flags: -g */
#include "offroad_types.h"

/* Wrap the three floats at +0x94/+0x98/+0x9C into [-2^31, 2^31), then clamp
   the first and third to [-2^29, 2^29]. */
void RacerWrapAngles(u8 *record)
{
    float *v = (float *)(record + 0x94);
    float t;

    t = v[0];
    if (t < -2147483648.0f) {
        v[0] = t + 4294967296.0f;
    }
    if (v[0] >= 2147483648.0f) {
        v[0] = v[0] - 4294967296.0f;
    }
    t = v[1];
    if (t < -2147483648.0f) {
        v[1] = t + 4294967296.0f;
    }
    if (v[1] >= 2147483648.0f) {
        v[1] = v[1] - 4294967296.0f;
    }
    t = v[2];
    if (t < -2147483648.0f) {
        v[2] = t + 4294967296.0f;
    }
    if (v[2] >= 2147483648.0f) {
        v[2] = v[2] - 4294967296.0f;
    }
    if (v[0] < -536870912.0f) {
        v[0] = -536870912.0f;
    }
    if (v[0] > 536870912.0f) {
        v[0] = 536870912.0f;
    }
    if (v[2] < -536870912.0f) {
        v[2] = -536870912.0f;
    }
    if (v[2] > 536870912.0f) {
        v[2] = 536870912.0f;
    }
}
