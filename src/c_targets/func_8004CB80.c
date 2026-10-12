#include "offroad_scheduler_matching.h"
extern u32 *D_8007F84C;
extern u32 D_8007F834, D_8007F964, D_8007F970, D_8007F96C;
extern void func_80004278(u32 *), func_800284F0(u32 *), func_8004CC7C(u32 *);
#ifdef OFFROAD_HOST_TEST
#define LOCAL(type, name, reg) type name
#else
#define LOCAL(type, name, reg) register type name __asm__(reg)
#endif

void func_8004CB80(u32 id, u32 mask)
{
    LOCAL(u32 *, current, "$17") = D_8007F84C;
    LOCAL(u32 *, retired, "$16");
    LOCAL(u32 *, previous, "$18") = current;
    u32 flags, old_free;
next:
    current = (u32 *)(unsigned long)current[0];
check:
    retired = current;
    if (!current) goto done;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(retired) : "0"(retired));
#endif
    if ((retired[6] & mask) != id) {
        previous = current;
        goto next;
    }
    flags = retired[5];
    if (flags & D_8007F964) {
        previous = current;
        goto next;
    }
    if (flags & D_8007F970) func_80004278(retired);
    if (retired[5] & D_8007F96C) func_800284F0(retired);
    if (retired[5] & 0x300) func_8004CC7C(retired);
    current = (u32 *)(unsigned long)current[0];
    old_free = D_8007F834;
    D_8007F834 = (u32)(unsigned long)retired;
    previous[0] = (u32)(unsigned long)current;
    retired[0] = old_free;
    goto check;
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
