#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern s32 D_8007F898, D_8007F894;
extern u32 D_801020B0, D_8012C270, D_8007F95C;
extern s32 func_8004CCA4(u32 *, s32);
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#else
#define LOCAL(type, name, reg) register type name __asm__(reg)
#endif

s32 func_80045020(s32 axis)
{
    LOCAL(s32, low, "$19") = D_8007F898;
    LOCAL(s32, moved, "$17") = 0;
    LOCAL(u32 *, previous, "$18") = &D_801020B0;
    LOCAL(u32 *, destination, "$21") = &D_8012C270;
    LOCAL(u32 *, record, "$16");
    LOCAL(u32, value, "$4");
    LOCAL(s32, radius, "$3");
    u32 next, mask;
    SCHEDULER_RESULT(s32, result);
again:
    value = previous[0];
    goto check;
visit:
    value = func_8004CCA4(record, axis);
    radius = (s32)*(float *)(unsigned long)record[21];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : "=r"(radius) : "0"(radius));
#endif
    if ((s32)value < 0) {
        value += (u32)radius;
        if ((s32)value >= low) goto insert;
        previous = record;
        goto again;
    }
    value -= (u32)radius;
    if (D_8007F894 < (s32)value) {
        previous = record;
        goto again;
    }
insert:
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(value));
#endif
    value = record[5];
    mask = D_8007F95C;
    next = destination[0];
    value |= mask;
    record[5] = value;
    value = record[0];
    moved++;
    record[3] = next;
    previous[0] = value;
    record[0] = next;
    destination[0] = (u32)(unsigned long)record;
check:
    record = (u32 *)(unsigned long)value;
    if (value) goto visit;
    result = moved;
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
