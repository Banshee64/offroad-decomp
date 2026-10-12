#include "offroad_scheduler_matching.h"
extern u32 D_8007F95C, D_8012C270;
extern s32 D_80102058, D_8010389C[];
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#else
#define LOCAL(type, name, reg) register type name __asm__(reg)
#endif

/* The caller supplies a wrapped spatial-record ID span, not elapsed time. */
void func_80044CE0(u32 *record, s32 count, s32 window_span, s32 index)
{
    LOCAL(u32, value, "$8");
    LOCAL(u32 *, object, "$9");
    LOCAL(s32, remaining, "$3");
    LOCAL(u32, original, "$2");
    LOCAL(u32, mask, "$3");
    LOCAL(u32, wrapped, "$2");
again:
    mask = D_8007F95C;
skip:
    value = record[1];
    record = (u32 *)(unsigned long)value;
    if (!value) goto done;
    original = record[5];
    value = ((u8 *)record)[0x19];
    if (original & mask) goto skip;
    wrapped = D_80102058;
    mask = D_8010389C[index];
    wrapped = value + wrapped;
    value -= mask;
    wrapped -= mask;
    if ((s32)value < 0) value = wrapped;
    original = window_span < (s32)value;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(original) : "0"(original));
#endif
    if (original) goto again;
    value = record[2];
    original = value;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(value), "=r"(original) : "0"(value), "1"(original));
#endif
    value = (value << 16) | 0x8000;
    if ((s32)original < 0) goto second;
    object = &D_8012C270;
    for (remaining = count - 1; remaining >= 0; remaining--) {
        object = (u32 *)(unsigned long)object[0];
        if (object[6] == value) goto first_found;
    }
second:
    value = record[4];
    original = value;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(value), "=r"(original) : "0"(value), "1"(original));
#endif
    value = (value << 16) | 0x8000;
    if ((s32)original < 0) goto again;
    object = &D_8012C270;
    remaining = count - 1;
    if (remaining < 0) goto again;
search:
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("");
#endif
    object = (u32 *)(unsigned long)object[0];
    if (object[6] == value) goto second_found;
    remaining--;
    if (remaining < 0) goto again;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(remaining), "=r"(object) : "0"(remaining), "1"(object));
#endif
    goto search;
second_found:
    record[4] = (u32)(unsigned long)object;
    goto again;
first_found:
    record[2] = (u32)(unsigned long)object;
    goto second;
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
