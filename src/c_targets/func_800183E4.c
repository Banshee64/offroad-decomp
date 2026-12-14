/* kmc-flags: -g */
#include "offroad_types.h"

/* Wrap the racer's three angles (Racer.angle, +0x94: pitch, yaw, roll) into
   [-2^31, 2^31), then clamp pitch and roll to [-2^29, 2^29] (+-90 degrees). */
void RacerWrapAngles(u8 *racer)
{
    float *angle = (float *)(racer + 0x94);
    float value;

    value = angle[0];
    if (value < -2147483648.0f) {
        angle[0] = value + 4294967296.0f;
    }
    if (angle[0] >= 2147483648.0f) {
        angle[0] = angle[0] - 4294967296.0f;
    }
    value = angle[1];
    if (value < -2147483648.0f) {
        angle[1] = value + 4294967296.0f;
    }
    if (angle[1] >= 2147483648.0f) {
        angle[1] = angle[1] - 4294967296.0f;
    }
    value = angle[2];
    if (value < -2147483648.0f) {
        angle[2] = value + 4294967296.0f;
    }
    if (angle[2] >= 2147483648.0f) {
        angle[2] = angle[2] - 4294967296.0f;
    }
    if (angle[0] < -536870912.0f) {
        angle[0] = -536870912.0f;
    }
    if (angle[0] > 536870912.0f) {
        angle[0] = 536870912.0f;
    }
    if (angle[2] < -536870912.0f) {
        angle[2] = -536870912.0f;
    }
    if (angle[2] > 536870912.0f) {
        angle[2] = 536870912.0f;
    }
}
