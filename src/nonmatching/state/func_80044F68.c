#include "offroad_scheduler_matching.h"
extern u32 *D_8007F848, *D_8007F84C;
extern s32 D_8007F88C, D_8007F890;
extern u32 D_8007F95C;
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#else
#define LOCAL(type, name, reg) register type name __asm__(reg)
#endif

void func_80044F68(s32 axis)
{
    LOCAL(u32 *, previous, "$7") = D_8007F848;
    LOCAL(u32 *, destination, "$8") = D_8007F84C;
    LOCAL(s32, high, "$9") = D_8007F88C;
    LOCAL(u32 *, record, "$6");
    LOCAL(u32, value, "$5");
    LOCAL(s32, radius, "$3");
    LOCAL(float *, radius_data, "$3");
    LOCAL(u32, temporary, "$2");
    LOCAL(u32 *, key, "$2");
    u32 next;
again:
    value = previous[0];
    if (!value) goto done;
visit:
    record = (u32 *)(unsigned long)value;
    radius_data = (float *)(unsigned long)record[21];
    key = (u32 *)((unsigned long)((u32)axis << 2) + (unsigned long)record);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(key), "=r"(radius_data) : "0"(key), "1"(radius_data));
#endif
    radius = (s32)*radius_data;
    value = key[10];
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : "=r"(radius) : "0"(radius));
#endif
    if ((s32)value >= 0) {
        value -= (u32)radius;
        temporary = high < (s32)value;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(temporary) : "0"(temporary));
#endif
        if (temporary) goto remove;
        previous = record;
        goto again;
    }
    value += (u32)radius;
    if (D_8007F890 < (s32)value) {
        previous = record;
        goto again;
    }
remove:
    temporary = D_8007F95C;
    value = record[5];
    next = destination[0];
    value &= ~temporary;
    record[5] = value;
    value = record[0];
    previous[3] = value;
    previous[0] = value;
    record[0] = next;
    destination[0] = (u32)(unsigned long)record;
    if (value) goto visit;
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
