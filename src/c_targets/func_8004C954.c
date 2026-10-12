#include "offroad_scheduler_matching.h"
extern u32 D_8007F834, D_8007F964, D_8007F970, D_8007F96C, D_8007F95C;
extern u32 *D_80082784;
extern void func_80004278(u32 *), func_800284F0(u32 *);
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#define KEEP(value) ((void)0)
#else
#define LOCAL(type, name, reg) register type name __asm__(reg)
#define KEEP(value) __asm__ volatile("" : "=r"(value) : "0"(value))
#endif

void func_8004C954(u32 *head, u32 id, u32 mask)
{
    LOCAL(u32 *, current, "$17") = head;
    LOCAL(u32, id_value, "$20") = id;
    LOCAL(u32, mask_value, "$21") = mask;
    LOCAL(u32 *, retired, "$16");
    LOCAL(u32 *, previous, "$18");
    LOCAL(u32, pointer_bit, "$19");
    LOCAL(u32, value, "$3");
    LOCAL(u32, flags, "$4");
    LOCAL(u32, temporary, "$2");
    u32 *counter;
    pointer_bit = 0x80000000U;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(current), "=r"(id_value), "=r"(mask_value), "=r"(pointer_bit)
                     : "0"(current), "1"(id_value), "2"(mask_value), "3"(pointer_bit));
#endif
    previous = current;
next:
    current = (u32 *)(unsigned long)current[1];
check:
    retired = current;
    if (!current) goto done;
    KEEP(retired);
    value = retired[6];
    if ((value & mask_value) != id_value) {
        previous = current;
        goto next;
    }
    flags = retired[5];
    if (flags & D_8007F964) {
        temporary = D_8007F95C;
        value = retired[2];
        temporary = flags & ~temporary;
        retired[5] = temporary;
        temporary = value & pointer_bit;
        KEEP(temporary);
        if (temporary) retired[2] = ((u32 *)(unsigned long)value)[6] >> 16;
        value = retired[4];
        temporary = value & pointer_bit;
        KEEP(temporary);
        previous = current;
        if (!temporary) goto next;
        retired[4] = ((u32 *)(unsigned long)value)[6] >> 16;
        goto next;
    }
    if (flags & 0x1000) {
        value = ((s32)value >> 14) & 0x3fc;
        counter = (u32 *)((unsigned long)value + (unsigned long)D_80082784);
        counter[0]--;
    }
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : : "r"(flags));
#endif
    if (retired[5] & D_8007F970) func_80004278(retired);
    if (retired[5] & D_8007F96C) func_800284F0(retired);
    temporary = D_8007F95C;
    value = current[5];
    value &= ~temporary;
    current[5] = value;
    current = (u32 *)(unsigned long)current[1];
    temporary = D_8007F834;
    D_8007F834 = (u32)(unsigned long)retired;
    previous[1] = (u32)(unsigned long)current;
    retired[0] = temporary;
    goto check;
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
