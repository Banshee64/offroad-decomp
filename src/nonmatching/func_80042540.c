#include "offroad_scheduler_matching.h"

extern float D_8007EE5C[];

/* Clamp a normalized value, then convert the signed 1/256 unit to an integer. */
s32 func_80042540(float value) {
#ifdef OFFROAD_HOST_TEST
    float sample;
#else
    register float sample __asm__("$f0");
#endif
    s32 index;
    SCHEDULER_RESULT(s32, result);
    if (value > 1.0f) {
        value = 1.0f;
    }
    if (value < -1.0f) {
        value = -1.0f;
    }
    value *= 256.0f;
    index = (s32)value;
    if (value < 0.0f) {
        sample = D_8007EE5C[-index];
        result = -(s32)sample;
    } else {
        sample = D_8007EE5C[index];
        result = (s32)sample;
    }
#ifndef OFFROAD_HOST_TEST
    /* Keep the common return NOP out of the jr delay slot. */
    __asm__ volatile("nop\n\t.set noreorder" : "=r"(result) : "0"(result));
#endif
    return result;
}
SCHEDULER_RETURN_TAIL();
