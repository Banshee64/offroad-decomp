#include "offroad_scheduler_matching.h"
/* Table entries are {source, end, default destination, flags}; bit zero skips transfer. */
extern u32 D_800839A0, *D_800839A4;
extern s32 func_8004EBF0(u32, u32, u32, u32);
s32 func_8004DFE8(u32 index, u32 destination)
{
#ifdef OFFROAD_HOST_TEST
    u32 *entry, *base;
    u32 end, start, length;
#else
    register u32 *entry __asm__("$2"), *base __asm__("$3");
    register u32 end __asm__("$3"), start __asm__("$4"), length __asm__("$6");
#endif
    SCHEDULER_RESULT(s32, result);
    if (index > D_800839A0) result = -1;
    else {
        if (!destination) destination = D_800839A4[index * 4 + 2];
        base = D_800839A4;
        entry = (u32 *)((index << 4) + (unsigned long)base);
        end = entry[1];
        start = entry[0];
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "r"(start), "r"(end));
#endif
        result = entry[3] & 1;
        length = end - start;
        if (!result) result = func_8004EBF0(start, destination, length, 6);
    }
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
