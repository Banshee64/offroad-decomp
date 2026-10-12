#include "offroad_scheduler_matching.h"
#ifndef OFFROAD_HOST_TEST
__asm__(".set nomove");
#endif
extern u32 D_8012C270;
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#else
#define LOCAL(type, name, reg) register type name __asm__(reg)
#endif

void func_80044DE0(u32 *previous, u32 *destination, s32 count, s32 unused_span)
{
    LOCAL(u32 *, record, "$9");
    LOCAL(u32 *, object, "$7");
    LOCAL(u32, value, "$8");
    LOCAL(s32, remaining, "$3");
    LOCAL(u32, original, "$3");
    LOCAL(u32, sign, "$2");
    LOCAL(u32, pointer_bit, "$10");
    LOCAL(u32, next, "$2");
    (void)unused_span;
    if (!previous[1]) goto done;
    pointer_bit = 0x80000000U;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(pointer_bit) : "0"(pointer_bit));
#endif
again:
    record = (u32 *)(unsigned long)previous[1];
    value = record[2];
    original = value;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(value), "=r"(original) : "0"(value), "1"(original));
#endif
    value <<= 16;
    sign = original >> 31;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(sign) : "0"(sign));
#endif
    sign ^= 1;
    original = original != 0;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(original), "=r"(sign) : "0"(original), "1"(sign));
#endif
    sign &= original;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(sign) : "0"(sign));
#endif
    value |= 0x8000;
    if (sign) {
        object = &D_8012C270;
        for (remaining = count - 1; remaining >= 0; remaining--) {
            object = (u32 *)(unsigned long)object[0];
            if (object[6] == value) goto first_found;
        }
    }
second:
    value = record[4];
    original = value;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(value), "=r"(original) : "0"(value), "1"(original));
#endif
    value <<= 16;
    sign = original >> 31;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(sign) : "0"(sign));
#endif
    sign ^= 1;
    original = original != 0;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(original), "=r"(sign) : "0"(original), "1"(sign));
#endif
    sign &= original;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(sign) : "0"(sign));
#endif
    value |= 0x8000;
    if (sign) {
        object = &D_8012C270;
        for (remaining = count - 1; remaining >= 0; remaining--) {
            object = (u32 *)(unsigned long)object[0];
            if (object[6] == value) {
                record[4] = (u32)(unsigned long)object;
                break;
            }
        }
        if (remaining >= 0) goto resolved;
        previous = record;
        goto check;
    }
    goto resolved;
first_found:
    record[2] = (u32)(unsigned long)object;
    goto second;
resolved:
    value = record[2];
    sign = value & pointer_bit;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(sign) : "0"(sign));
#endif
    if (sign) goto transfer;
    previous = record;
    goto check;
transfer:
    value = record[1];
    next = destination[1];
    previous[1] = value;
    record[1] = next;
    destination[1] = (u32)(unsigned long)record;
check:
    if (previous[1]) goto again;
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
#ifndef OFFROAD_HOST_TEST
__asm__(".set move");
#endif
