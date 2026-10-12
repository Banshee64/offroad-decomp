#include "offroad_scheduler_matching.h"

extern float func_80042150(u32 angle);

/* Cosine uses the sine lookup routine with a quarter-turn phase offset. */
float func_8004212C(u32 angle) {
    float result;

    result = func_80042150(angle + 0x40000000U);
    SCHEDULER_VOID_RETURN_BARRIER();
    return result;
}

SCHEDULER_RETURN_TAIL();
