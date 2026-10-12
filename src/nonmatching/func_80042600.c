#include "offroad_scheduler_matching.h"

extern float D_8007EE5C[];

#ifdef OFFROAD_HOST_TEST
#define INTERP_REG(type, name, reg) type name
#define INTERP_HAZARD(value) ((void)0)
#else
#define INTERP_REG(type, name, reg) register type name __asm__(reg)
#define INTERP_HAZARD(value) __asm__ volatile("nop" : "=f"(value) : "0"(value))
#endif

/* Interpolate the clamped signed lookup before truncating its result. */
s32 func_80042600(float value) {
    INTERP_REG(s32, index, "$3");
    INTERP_REG(float, first, "$f0");
    INTERP_REG(float, next, "$f2");
    INTERP_REG(float, result, "$f4");
    INTERP_REG(float, integral, "$f0");
    INTERP_REG(float *, table, "$4");
    float zero;
    SCHEDULER_RESULT(s32, converted);
    if (value > 1.0f) {
        value = 1.0f;
    } else if (value < -1.0f) {
        value = -1.0f;
    }
    value *= 256.0f;
    zero = 0.0f;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : "=f"(zero) : "0"(zero), "f"(value) : "$4");
#endif
    table = D_8007EE5C;
    index = (s32)value;
    integral = (float)index;
    if (value < zero) {
        table -= index;
        value -= integral;
        first = table[0];
        next = table[-1];
        result = -first;
        first = result + next;
        INTERP_HAZARD(first);
        first *= value;
        result -= first;
    } else {
        table = (float *)((unsigned long)(index * 4) + (unsigned long)table);
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(table) : "0"(table));
#endif
        result = table[0];
        value -= integral;
        first = table[1];
        first -= result;
        INTERP_HAZARD(first);
        first *= value;
        result += first;
    }
    converted = (s32)result;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop\n\t.set noreorder" : "=r"(converted) : "0"(converted));
#endif
    return converted;
}
SCHEDULER_RETURN_TAIL();
